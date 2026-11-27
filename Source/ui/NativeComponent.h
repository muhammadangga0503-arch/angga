#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include "AudioHost.h"

/**
    NativeComponent — the lightweight UI (default / 2 GB-friendly).
    No browser engine: the console is drawn with plain JUCE widgets, so RAM stays
    around 40–80 MB. Same AudioHost / AudioProcessorGraph backend as the WebView
    build, so audio behaviour is identical.
*/
class NativeComponent : public juce::Component,
                        private juce::Timer
{
public:
    NativeComponent();
    ~NativeComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    AudioHost host;

    juce::Label      title;
    juce::TextButton audioSetupBtn { "ASIO / AUDIO SETUP" };

    struct Strip
    {
        juce::Label      name;
        juce::TextButton solo { "SOLO" }, mute { "MUTE" };
        juce::Slider     fader;
        juce::Rectangle<int> meterBounds;
    };

    std::array<Strip, GraphEngine::kNumCh> strips;

    juce::Label  masterLabel;
    juce::Slider masterFader;
    juce::Rectangle<int> masterMeterL, masterMeterR;

    std::array<float, GraphEngine::kNumCh> chMeter {};
    float mMeterL = 0.0f, mMeterR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NativeComponent)
};
