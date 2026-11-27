#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include "plugins/OneMixPlugins.h"

/**
    GraphEngine
    -----------
    The ONE_MIX_PRO audio model: a juce::AudioProcessorGraph whose nodes are
    onemix:: AudioProcessor "plugins". Per channel the signal flows

        HW input ─► EQ ─► Compressor ─► Gate ─► Fader/Pan ─► (sum) ─► Master ─► out

    The graph itself is a juce::AudioProcessor, so it is driven by an
    AudioProcessorPlayer connected to the ASIO device — exactly like the .exe.

    This demo wires kNumCh input strips into one master (M1). Scale to 72 inputs
    and 4 masters by extending the loops / adding master nodes the same way.
*/
class GraphEngine
{
public:
    static constexpr int kNumCh = 8;

    GraphEngine();

    /** (Re)build the graph for the given device I/O and prepare it. */
    void prepare (double sampleRate, int blockSize, int numDeviceInputs);

    juce::AudioProcessorGraph& getGraph() { return graph; }

    // --- Control surface (called from the WebView bridge) -------------------
    void setChannelFader (int ch, float v);
    void setChannelMute  (int ch, bool m);
    void setChannelSolo  (int ch, bool s);
    void setChannelEq    (int ch, int band, float db);
    void setMasterFader  (float v);

    // --- Metering -----------------------------------------------------------
    float getChannelMeter (int ch) const;
    float getMasterMeterL() const;
    float getMasterMeterR() const;

private:
    void recomputeMutes();

    using Graph = juce::AudioProcessorGraph;
    using Node  = Graph::Node;

    Graph graph;

    struct Strip
    {
        onemix::EqProcessor*         eq   = nullptr;
        onemix::CompressorProcessor* comp = nullptr;
        onemix::GateProcessor*       gate = nullptr;
        onemix::GainPanProcessor*    fader = nullptr;
        bool solo = false;
        bool mute = false;
    };

    std::array<Strip, kNumCh> strips {};
    onemix::MasterBusProcessor* master = nullptr;
    int builtChannels = 0;
};
