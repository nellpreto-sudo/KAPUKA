#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

juce::AudioProcessorValueTreeState::ParameterLayout KapukaAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    const auto f = [&layout] (const char* id, const char* name, float lo, float hi, float step, float def)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, step), def));
    };
    const auto b = [&layout] (const char* id, const char* name, bool def)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };
    const auto c = [&layout] (const char* id, const char* name, StringArray items, int def)
    {
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def));
    };

    const kapuka::Params d;
    const auto pc = [] (float v) { return std::round (v * 100.0f); };

    f ("inGain", "Input", -18, 18, 0.1f, 0);
    f ("outGain", "Output", -18, 18, 0.1f, 0);

    b ("drvOn", "Drive On", true);
    c ("color", "Color", { "A", "B", "C" }, d.color);
    f ("drive", "Drive", 0, 100, 1, pc (d.drive));
    b ("hpf", "Hi-Pass", d.hpf);

    b ("harmOn", "Harmonics On", true);
    c ("harmFreq", "Harmonics Freq", { "50 Hz", "80 Hz" }, d.harmFreq);
    f ("harm", "Harmonics", 0, 100, 1, pc (d.harm));

    b ("compOn", "Comp On", true);
    c ("compMode", "Comp Mode", { "A", "B" }, d.compMode);
    f ("comp", "Compression", 0, 100, 1, pc (d.comp));
    f ("compMix", "Comp Mix", 0, 100, 1, pc (d.compMix));

    b ("liftOn", "Lift On", true);
    f ("lift", "Lift", 0, 100, 1, pc (d.lift));

    b ("eqOn", "Harmonic EQ On", d.eqOn);
    f ("eq40",  "EQ 40 Hz",  0, 6, 0.1f, d.eq[0]);
    f ("eq100", "EQ 100 Hz", 0, 6, 0.1f, d.eq[1]);
    f ("eq3k",  "EQ 3 kHz",  0, 6, 0.1f, d.eq[2]);
    f ("eq10k", "EQ 10 kHz", 0, 6, 0.1f, d.eq[3]);
    f ("eq20k", "EQ 20 kHz", 0, 6, 0.1f, d.eq[4]);

    c ("parTap", "Parallel Tap", { "Pre EQ", "Post EQ" }, 0);
    b ("subOn", "Sub On", d.parOn[0]);    f ("sub",  "Sub",  0, 100, 1, pc (d.par[0]));
    b ("lowOn", "Low On", d.parOn[1]);    f ("low",  "Low",  0, 100, 1, pc (d.par[1]));
    b ("loudOn", "Loud On", d.parOn[2]);  f ("loud", "Loud", 0, 100, 1, pc (d.par[2]));
    b ("gritOn", "Grit On", d.parOn[3]);  f ("grit", "Grit", 0, 100, 1, pc (d.par[3]));

    b ("match", "Gain Match", false);
    c ("os", "Oversampling", { "1x", "2x", "4x" }, 1);
    b ("bypass", "Bypass", false);
    return layout;
}

KapukaAudioProcessor::KapukaAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "KAPUKA_STATE", createLayout())
{
    slotState[0] = apvts.copyState();
    slotState[1] = slotState[0].createCopy();
}

bool KapukaAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return l.getMainInputChannelSet() == out
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

juce::AudioProcessorParameter* KapukaAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter ("bypass");
}

kapuka::Params KapukaAudioProcessor::readParams() const
{
    const auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const auto on = [&v] (const char* id) { return v (id) > 0.5f; };

    kapuka::Params p;
    p.driveOn = on ("drvOn");  p.color = (int) v ("color");  p.drive = v ("drive") * 0.01f;  p.hpf = on ("hpf");
    p.harmOn = on ("harmOn");  p.harmFreq = (int) v ("harmFreq");  p.harm = v ("harm") * 0.01f;
    p.compOn = on ("compOn");  p.compMode = (int) v ("compMode");
    p.comp = v ("comp") * 0.01f;  p.compMix = v ("compMix") * 0.01f;
    p.liftOn = on ("liftOn");  p.lift = v ("lift") * 0.01f;
    p.eqOn = on ("eqOn");
    p.eq[0] = v ("eq40"); p.eq[1] = v ("eq100"); p.eq[2] = v ("eq3k"); p.eq[3] = v ("eq10k"); p.eq[4] = v ("eq20k");
    p.tapPostEq = v ("parTap") > 0.5f;
    p.parOn[0] = on ("subOn"); p.parOn[1] = on ("lowOn"); p.parOn[2] = on ("loudOn"); p.parOn[3] = on ("gritOn");
    p.par[0] = v ("sub") * 0.01f; p.par[1] = v ("low") * 0.01f; p.par[2] = v ("loud") * 0.01f; p.par[3] = v ("grit") * 0.01f;
    return p;
}

void KapukaAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = juce::jmax (8000.0, sampleRate);
    maxBlock = juce::jmax (32, samplesPerBlock);

    for (size_t i = 0; i < oversamplers.size(); ++i)
    {
        oversamplers[i] = std::make_unique<juce::dsp::Oversampling<float>> (
            (size_t) 2, i + 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
        oversamplers[i]->initProcessing ((size_t) maxBlock);
    }

    monoScratch.setSize (1, maxBlock);
    bypassDelay.prepare ({ sr, (juce::uint32) maxBlock, 2 });
    bypassDelay.reset();

    lastIn = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("inGain")->load());
    lastOut = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("outGain")->load());
    matchInMs = matchOutMs = 0.0;
    matchGain = 1.0f;
    inLevel = outLevel = LevelState();

    osIndex = -1;
    updateOversampling ((int) apvts.getRawParameterValue ("os")->load());
}

void KapukaAudioProcessor::updateOversampling (int index)
{
    index = juce::jlimit (0, 2, index);
    if (index == osIndex)
        return;

    osIndex = index;
    int latency = 0;
    if (index > 0)
    {
        auto& os = *oversamplers[(size_t) index - 1];
        os.reset();
        latency = juce::roundToInt (os.getLatencyInSamples());
    }
    engine.prepare (sr * (double) (1 << index));
    bypassDelay.setDelay ((float) latency);
    setLatencySamples (latency);
}

void KapukaAudioProcessor::measure (const float* L, const float* R, int n, LevelState& s,
                                    std::atomic<float>& peak, std::atomic<float>& rms)
{
    const double coef = 1.0 - std::exp (-1.0 / (0.3 * sr));
    const float decay = (float) std::exp (-0.115129 * 20.0 / sr);   // 20 dB/s
    for (int i = 0; i < n; ++i)
    {
        s.peak = juce::jmax (std::abs (L[i]), std::abs (R[i]), s.peak * decay);
        s.ms += coef * (0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]) - s.ms);
    }
    peak.store (s.peak);
    rms.store ((float) std::sqrt (s.ms));
}

void KapukaAudioProcessor::processChunk (float* L, float* R, int n)
{
    float* chans[2] = { L, R };
    juce::AudioBuffer<float> buf (chans, 2, n);
    const auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const double matchCoef = 1.0 - std::exp (-1.0 / (0.4 * sr));
    const auto accumulate = [&] (double& ms)
    {
        for (int i = 0; i < n; ++i)
            ms += matchCoef * (0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]) - ms);
    };

    rawPeak.store (juce::jmax (rawPeak.load(), buf.getMagnitude (0, n)));
    accumulate (matchInMs);          // referencia = sinal original (antes do Input)

    const float inG = juce::Decibels::decibelsToGain (v ("inGain"));
    buf.applyGainRamp (0, n, lastIn, inG);
    lastIn = inG;
    measure (L, R, n, inLevel, mInPeak, mInRms);

    updateOversampling ((int) v ("os"));
    engine.setParams (readParams());

    if (osIndex == 0)
    {
        engine.process (L, R, n);
    }
    else
    {
        auto& os = *oversamplers[(size_t) osIndex - 1];
        juce::dsp::AudioBlock<float> block (buf);
        auto up = os.processSamplesUp (block);
        engine.process (up.getChannelPointer (0), up.getChannelPointer (1), (int) up.getNumSamples());
        os.processSamplesDown (block);
    }
    mGr.store ((float) engine.takeGainReduction());

    accumulate (matchOutMs);
    float target = 1.0f;
    if (v ("match") > 0.5f && matchInMs > 1.0e-9 && matchOutMs > 1.0e-9)
        target = juce::jlimit (0.125f, 4.0f, (float) std::sqrt (matchInMs / matchOutMs));
    matchGain += (target - matchGain) * (float) (1.0 - std::exp (-(double) n / (0.3 * sr)));

    const float outG = juce::Decibels::decibelsToGain (v ("outGain")) * matchGain;
    buf.applyGainRamp (0, n, lastOut, outG);
    lastOut = outG;
    measure (L, R, n, outLevel, mOutPeak, mOutRms);
}

void KapukaAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    if (total <= 0 || buffer.getNumChannels() < 1 || oversamplers[0] == nullptr)
        return;

    if (apvts.getRawParameterValue ("bypass")->load() > 0.5f)
    {
        juce::MidiBuffer none;
        processBlockBypassed (buffer, none);
        return;
    }

    const bool mono = buffer.getNumChannels() < 2;
    for (int start = 0; start < total; start += maxBlock)
    {
        const int n = juce::jmin (maxBlock, total - start);
        float* L = buffer.getWritePointer (0, start);
        float* R = nullptr;
        if (mono)
        {
            monoScratch.copyFrom (0, 0, L, n);
            R = monoScratch.getWritePointer (0);
        }
        else
            R = buffer.getWritePointer (1, start);

        processChunk (L, R, n);
    }
}

void KapukaAudioProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::dsp::AudioBlock<float> block (buffer);
    auto sub = block.getSubsetChannelBlock (0, (size_t) juce::jmin (2, buffer.getNumChannels()));
    juce::dsp::ProcessContextReplacing<float> ctx (sub);
    bypassDelay.process (ctx);
    mGr.store (0.0f);
}

KapukaAudioProcessor::Meters KapukaAudioProcessor::getMeters() const noexcept
{
    return { mInPeak.load(), mInRms.load(), mOutPeak.load(), mOutRms.load(), mGr.load() };
}

//==============================================================================
void KapukaAudioProcessor::applyPreset (int index)
{
    const auto& list = kapuka::getPresets();
    presetIndex = juce::jlimit (0, (int) list.size() - 1, index);

    const auto set = [] (juce::RangedAudioParameter* p, float norm)
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (norm);
        p->endChangeGesture();
    };

    // repor o som por defeito (mantem niveis, qualidade e bypass)
    for (auto* base : getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (base))
        {
            const auto id = p->getParameterID();
            if (id != "inGain" && id != "outGain" && id != "os" && id != "bypass" && id != "match")
                set (p, p->getDefaultValue());
        }

    for (const auto& kv : list[(size_t) presetIndex].values)
        if (auto* p = apvts.getParameter (kv.first))
            set (p, p->convertTo0to1 (kv.second));
}

void KapukaAudioProcessor::switchSlot (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == currentSlot)
        return;

    slotState[currentSlot] = apvts.copyState();
    currentSlot = slot;
    apvts.replaceState (slotState[slot].createCopy());
}

void KapukaAudioProcessor::copyAtoB()
{
    if (currentSlot == 0)
        slotState[1] = apvts.copyState().createCopy();
    else
        apvts.replaceState (slotState[0].createCopy());
}

void KapukaAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", presetIndex, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void KapukaAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            presetIndex = juce::jlimit (0, (int) kapuka::getPresets().size() - 1, (int) tree.getProperty ("preset", 0));
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* KapukaAudioProcessor::createEditor() { return new KapukaEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KapukaAudioProcessor(); }
