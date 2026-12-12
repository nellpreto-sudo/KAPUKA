#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <memory>
#include "DSP.h"

class KapukaAudioProcessor : public juce::AudioProcessor
{
public:
    KapukaAudioProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "KAPUKA"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    // ---- ajudas para a interface
    void applyPreset (int index);
    int getPresetIndex() const noexcept { return presetIndex; }
    void switchSlot (int slot);
    void copyAtoB();
    int getSlot() const noexcept { return currentSlot; }

    struct Meters { float inPeak, inRms, outPeak, outRms, gr; };
    Meters getMeters() const noexcept;

    // calibracao da entrada: pico bruto observado desde o ultimo reset
    void resetRawPeak() noexcept { rawPeak.store (0.0f); }
    float getRawPeak() const noexcept { return rawPeak.load(); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    kapuka::Params readParams() const;
    void updateOversampling (int index);
    void processChunk (float* L, float* R, int n);

    struct LevelState { double ms = 0.0; float peak = 0.0f; };
    void measure (const float* L, const float* R, int n, LevelState&, std::atomic<float>& peak, std::atomic<float>& rms);

    double sr = 44100.0;
    int maxBlock = 512;

    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, 2> oversamplers;  // 2x, 4x
    int osIndex = -1;
    kapuka::Engine engine;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> bypassDelay { 2048 };
    juce::AudioBuffer<float> monoScratch;

    float lastIn = 1.0f, lastOut = 1.0f;
    double matchInMs = 0.0, matchOutMs = 0.0;
    float matchGain = 1.0f;

    LevelState inLevel, outLevel;
    std::atomic<float> mInPeak { 0 }, mInRms { 0 }, mOutPeak { 0 }, mOutRms { 0 }, mGr { 0 }, rawPeak { 0 };

    int presetIndex = 0, currentSlot = 0;
    juce::ValueTree slotState[2];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KapukaAudioProcessor)
};
