#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

AudioProcessorValueTreeState::ParameterLayout KuzkoFakeTuneProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto pct = [] (const char* id, const char* name, float def)
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                                                      NormalisableRange<float> (0.f, 100.f, 0.1f), def);
    };

    // Réglages par défaut doux
    p.push_back (pct ("natural", "Natural", 42.f));
    p.push_back (pct ("pitch", "Pitch Humanize", 60.f));
    p.push_back (pct ("timing", "Timing Humanize", 50.f));
    p.push_back (pct ("vibrato", "Vibrato Recovery", 50.f));
    p.push_back (pct ("mix", "Mix", 68.f));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "ab", 1 }, "A/B (original)", false));

    return { p.begin(), p.end() };
}

KuzkoFakeTuneProcessor::KuzkoFakeTuneProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", AudioChannelSet::stereo(), true)
                          .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    pNatural = apvts.getRawParameterValue ("natural");
    pPitch   = apvts.getRawParameterValue ("pitch");
    pTiming  = apvts.getRawParameterValue ("timing");
    pVibrato = apvts.getRawParameterValue ("vibrato");
    pMix     = apvts.getRawParameterValue ("mix");
    pBypass  = apvts.getRawParameterValue ("bypass");
    pAb      = apvts.getRawParameterValue ("ab");

    for (auto& w : wave) w.store (0.f);
}

bool KuzkoFakeTuneProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (in != out) return false;
    return out == AudioChannelSet::mono() || out == AudioChannelSet::stereo();
}

void KuzkoFakeTuneProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    setLatencySamples (engine.latencySamples());

    chunkLen = jmax (1, roundToInt (sampleRate * 0.010));
    chunkCount = 0;
    chunkPeak = 0.f;
}

void KuzkoFakeTuneProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    const int nch = jmin (2, buffer.getNumChannels());
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, n);
    if (nch < 1 || n < 1) return;

    // Affichage de l'entrée (avant traitement)
    for (int i = 0; i < n; ++i)
    {
        float a = 0.f;
        for (int c = 0; c < nch; ++c) a = jmax (a, std::abs (buffer.getSample (c, i)));
        chunkPeak = jmax (chunkPeak, a);
        if (++chunkCount >= chunkLen)
        {
            const int h = waveHead.load();
            wave[h].store (chunkPeak);
            waveHead.store ((h + 1) % kWavePoints);
            chunkCount = 0;
            chunkPeak = 0.f;
        }
    }

    FakeTuneEngine::Params p;
    p.natural = pNatural->load() / 100.f;
    p.pitch   = pPitch->load() / 100.f;
    p.timing  = pTiming->load() / 100.f;
    p.vibrato = pVibrato->load() / 100.f;
    p.mix     = pMix->load() / 100.f;
    p.bypass  = pBypass->load() > 0.5f;
    p.ab      = pAb->load() > 0.5f;

    engine.process (buffer.getArrayOfWritePointers(), nch, n, p);
}

float KuzkoFakeTuneProcessor::getWavePoint (int indexFromOldest) const
{
    const int h = waveHead.load();
    return wave[(h + indexFromOldest) % kWavePoints].load();
}

AudioProcessorEditor* KuzkoFakeTuneProcessor::createEditor()
{
    return new KuzkoFakeTuneEditor (*this);
}

void KuzkoFakeTuneProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void KuzkoFakeTuneProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KuzkoFakeTuneProcessor();
}
