#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "FakeTuneEngine.h"

class KuzkoFakeTuneProcessor : public juce::AudioProcessor
{
public:
    KuzkoFakeTuneProcessor();
    ~KuzkoFakeTuneProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Kuzko Fake Tune"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;

    // Pour l'affichage "INPUT" : niveau crête de l'entrée, un point toutes les ~10 ms
    static constexpr int kWavePoints = 200;
    float getWavePoint (int indexFromOldest) const;

private:
    FakeTuneEngine engine;

    std::atomic<float>* pNatural = nullptr;
    std::atomic<float>* pPitch = nullptr;
    std::atomic<float>* pTiming = nullptr;
    std::atomic<float>* pVibrato = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pBypass = nullptr;
    std::atomic<float>* pAb = nullptr;

    std::atomic<float> wave[kWavePoints];
    std::atomic<int> waveHead { 0 };
    int chunkLen = 480, chunkCount = 0;
    float chunkPeak = 0.f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KuzkoFakeTuneProcessor)
};
