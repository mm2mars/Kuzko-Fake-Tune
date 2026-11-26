#include "PluginEditor.h"
#include <cmath>

using namespace juce;

namespace
{
    // Espace de dessin : 1142 x 742 (toute l'interface est mise à l'échelle à partir de là)
    constexpr float kW = 1142.f, kH = 742.f;

    const Colour kBlue  (0xff1e7bff);
    const Colour kCyan  (0xff12c8ff);
    const Colour kText  (0xffdfe8f3);
    const Colour kMuted (0xff6f8fb0);
    const Colour kLabel (0xff4d8bc4);
    const Colour kLine  (0xff1d2c3f);

    // Géométrie (espace de dessin)
    const Rectangle<float> kWaveBox   { 46.f, 166.f, 1050.f, 130.f };
    const Rectangle<float> kKnob      { 103.f, 374.f, 200.f, 200.f };
    const Rectangle<float> kBottomBar { 46.f, 621.f, 1050.f, 72.f };

    constexpr float kLeftX = 381.f, kLeftW = 350.f;     // colonne Pitch / Timing
    constexpr float kRightX = 801.f, kRightW = 240.f;   // colonne Vibrato / Mix
    constexpr float kRow1 = 395.f, kRow2 = 490.f;       // ligne des titres
}

// ---------------------------------------------------------------------------
KuzkoFakeLnF::KuzkoFakeLnF()
{
    setColour (TooltipWindow::backgroundColourId, Colour (0xff101a28));
    setColour (TooltipWindow::textColourId, kText);
    setColour (TooltipWindow::outlineColourId, kBlue);
}

void KuzkoFakeLnF::drawLinearSlider (Graphics& g, int x, int y, int width, int height, float sliderPos,
                                     float, float, Slider::SliderStyle, Slider&)
{
    const float cy = (float) y + (float) height * 0.5f;
    const float x0 = (float) x + 12.f, x1 = (float) (x + width) - 12.f;
    const float th = 7.f;

    g.setColour (Colour (0xff1a2638));
    g.fillRoundedRectangle (x0 - 4.f, cy - th * 0.5f, (x1 - x0) + 8.f, th, th * 0.5f);

    const float fillEnd = jlimit (x0, x1, sliderPos);
    if (fillEnd > x0)
    {
        g.setGradientFill (ColourGradient (kBlue, x0, cy, kCyan, x1, cy, false));
        g.fillRoundedRectangle (x0 - 4.f, cy - th * 0.5f, (fillEnd - x0) + 4.f, th, th * 0.5f);
    }

    g.setColour (kCyan.withAlpha (0.25f));
    g.fillEllipse (sliderPos - 15.f, cy - 15.f, 30.f, 30.f);
    g.setColour (Colour (0xffeaf6ff));
    g.fillEllipse (sliderPos - 10.f, cy - 10.f, 20.f, 20.f);
    g.setColour (kCyan);
    g.drawEllipse (sliderPos - 10.f, cy - 10.f, 20.f, 20.f, 2.5f);
}

void KuzkoFakeLnF::drawRotarySlider (Graphics& g, int x, int y, int width, int height, float pos,
                                     float startAngle, float endAngle, Slider& s)
{
    const auto b = Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float arcR = r - 6.f;
    const float thick = 12.f;

    g.setColour (Colour (0xff0a111c));
    g.fillEllipse (c.x - r, c.y - r, r * 2.f, r * 2.f);

    Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.f, startAngle, endAngle, true);
    g.setColour (Colour (0xff1a2638));
    g.strokePath (track, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));

    const float angle = startAngle + pos * (endAngle - startAngle);
    if (pos > 0.001f)
    {
        Path val;
        val.addCentredArc (c.x, c.y, arcR, arcR, 0.f, startAngle, angle, true);
        g.setGradientFill (ColourGradient (kBlue, c.x - arcR, c.y, kCyan, c.x + arcR, c.y, false));
        g.setOpacity (0.25f);
        g.strokePath (val, PathStrokeType (thick + 8.f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setGradientFill (ColourGradient (kBlue, c.x - arcR, c.y, kCyan, c.x + arcR, c.y, false));
        g.strokePath (val, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));
    }

    g.setColour (Colours::white);
    g.setFont (Font (FontOptions (56.f).withStyle ("Bold")));
    g.drawText (String (roundToInt (s.getValue())) + "%",
                Rectangle<float> (c.x - 70.f, c.y - 42.f, 140.f, 60.f), Justification::centred, false);

    g.setColour (kMuted);
    g.setFont (Font (FontOptions (16.f)));
    g.drawText ("NATURAL", Rectangle<float> (c.x - 70.f, c.y + 22.f, 140.f, 24.f), Justification::centred, false);
}

void KuzkoFakeLnF::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    const auto r = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();

    if (b.getComponentID() == "bypass")
    {
        const auto pill = r.reduced (1.5f);
        g.setColour (on ? kCyan.withAlpha (0.9f) : Colour (0xff0c2340));
        g.fillRoundedRectangle (pill, pill.getHeight() * 0.5f);
        g.setColour (highlighted ? kCyan : kBlue);
        g.drawRoundedRectangle (pill, pill.getHeight() * 0.5f, 2.f);
        g.setColour (on ? Colour (0xff04121f) : kCyan);
        g.setFont (Font (FontOptions (17.f).withStyle ("Bold")));
        g.drawText ("BYPASS", pill, Justification::centred, false);
    }
    else   // écoute A/B
    {
        const Colour dot = on ? Colour (0xffffb02e) : Colour (0xff19d49a);
        const float cy = r.getCentreY();
        g.setColour (dot.withAlpha (0.25f));
        g.fillEllipse (r.getX() + 18.f, cy - 16.f, 32.f, 32.f);
        g.setColour (dot);
        g.fillEllipse (r.getX() + 24.f, cy - 10.f, 20.f, 20.f);

        g.setColour (highlighted ? Colours::white : kText);
        g.setFont (Font (FontOptions (19.f)));
        g.drawText ("Écoute A/B", Rectangle<float> (r.getX() + 62.f, r.getY(), 140.f, r.getHeight()),
                    Justification::centredLeft, false);

        g.setColour (on ? Colour (0xffffb02e) : kMuted);
        g.setFont (Font (FontOptions (16.f)));
        g.drawText (on ? "signal ORIGINAL (sans effet)" : "signal traité (clique pour comparer)",
                    Rectangle<float> (r.getX() + 205.f, r.getY(), r.getWidth() - 205.f, r.getHeight()),
                    Justification::centredLeft, false);
    }
}

// ---------------------------------------------------------------------------
Font KuzkoFakeTuneEditor::F (float size, bool bold)
{
    return Font (FontOptions (size).withStyle (bold ? "Bold" : "Regular"));
}

void KuzkoFakeTuneEditor::setupLinear (Slider& s, std::unique_ptr<SliderAtt>& att, const char* id, const String& tip)
{
    s.setSliderStyle (Slider::LinearHorizontal);
    s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    s.setTooltip (tip);
    s.onValueChange = [this] { repaint(); };
    addAndMakeVisible (s);
    att = std::make_unique<SliderAtt> (proc.apvts, id, s);
}

KuzkoFakeTuneEditor::KuzkoFakeTuneEditor (KuzkoFakeTuneProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    natural.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    natural.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    natural.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    natural.setTooltip ("Natural : dose générale. Multiplie les trois effets ci-dessous. 0 % = aucun effet.");
    natural.onValueChange = [this] { repaint(); };
    addAndMakeVisible (natural);
    natAtt = std::make_unique<SliderAtt> (proc.apvts, "natural", natural);

    setupLinear (pitch, pitchAtt, "pitch",
                 "Pitch Humanize : petites dérives lentes et irrégulières de hauteur (jusqu'à environ 20 cents).");
    setupLinear (timing, timingAtt, "timing",
                 "Timing Humanize : petites irrégularités de timing (jusqu'à environ 2,5 ms). Ne lisse pas les marches de l'autotune.");
    setupLinear (vibrato, vibAtt, "vibrato",
                 "Vibrato Recovery : ajoute un vibrato léger (jusqu'à environ 35 cents) uniquement sur les notes tenues. Il ne restaure pas le vibrato d'origine.");
    setupLinear (mix, mixAtt, "mix",
                 "Mix : dosage entre le signal traité (100 %) et le signal original (0 %).");

    bypassBtn.setComponentID ("bypass");
    bypassBtn.setTooltip ("Bypass : coupe l'effet. Le signal reste aligné, donc pas de décalage ni de clic.");
    addAndMakeVisible (bypassBtn);
    bypassAtt = std::make_unique<ButtonAtt> (proc.apvts, "bypass", bypassBtn);

    abBtn.setComponentID ("ab");
    abBtn.setTooltip ("Écoute A/B : bascule entre le signal traité et le signal original, parfaitement alignés.");
    addAndMakeVisible (abBtn);
    abAtt = std::make_unique<ButtonAtt> (proc.apvts, "ab", abBtn);

    setSize (857, 557);
    setResizable (true, true);
    setResizeLimits (571, 371, 1713, 1113);
    getConstrainer()->setFixedAspectRatio ((double) kW / (double) kH);

    startTimerHz (30);
}

KuzkoFakeTuneEditor::~KuzkoFakeTuneEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void KuzkoFakeTuneEditor::resized()
{
    const float sc = (float) getWidth() / kW;
    auto S = [sc] (float x, float y, float w, float h)
    {
        return Rectangle<int> (roundToInt (x * sc), roundToInt (y * sc), roundToInt (w * sc), roundToInt (h * sc));
    };

    natural.setBounds (S (kKnob.getX(), kKnob.getY(), kKnob.getWidth(), kKnob.getHeight()));

    // les curseurs dépassent de 12 px de chaque côté de la piste (taille du bouton)
    pitch.setBounds   (S (kLeftX - 12.f,  436.f, kLeftW + 24.f,  36.f));
    timing.setBounds  (S (kLeftX - 12.f,  530.f, kLeftW + 24.f,  36.f));
    vibrato.setBounds (S (kRightX - 12.f, 436.f, kRightW + 24.f, 36.f));
    mix.setBounds     (S (kRightX - 12.f, 513.f, kRightW + 24.f, 36.f));

    abBtn.setBounds     (S (kBottomBar.getX(), kBottomBar.getY(), 650.f, kBottomBar.getHeight()));
    bypassBtn.setBounds (S (921.f, 638.f, 145.f, 40.f));
}

void KuzkoFakeTuneEditor::paint (Graphics& g)
{
    const float sc = (float) getWidth() / kW;
    g.fillAll (Colour (0xff04070c));
    g.addTransform (AffineTransform::scale (sc));

    // carte
    const Rectangle<float> card (0.f, 0.f, kW, kH);
    g.setGradientFill (ColourGradient (Colour (0xff0d1523), 0.f, 0.f, Colour (0xff080d15), 0.f, kH, false));
    g.fillRoundedRectangle (card, 44.f);

    // en-tête
    {
        Path head;
        head.addRoundedRectangle (0.f, 0.f, kW, 118.f, 44.f, 44.f, true, true, false, false);
        g.setColour (Colour (0xff101a28));
        g.fillPath (head);
    }
    g.setColour (kLine);
    g.drawLine (0.f, 118.f, kW, 118.f, 1.5f);

    g.setColour (Colours::white);
    g.setFont (F (40.f, true));
    g.drawText ("KUZKO", Rectangle<float> (46.f, 28.f, 150.f, 60.f), Justification::centredLeft, false);
    g.setColour (Colour (0xff2aa8ff));
    g.drawText ("FAKE TUNE", Rectangle<float> (196.f, 28.f, 300.f, 60.f), Justification::centredLeft, false);

    g.setColour (kLabel);
    g.setFont (F (17.f));
    g.drawText ("VOCAL NATURALIZER", Rectangle<float> (700.f, 40.f, 396.f, 36.f), Justification::centredRight, false);

    // zone INPUT
    g.setColour (kLabel);
    g.setFont (F (15.f));
    g.drawText ("INPUT", Rectangle<float> (46.f, 133.f, 200.f, 22.f), Justification::centredLeft, false);

    g.setColour (Colour (0xff0a111b));
    g.fillRoundedRectangle (kWaveBox, 16.f);
    g.setColour (kLine);
    g.drawRoundedRectangle (kWaveBox, 16.f, 1.5f);

    {
        const float x0 = kWaveBox.getX() + 24.f, x1 = kWaveBox.getRight() - 24.f;
        const float midY = kWaveBox.getCentreY();
        const float amp = kWaveBox.getHeight() * 0.5f - 18.f;
        const int N = KuzkoFakeTuneProcessor::kWavePoints;

        g.setColour (kLine);
        g.drawLine (x0, midY, x1, midY, 1.f);

        Path up, down;
        for (int i = 0; i < N; ++i)
        {
            const float px = x0 + (x1 - x0) * (float) i / (float) (N - 1);
            const float v = std::sqrt (jlimit (0.f, 1.f, proc.getWavePoint (i) * 1.6f));
            const float off = 2.f + v * amp;
            if (i == 0) { up.startNewSubPath (px, midY - off); down.startNewSubPath (px, midY + off); }
            else        { up.lineTo (px, midY - off);          down.lineTo (px, midY + off); }
        }

        for (int pass = 0; pass < 2; ++pass)
        {
            g.setGradientFill (ColourGradient (kBlue, x0, midY, kCyan, x1, midY, false));
            g.setOpacity (pass == 0 ? 0.25f : 1.f);
            const float th = pass == 0 ? 7.f : 2.5f;
            g.strokePath (up, PathStrokeType (th, PathStrokeType::curved, PathStrokeType::rounded));
            g.strokePath (down, PathStrokeType (th, PathStrokeType::curved, PathStrokeType::rounded));
        }
    }

    // CORRECTION FEEL
    g.setColour (kLabel);
    g.setFont (F (15.f));
    g.drawText ("CORRECTION FEEL", Rectangle<float> (46.f, 331.f, 300.f, 22.f), Justification::centredLeft, false);

    auto block = [&] (float x, float w, float y, const String& title, const String& desc, const Slider& s, bool showDesc)
    {
        g.setColour (kText);
        g.setFont (F (20.f));
        g.drawText (title, Rectangle<float> (x, y, w, 26.f), Justification::centredLeft, false);

        g.setColour (kCyan);
        g.setFont (F (18.f, true));
        g.drawText (String (roundToInt (s.getValue())) + "%", Rectangle<float> (x, y, w, 26.f),
                    Justification::centredRight, false);

        if (showDesc)
        {
            g.setColour (kMuted);
            g.setFont (F (14.f));
            g.drawText (desc, Rectangle<float> (x, y + 26.f, w, 20.f), Justification::centredLeft, false);
        }
    };

    block (kLeftX, kLeftW, kRow1, "PITCH HUMANIZE", "Petites dérives lentes de hauteur (quelques cents)", pitch, true);
    block (kLeftX, kLeftW, kRow2, "TIMING HUMANIZE", "Petites irrégularités de timing (quelques ms)", timing, true);
    block (kRightX, kRightW, kRow1, "VIBRATO RECOVERY", "Vibrato léger sur les notes tenues", vibrato, true);
    block (kRightX, kRightW, kRow2, "MIX", "", mix, false);

    // barre du bas
    g.setColour (Colour (0xff0a121d));
    g.fillRoundedRectangle (kBottomBar, 16.f);
    g.setColour (kLine);
    g.drawRoundedRectangle (kBottomBar, 16.f, 1.5f);

    g.setColour (Colour (0xff3d5a7d));
    g.setFont (F (13.f));
    g.drawText ("KUZKO FAKE TUNE  •  VOCAL NATURALIZER  •  INPUT → SUBTLE HUMANIZATION → OUTPUT",
                Rectangle<float> (46.f, 700.f, 900.f, 22.f), Justification::centredLeft, false);
}
