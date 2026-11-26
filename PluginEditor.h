#pragma once

#include "PluginProcessor.h"
#include <memory>

class KuzkoFakeLnF : public juce::LookAndFeel_V4
{
public:
    KuzkoFakeLnF();

    int getSliderThumbRadius (juce::Slider&) override { return 12; }

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPosProportional,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;
};

class KuzkoFakeTuneEditor : public juce::AudioProcessorEditor,
                            private juce::Timer
{
public:
    explicit KuzkoFakeTuneEditor (KuzkoFakeTuneProcessor&);
    ~KuzkoFakeTuneEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override { repaint(); }
    void setupLinear (juce::Slider&, std::unique_ptr<SliderAtt>&, const char* id, const juce::String& tip);
    static juce::Font F (float size, bool bold = false);

    KuzkoFakeTuneProcessor& proc;
    KuzkoFakeLnF lnf;

    juce::Slider natural, pitch, timing, vibrato, mix;
    std::unique_ptr<SliderAtt> natAtt, pitchAtt, timingAtt, vibAtt, mixAtt;

    juce::ToggleButton bypassBtn, abBtn;
    std::unique_ptr<ButtonAtt> bypassAtt, abAtt;

    juce::TooltipWindow tooltipWindow { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KuzkoFakeTuneEditor)
};
