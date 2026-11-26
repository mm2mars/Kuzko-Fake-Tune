#pragma once

// Moteur audio de Kuzko Fake Tune. Aucune dépendance à JUCE : il peut être testé seul.
//
// Principe : la voix passe dans une ligne à retard dont la longueur varie très lentement.
// Quand le retard varie, la hauteur change légèrement (comme le "wow" d'un magnétophone).
//   pitch     = dérives lentes et irrégulières de hauteur (somme de 3 oscillations lentes)
//   timing    = petites irrégularités de timing (retard qui flotte de quelques ms, très lentement)
//   vibrato   = oscillation ~5,4 Hz, appliquée seulement quand la voix tient une note
// Le signal "dry" est retardé du même délai de base : traité, original, bypass et A/B restent alignés.

#include <algorithm>
#include <cmath>
#include <vector>

class FakeTuneEngine
{
public:
    struct Params
    {
        // toutes les valeurs de 0 à 1
        float natural = 0.65f, pitch = 0.70f, timing = 0.50f, vibrato = 0.70f, mix = 0.80f;
        bool bypass = false;   // plugin coupé (signal original aligné)
        bool ab = false;       // écoute A/B : true = signal original, false = signal traité
    };

    static constexpr int   kMaxCh         = 2;
    static constexpr float kPitchMaxCents = 40.0f;   // dérive de hauteur maximale (crête)
    static constexpr float kVibMaxCents   = 60.0f;   // vibrato maximal (crête)
    static constexpr float kTimingMaxMs   = 4.0f;    // dérive de timing maximale (crête)
    static constexpr float kDelayMs       = 10.0f;   // retard de base = latence du plugin

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        d0 = (int) std::lround (kDelayMs * 0.001 * sr);

        size = 1;
        while (size < d0 * 4 + 64) size <<= 1;
        mask = (unsigned) (size - 1);
        for (auto& b : buf) b.assign ((size_t) size, 0.f);

        auto coef = [this] (double seconds) { return (float) (1.0 - std::exp (-1.0 / (seconds * sr))); };
        cParam  = coef (0.030);
        cBypass = coef (0.015);
        cEnvAtk = coef (0.005);
        cEnvRel = coef (0.080);
        cEnvSlow = coef (0.250);
        cSusUp  = coef (0.300);
        cSusDn  = coef (0.080);

        reset();
    }

    int latencySamples() const { return d0; }

    void reset()
    {
        for (auto& b : buf) std::fill (b.begin(), b.end(), 0.f);
        w = 0;
        first = true;
        env = envSlow = sus = 0.f;
        // phases de départ différentes, pour que l'effet ne démarre pas "à plat"
        for (int k = 0; k < 3; ++k) phP[k] = 1.3 * k + 0.4;
        phT[0] = 0.9; phT[1] = 2.2;
        phV = 0.0; phVr = 0.0;
    }

    // ch : tableau de pointeurs par canal ; le traitement se fait sur place.
    void process (float* const* ch, int numCh, int n, const Params& p)
    {
        if (size == 0 || numCh < 1 || n <= 0) return;
        numCh = std::min (numCh, kMaxCh);

        if (first)
        {
            nat = p.natural; pit = p.pitch; tim = p.timing; vib = p.vibrato; mx = p.mix;
            byp = p.bypass ? 1.f : 0.f;
            abv = p.ab ? 1.f : 0.f;
            first = false;
        }

        const float tByp = p.bypass ? 1.f : 0.f;
        const float tAb  = p.ab ? 1.f : 0.f;
        const double twoPi = 6.283185307179586;
        const double fP[3] = { 0.70, 1.70, 3.10 };   // Hz : dérives de hauteur
        const double fT[2] = { 0.11, 0.23 };         // Hz : dérive de timing
        const float  cents2ratio = 1.0f / 1731.234f; // 1 cent = ln(2)/1200 de variation relative

        for (int i = 0; i < n; ++i)
        {
            nat += (p.natural - nat) * cParam;
            pit += (p.pitch   - pit) * cParam;
            tim += (p.timing  - tim) * cParam;
            vib += (p.vibrato - vib) * cParam;
            mx  += (p.mix     - mx)  * cParam;
            byp += (tByp - byp) * cBypass;
            abv += (tAb  - abv) * cBypass;

            // écriture de l'entrée dans la ligne à retard + niveau mono
            float mono = 0.f;
            for (int c = 0; c < numCh; ++c)
            {
                const float x = ch[c][i];
                buf[c][(unsigned) w & mask] = x;
                mono += std::abs (x);
            }
            mono /= (float) numCh;

            // détection de note tenue : niveau audible et stable
            env += (mono > env ? cEnvAtk : cEnvRel) * (mono - env);
            envSlow += cEnvSlow * (env - envSlow);
            const bool held = env > 0.002f && std::abs (env - envSlow) < 0.40f * envSlow;
            sus += ((held ? 1.f : 0.f) - sus) * (held ? cSusUp : cSusDn);

            // modulation du retard (en secondes)
            const float pitchCents = nat * pit * kPitchMaxCents;
            double m = 0.0;
            for (int k = 0; k < 3; ++k)
            {
                const double a = (pitchCents / 3.0) * cents2ratio / (twoPi * fP[k]);
                m += a * std::sin (phP[k]);
                phP[k] += twoPi * fP[k] / sr;
                if (phP[k] > twoPi) phP[k] -= twoPi;
            }

            const double tAmp = (double) (nat * tim * kTimingMaxMs) * 0.001;
            m += tAmp * (0.6 * std::sin (phT[0]) + 0.4 * std::sin (phT[1]));
            for (int k = 0; k < 2; ++k)
            {
                phT[k] += twoPi * fT[k] / sr;
                if (phT[k] > twoPi) phT[k] -= twoPi;
            }

            const double vRate = 5.4 + 0.35 * std::sin (phVr);   // le rythme du vibrato varie un peu
            const double vCents = (double) (nat * vib * kVibMaxCents * sus);
            m += (vCents * cents2ratio / (twoPi * vRate)) * std::sin (phV);
            phV += twoPi * vRate / sr;   if (phV > twoPi) phV -= twoPi;
            phVr += twoPi * 0.23 / sr;   if (phVr > twoPi) phVr -= twoPi;

            double delay = (double) d0 + m * sr;
            delay = std::min (std::max (delay, 2.0), (double) d0 * 2.0);

            const int di = (int) delay;
            const float t = 1.0f - (float) (delay - (double) di);
            const int i0 = w - di - 1;

            const float g = 1.f - (1.f - byp) * (1.f - abv);   // 0 = traité, 1 = original

            for (int c = 0; c < numCh; ++c)
            {
                const auto& b = buf[c];
                const float dry = b[(unsigned) (w - d0) & mask];
                const float wet = hermite (b[(unsigned) (i0 - 1 + 0) & mask],
                                           b[(unsigned) (i0 + 0) & mask],
                                           b[(unsigned) (i0 + 1) & mask],
                                           b[(unsigned) (i0 + 2) & mask], t);
                const float mixed = dry + mx * (wet - dry);
                ch[c][i] = mixed + g * (dry - mixed);
            }

            ++w;
        }
    }

private:
    static inline float hermite (float xm1, float x0, float x1, float x2, float t)
    {
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + x0;
    }

    double sr = 48000.0;
    int d0 = 384, size = 0, w = 0;
    unsigned mask = 0;
    std::vector<float> buf[kMaxCh];

    float cParam = 0.f, cBypass = 0.f, cEnvAtk = 0.f, cEnvRel = 0.f, cEnvSlow = 0.f, cSusUp = 0.f, cSusDn = 0.f;
    float nat = 0.f, pit = 0.f, tim = 0.f, vib = 0.f, mx = 0.f, byp = 0.f, abv = 0.f;
    float env = 0.f, envSlow = 0.f, sus = 0.f;
    double phP[3] {}, phT[2] {}, phV = 0.0, phVr = 0.0;
    bool first = true;
};
