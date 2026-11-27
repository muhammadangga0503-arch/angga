#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "engine/GraphEngine.h"

/**
    AudioHost
    ---------
    Shared audio backend for BOTH UI modes (native-lite and WebView2).
    Owns the device, the AudioProcessorPlayer and the AudioProcessorGraph
    (GraphEngine), so the UI layer is just a thin skin on top. Keeping the
    backend identical is what lets the lightweight native UI and the WebView UI
    behave the same — only their rendering differs.
*/
class AudioHost : public juce::ChangeListener
{
public:
    AudioHost();
    ~AudioHost() override;

    GraphEngine&              engine()        { return graphEngine; }
    juce::AudioDeviceManager& deviceManager() { return devMgr; }

    /** Launch the ASIO / device selector dialog. */
    void showAudioSettings();

    void changeListenerCallback (juce::ChangeBroadcaster*) override;

private:
    void rebuild();

    juce::AudioDeviceManager   devMgr;
    juce::AudioProcessorPlayer player;
    GraphEngine                graphEngine;
};
