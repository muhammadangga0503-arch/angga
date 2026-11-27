#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <array>

/**
    onemix::  built-in DSP "plugins".
    ---------------------------------
    Each is a real juce::AudioProcessor, exactly like the `onemix::CompressorPlugin`
    family found inside ONE_MIX_PRO.exe. They are inserted as nodes into an
    AudioProcessorGraph (see GraphEngine), which is driven by ASIO through an
    AudioProcessorPlayer — the same engine model as the reference .exe.
*/
namespace onemix
{
    inline void panGains (float pan, float& l, float& r) noexcept
    {
        const float p = juce::jlimit (-1.0f, 1.0f, pan);
        const float a = (p * 0.5f + 0.5f) * juce::MathConstants<float>::halfPi;
        l = std::cos (a);
        r = std::sin (a);
    }

    //==========================================================================
    /** Common boilerplate for a minimal AudioProcessor. */
    class ProcessorBase : public juce::AudioProcessor
    {
    public:
        explicit ProcessorBase (BusesProperties props, juce::String nm)
            : AudioProcessor (std::move (props)), procName (std::move (nm)) {}

        const juce::String getName() const override        { return procName; }
        bool  acceptsMidi() const override                 { return false; }
        bool  producesMidi() const override                { return false; }
        bool  isMidiEffect() const override                { return false; }
        double getTailLengthSeconds() const override       { return 0.0; }
        int   getNumPrograms() override                    { return 1; }
        int   getCurrentProgram() override                 { return 0; }
        void  setCurrentProgram (int) override             {}
        const juce::String getProgramName (int) override   { return {}; }
        void  changeProgramName (int, const juce::String&) override {}
        bool  hasEditor() const override                   { return false; }
        juce::AudioProcessorEditor* createEditor() override { return nullptr; }
        void  getStateInformation (juce::MemoryBlock&) override {}
        void  setStateInformation (const void*, int) override {}
        void  releaseResources() override                  {}

    private:
        juce::String procName;
    };

    //==========================================================================
    /** 4-band parametric EQ (low shelf / 2 bells / high shelf), mono. */
    class EqProcessor : public ProcessorBase
    {
    public:
        EqProcessor()
            : ProcessorBase (BusesProperties()
                                 .withInput  ("In",  juce::AudioChannelSet::mono(), true)
                                 .withOutput ("Out", juce::AudioChannelSet::mono(), true),
                             "ONE MIX EQ") {}

        void setBandGainDb (int band, float db)
        {
            if (juce::isPositiveAndBelow (band, 4))
            {
                gains[(size_t) band] = juce::jlimit (-18.0f, 18.0f, db);
                dirty = true;
            }
        }
        void setEnabled (bool e) { enabled = e; }

        void prepareToPlay (double sr, int block) override
        {
            sampleRate = sr;
            juce::dsp::ProcessSpec spec { sr, (juce::uint32) block, 1 };
            for (auto& f : filt) f.prepare (spec);
            updateCoeffs();
        }

        void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
        {
            if (! enabled) return;
            if (dirty) { updateCoeffs(); dirty = false; }
            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> ctx (block.getSingleChannelBlock (0));
            for (auto& f : filt) f.process (ctx);
        }

    private:
        using Flt = juce::dsp::IIR::Filter<float>;
        using Co  = juce::dsp::IIR::Coefficients<float>;

        void updateCoeffs()
        {
            const float q = 0.9f;
            *filt[0].coefficients = *Co::makeLowShelf  (sampleRate,   80.0f, q, juce::Decibels::decibelsToGain (gains[0]));
            *filt[1].coefficients = *Co::makePeakFilter (sampleRate,  420.0f, q, juce::Decibels::decibelsToGain (gains[1]));
            *filt[2].coefficients = *Co::makePeakFilter (sampleRate, 3200.0f, q, juce::Decibels::decibelsToGain (gains[2]));
            *filt[3].coefficients = *Co::makeHighShelf  (sampleRate,12000.0f, q, juce::Decibels::decibelsToGain (gains[3]));
        }

        double sampleRate = 48000.0;
        std::array<Flt, 4> filt;
        std::array<std::atomic<float>, 4> gains { { {0.0f}, {0.0f}, {0.0f}, {0.0f} } };
        std::atomic<bool> enabled { true };
        std::atomic<bool> dirty   { true };
    };

    //==========================================================================
    /** Noise gate, mono. */
    class GateProcessor : public ProcessorBase
    {
    public:
        GateProcessor()
            : ProcessorBase (BusesProperties()
                                 .withInput  ("In",  juce::AudioChannelSet::mono(), true)
                                 .withOutput ("Out", juce::AudioChannelSet::mono(), true),
                             "ONE MIX Gate") {}

        void setEnabled (bool e) { enabled = e; }
        void setParams (float thrDb, float ratio, float atkMs, float relMs)
        {
            gate.setThreshold (thrDb);
            gate.setRatio     (juce::jmax (1.0f, ratio));
            gate.setAttack    (juce::jmax (0.01f, atkMs));
            gate.setRelease   (juce::jmax (1.0f, relMs));
        }

        void prepareToPlay (double sr, int block) override
        {
            gate.prepare ({ sr, (juce::uint32) block, 1 });
            gate.setThreshold (-45.0f); gate.setRatio (10.0f);
            gate.setAttack (1.0f);      gate.setRelease (120.0f);
        }
        void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
        {
            if (! enabled) return;
            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> ctx (block.getSingleChannelBlock (0));
            gate.process (ctx);
        }
    private:
        juce::dsp::NoiseGate<float> gate;
        std::atomic<bool> enabled { false };
    };

    //==========================================================================
    /** Compressor + makeup, mono. */
    class CompressorProcessor : public ProcessorBase
    {
    public:
        CompressorProcessor()
            : ProcessorBase (BusesProperties()
                                 .withInput  ("In",  juce::AudioChannelSet::mono(), true)
                                 .withOutput ("Out", juce::AudioChannelSet::mono(), true),
                             "ONE MIX Compressor") {}

        void setEnabled (bool e) { enabled = e; }
        void setParams (float thrDb, float ratio, float atkMs, float relMs, float makeupDb)
        {
            comp.setThreshold (thrDb);
            comp.setRatio     (juce::jmax (1.0f, ratio));
            comp.setAttack    (juce::jmax (0.01f, atkMs));
            comp.setRelease   (juce::jmax (1.0f, relMs));
            makeup.setGainDecibels (makeupDb);
        }

        void prepareToPlay (double sr, int block) override
        {
            juce::dsp::ProcessSpec spec { sr, (juce::uint32) block, 1 };
            comp.prepare (spec); makeup.prepare (spec);
            comp.setThreshold (-18.0f); comp.setRatio (4.0f);
            comp.setAttack (12.0f);     comp.setRelease (120.0f);
            makeup.setRampDurationSeconds (0.02);
        }
        void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
        {
            if (! enabled) return;
            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> ctx (block.getSingleChannelBlock (0));
            comp.process (ctx);
            makeup.process (ctx);
        }
    private:
        juce::dsp::Compressor<float> comp;
        juce::dsp::Gain<float>       makeup;
        std::atomic<bool> enabled { false };
    };

    //==========================================================================
    /** Channel fader + constant-power pan + mute. Mono in -> stereo out.
        Also stores a post-fader peak meter for the UI. */
    class GainPanProcessor : public ProcessorBase
    {
    public:
        GainPanProcessor()
            : ProcessorBase (BusesProperties()
                                 .withInput  ("In",  juce::AudioChannelSet::mono(),   true)
                                 .withOutput ("Out", juce::AudioChannelSet::stereo(), true),
                             "ONE MIX Fader") {}

        void setGain (float g)  { gain = juce::jlimit (0.0f, 1.0f, g); }
        void setPan  (float p)  { pan  = juce::jlimit (-1.0f, 1.0f, p); }
        void setMute (bool m)   { muted = m; }
        float getMeter() const  { return meter.load(); }

        void prepareToPlay (double, int) override {}

        void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
        {
            const int n = buffer.getNumSamples();
            const float g = muted.load() ? 0.0f : gain.load();
            float lG, rG; panGains (pan.load(), lG, rG);

            float peak = 0.0f;
            auto* ch0 = buffer.getWritePointer (0);

            if (buffer.getNumChannels() > 1)
            {
                auto* ch1 = buffer.getWritePointer (1);
                for (int i = 0; i < n; ++i)
                {
                    const float s = ch0[i] * g;
                    peak = juce::jmax (peak, std::abs (s));
                    ch0[i] = s * lG;
                    ch1[i] = s * rG;
                }
            }
            else
            {
                for (int i = 0; i < n; ++i) { ch0[i] *= g; peak = juce::jmax (peak, std::abs (ch0[i])); }
            }
            meter.store (peak);
        }
    private:
        std::atomic<float> gain  { 0.76f };
        std::atomic<float> pan   { 0.0f };
        std::atomic<bool>  muted { false };
        std::atomic<float> meter { 0.0f };
    };

    //==========================================================================
    /** Master bus: brickwall limiter + master fader + stereo meter. Stereo. */
    class MasterBusProcessor : public ProcessorBase
    {
    public:
        MasterBusProcessor()
            : ProcessorBase (BusesProperties()
                                 .withInput  ("In",  juce::AudioChannelSet::stereo(), true)
                                 .withOutput ("Out", juce::AudioChannelSet::stereo(), true),
                             "ONE MIX Master") {}

        void setGain (float g) { gain = juce::jlimit (0.0f, 1.0f, g); }
        void setMute (bool m)  { muted = m; }
        void setLimiter (bool on) { limiterOn = on; }
        float getMeterL() const { return meterL.load(); }
        float getMeterR() const { return meterR.load(); }

        void prepareToPlay (double sr, int block) override
        {
            juce::dsp::ProcessSpec spec { sr, (juce::uint32) block, 2 };
            limiter.prepare (spec);
            limiter.setThreshold (-0.3f);
            limiter.setRelease (80.0f);
        }
        void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
        {
            const int n = buffer.getNumSamples();
            juce::dsp::AudioBlock<float> block (buffer);

            if (limiterOn.load())
            {
                juce::dsp::ProcessContextReplacing<float> ctx (block);
                limiter.process (ctx);
            }
            const float g = muted.load() ? 0.0f : gain.load();
            buffer.applyGain (g);

            meterL.store (buffer.getNumChannels() > 0 ? buffer.getMagnitude (0, 0, n) : 0.0f);
            meterR.store (buffer.getNumChannels() > 1 ? buffer.getMagnitude (1, 0, n) : 0.0f);
        }
    private:
        juce::dsp::Limiter<float> limiter;
        std::atomic<float> gain   { 0.78f };
        std::atomic<bool>  muted  { false };
        std::atomic<bool>  limiterOn { true };
        std::atomic<float> meterL { 0.0f };
        std::atomic<float> meterR { 0.0f };
    };

} // namespace onemix
