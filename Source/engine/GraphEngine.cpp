#include "GraphEngine.h"

GraphEngine::GraphEngine() = default;

void GraphEngine::prepare (double sampleRate, int blockSize, int numDeviceInputs)
{
    using IOProc = juce::AudioProcessorGraph::AudioGraphIOProcessor;

    graph.clear();

    const int numOutputs = 2;                    // M1 stereo
    graph.setPlayConfigDetails (juce::jmax (0, numDeviceInputs), numOutputs, sampleRate, blockSize);

    auto inputNode  = graph.addNode (std::make_unique<IOProc> (IOProc::audioInputNode));
    auto outputNode = graph.addNode (std::make_unique<IOProc> (IOProc::audioOutputNode));

    // Master bus node.
    auto masterNode = graph.addNode (std::make_unique<onemix::MasterBusProcessor>());
    master = dynamic_cast<onemix::MasterBusProcessor*> (masterNode->getProcessor());

    const int usable = juce::jmin (kNumCh, juce::jmax (0, numDeviceInputs));
    builtChannels = usable;

    for (int c = 0; c < usable; ++c)
    {
        auto eqNode   = graph.addNode (std::make_unique<onemix::EqProcessor>());
        auto compNode = graph.addNode (std::make_unique<onemix::CompressorProcessor>());
        auto gateNode = graph.addNode (std::make_unique<onemix::GateProcessor>());
        auto gpNode   = graph.addNode (std::make_unique<onemix::GainPanProcessor>());

        auto& s = strips[(size_t) c];
        s.eq    = dynamic_cast<onemix::EqProcessor*>         (eqNode  ->getProcessor());
        s.comp  = dynamic_cast<onemix::CompressorProcessor*> (compNode->getProcessor());
        s.gate  = dynamic_cast<onemix::GateProcessor*>       (gateNode->getProcessor());
        s.fader = dynamic_cast<onemix::GainPanProcessor*>    (gpNode  ->getProcessor());

        // HW input c (mono) -> EQ -> Comp -> Gate -> Fader(stereo)
        graph.addConnection ({ { inputNode->nodeID, c }, { eqNode->nodeID, 0 } });
        graph.addConnection ({ { eqNode->nodeID,   0 }, { compNode->nodeID, 0 } });
        graph.addConnection ({ { compNode->nodeID, 0 }, { gateNode->nodeID, 0 } });
        graph.addConnection ({ { gateNode->nodeID, 0 }, { gpNode->nodeID,   0 } });

        // Fader stereo out -> Master in (summed with every other strip).
        graph.addConnection ({ { gpNode->nodeID, 0 }, { masterNode->nodeID, 0 } });
        graph.addConnection ({ { gpNode->nodeID, 1 }, { masterNode->nodeID, 1 } });
    }

    // Master -> device output 0/1.
    graph.addConnection ({ { masterNode->nodeID, 0 }, { outputNode->nodeID, 0 } });
    graph.addConnection ({ { masterNode->nodeID, 1 }, { outputNode->nodeID, 1 } });

    graph.prepareToPlay (sampleRate, blockSize);

    // A tiny demo preset so a routed signal is audible out of the box.
    if (usable > 0)
    {
        strips[0].comp->setEnabled (true);
        strips[0].comp->setParams (-18.0f, 4.0f, 10.0f, 120.0f, 3.0f);
    }
    recomputeMutes();
}

void GraphEngine::recomputeMutes()
{
    bool anySolo = false;
    for (int c = 0; c < builtChannels; ++c)
        anySolo = anySolo || strips[(size_t) c].solo;

    for (int c = 0; c < builtChannels; ++c)
    {
        auto& s = strips[(size_t) c];
        const bool audible = ! s.mute && (! anySolo || s.solo);
        if (s.fader) s.fader->setMute (! audible);
    }
}

void GraphEngine::setChannelFader (int ch, float v)
{
    if (juce::isPositiveAndBelow (ch, builtChannels) && strips[(size_t) ch].fader)
        strips[(size_t) ch].fader->setGain (v);
}

void GraphEngine::setChannelMute (int ch, bool m)
{
    if (juce::isPositiveAndBelow (ch, builtChannels))
    {
        strips[(size_t) ch].mute = m;
        recomputeMutes();
    }
}

void GraphEngine::setChannelSolo (int ch, bool s)
{
    if (juce::isPositiveAndBelow (ch, builtChannels))
    {
        strips[(size_t) ch].solo = s;
        recomputeMutes();
    }
}

void GraphEngine::setChannelEq (int ch, int band, float db)
{
    if (juce::isPositiveAndBelow (ch, builtChannels) && strips[(size_t) ch].eq)
        strips[(size_t) ch].eq->setBandGainDb (band, db);
}

void GraphEngine::setMasterFader (float v)
{
    if (master) master->setGain (v);
}

float GraphEngine::getChannelMeter (int ch) const
{
    if (juce::isPositiveAndBelow (ch, builtChannels) && strips[(size_t) ch].fader)
        return strips[(size_t) ch].fader->getMeter();
    return 0.0f;
}

float GraphEngine::getMasterMeterL() const { return master ? master->getMeterL() : 0.0f; }
float GraphEngine::getMasterMeterR() const { return master ? master->getMeterR() : 0.0f; }
