#include "AudioHost.h"

AudioHost::AudioHost()
{
    // 2 outputs (stereo M1). Request up to 64 inputs; the device decides.
    devMgr.initialise (64, 2, nullptr, true);
    rebuild();
    devMgr.addAudioCallback (&player);
    devMgr.addChangeListener (this);
}

AudioHost::~AudioHost()
{
    devMgr.removeChangeListener (this);
    devMgr.removeAudioCallback (&player);
    player.setProcessor (nullptr);
}

void AudioHost::rebuild()
{
    double sr    = 48000.0;
    int    block = 512;
    int    ins   = 2;

    if (auto* dev = devMgr.getCurrentAudioDevice())
    {
        sr    = dev->getCurrentSampleRate();
        block = dev->getCurrentBufferSizeSamples();
        ins   = dev->getActiveInputChannels().countNumberOfSetBits();
    }

    player.setProcessor (nullptr);
    graphEngine.prepare (sr, block, juce::jmax (0, ins));
    player.setProcessor (&graphEngine.getGraph());
}

void AudioHost::changeListenerCallback (juce::ChangeBroadcaster*)
{
    rebuild();
}

void AudioHost::showAudioSettings()
{
    auto selector = std::make_unique<juce::AudioDeviceSelectorComponent> (
        devMgr, 0, 64, 0, 8, false, false, true, false);
    selector->setSize (560, 480);

    juce::DialogWindow::LaunchOptions o;
    o.content.setOwned (selector.release());
    o.dialogTitle                  = "ASIO / Audio Device Setup";
    o.dialogBackgroundColour       = juce::Colour (0xff14181c);
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar            = true;
    o.resizable                    = true;
    o.launchAsync();
}
