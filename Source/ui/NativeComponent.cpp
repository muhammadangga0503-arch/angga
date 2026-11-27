#include "NativeComponent.h"

namespace
{
    const char* kNames[] = { "Kick In","Kick Out","Snare","Hi-Hat","Bass","Gtr","Keys","Vox" };

    void styleToggle (juce::TextButton& b, juce::Colour on)
    {
        b.setClickingTogglesState (true);
        b.setColour (juce::TextButton::buttonOnColourId, on);
        b.setColour (juce::TextButton::textColourOnId,  juce::Colours::black);
    }
}

NativeComponent::NativeComponent()
{
    setSize (1100, 680);

    title.setText ("ONE MIX HERITAGE V3 — Native Engine (Lite)", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (17.0f, juce::Font::bold)));
    title.setColour (juce::Label::textColourId, juce::Colour (0xfff59e0b));
    addAndMakeVisible (title);

    audioSetupBtn.onClick = [this] { host.showAudioSettings(); };
    addAndMakeVisible (audioSetupBtn);

    for (int c = 0; c < GraphEngine::kNumCh; ++c)
    {
        auto& s = strips[(size_t) c];

        s.name.setText (juce::String (c + 1).paddedLeft ('0', 2) + "  " + kNames[c],
                        juce::dontSendNotification);
        s.name.setJustificationType (juce::Justification::centred);
        s.name.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        addAndMakeVisible (s.name);

        styleToggle (s.solo, juce::Colour (0xfff59e0b));
        styleToggle (s.mute, juce::Colour (0xffef4444));
        s.solo.onClick = [this, c] { host.engine().setChannelSolo (c, strips[(size_t) c].solo.getToggleState()); };
        s.mute.onClick = [this, c] { host.engine().setChannelMute (c, strips[(size_t) c].mute.getToggleState()); };
        addAndMakeVisible (s.solo);
        addAndMakeVisible (s.mute);

        s.fader.setSliderStyle (juce::Slider::LinearVertical);
        s.fader.setRange (0.0, 1.0, 0.001);
        s.fader.setValue (0.76, juce::dontSendNotification);
        s.fader.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.fader.setColour (juce::Slider::thumbColourId, juce::Colour (0xffe5e7eb));
        s.fader.onValueChange = [this, c] { host.engine().setChannelFader (c, (float) strips[(size_t) c].fader.getValue()); };
        addAndMakeVisible (s.fader);
    }

    masterLabel.setText ("M1 MAIN PA", juce::dontSendNotification);
    masterLabel.setJustificationType (juce::Justification::centred);
    masterLabel.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    masterLabel.setColour (juce::Label::textColourId, juce::Colour (0xffef4444));
    addAndMakeVisible (masterLabel);

    masterFader.setSliderStyle (juce::Slider::LinearVertical);
    masterFader.setRange (0.0, 1.0, 0.001);
    masterFader.setValue (0.78, juce::dontSendNotification);
    masterFader.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    masterFader.onValueChange = [this] { host.engine().setMasterFader ((float) masterFader.getValue()); };
    addAndMakeVisible (masterFader);

    startTimerHz (20);
}

NativeComponent::~NativeComponent() = default;

void NativeComponent::timerCallback()
{
    for (int c = 0; c < GraphEngine::kNumCh; ++c)
        chMeter[(size_t) c] = host.engine().getChannelMeter (c);
    mMeterL = host.engine().getMasterMeterL();
    mMeterR = host.engine().getMasterMeterR();
    repaint();
}

void NativeComponent::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff14181c));

    auto drawMeter = [&g] (juce::Rectangle<int> r, float level)
    {
        if (r.isEmpty()) return;
        g.setColour (juce::Colour (0xff0d1015));
        g.fillRect (r);
        const int h = juce::roundToInt (juce::jlimit (0.0f, 1.0f, level * 1.2f) * (float) r.getHeight());
        auto fill = r.removeFromBottom (h);
        g.setColour (level > 0.9f ? juce::Colour (0xffef4444)
                                  : level > 0.7f ? juce::Colour (0xfff59e0b)
                                                 : juce::Colour (0xff10b981));
        g.fillRect (fill);
    };

    for (int c = 0; c < GraphEngine::kNumCh; ++c)
        drawMeter (strips[(size_t) c].meterBounds, chMeter[(size_t) c]);

    drawMeter (masterMeterL, mMeterL);
    drawMeter (masterMeterR, mMeterR);
}

void NativeComponent::resized()
{
    auto area = getLocalBounds().reduced (8);

    auto top = area.removeFromTop (32);
    audioSetupBtn.setBounds (top.removeFromRight (190));
    title.setBounds (top);
    area.removeFromTop (6);

    const int cols  = GraphEngine::kNumCh + 1;        // 8 strips + master
    const int colW  = area.getWidth() / cols;

    auto layoutStrip = [] (juce::Rectangle<int> col,
                           juce::Label& name, juce::TextButton& solo,
                           juce::TextButton& mute, juce::Slider& fader,
                           juce::Rectangle<int>& meterOut)
    {
        col.reduce (3, 3);
        name.setBounds (col.removeFromTop (18));
        auto sw = col.removeFromTop (24);
        solo.setBounds (sw.removeFromLeft (sw.getWidth() / 2).reduced (1));
        mute.setBounds (sw.reduced (1));
        col.removeFromTop (4);

        auto meter = col.removeFromRight (12);
        col.removeFromRight (4);
        fader.setBounds (col);
        meterOut = meter;
    };

    for (int c = 0; c < GraphEngine::kNumCh; ++c)
    {
        auto& s = strips[(size_t) c];
        layoutStrip (area.removeFromLeft (colW), s.name, s.solo, s.mute, s.fader, s.meterBounds);
    }

    // Master column
    auto col = area; col.reduce (3, 3);
    masterLabel.setBounds (col.removeFromTop (18));
    col.removeFromTop (28);
    auto meters = col.removeFromRight (26);
    col.removeFromRight (4);
    masterFader.setBounds (col);
    masterMeterL = meters.removeFromLeft (12);
    meters.removeFromLeft (2);
    masterMeterR = meters;
}
