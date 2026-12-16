#pragma once

#include "PluginProcessor.h"

namespace kui
{
const juce::Colour bg     (0xff14181a);
const juce::Colour panelTop (0xff272d30);
const juce::Colour panelBot (0xff1a1f21);
const juce::Colour edge   (0xff394246);
const juce::Colour green  (0xff45e6a6);
const juce::Colour amber  (0xffffb340);
const juce::Colour red    (0xffff4d4d);
const juce::Colour white  (0xffeef4f0);
const juce::Colour dim    (0xff939e9b);
const juce::Colour well   (0xff080a09);

constexpr int W = 960, H = 500;

inline juce::Font font (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}
}

class KapukaLnF : public juce::LookAndFeel_V4
{
public:
    KapukaLnF();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float pos, float a0, float a1, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float pos, float, float,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    int getSliderThumbRadius (juce::Slider&) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};

// knob/fader com rotulo, valor e ligacao ao parametro
class Control : public juce::Component
{
public:
    Control (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& title,
             const juce::String& suffix, juce::Colour accent, bool vertical = false);
    void resized() override;
    void paint (juce::Graphics&) override;

    juce::Slider slider;

private:
    juce::String title, suffix;
    bool vertical;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// botao ligado a um parametro booleano
class Toggle : public juce::TextButton
{
public:
    Toggle (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& text, juce::Colour accent);

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

// selector segmentado ligado a um parametro de escolha
class Segments : public juce::Component
{
public:
    Segments (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::StringArray& labels, juce::Colour accent);
    void resized() override;

private:
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

class KapukaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KapukaEditor (KapukaAudioProcessor&);
    ~KapukaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void layoutCanvas();
    void paintBackdrop (juce::Graphics&);
    void drawMeter (juce::Graphics&, juce::Rectangle<int>, float peak, float rms);
    void drawGainReduction (juce::Graphics&);
    void drawEqCurve (juce::Graphics&, juce::Rectangle<float>);
    void drawPresetName (juce::Graphics&);

    // camada que desenha em coordenadas do canvas
    struct Layer : juce::Component
    {
        Layer() { setInterceptsMouseClicks (false, false); }
        std::function<void (juce::Graphics&)> onPaint;
        void paint (juce::Graphics& g) override
        {
            g.setOrigin (-getX(), -getY());
            if (onPaint) onPaint (g);
        }
    };

    KapukaAudioProcessor& proc;
    KapukaLnF lnf;
    juce::Component canvas;   // tamanho fixo, escalado para a janela
    Layer backdrop, inMeterView, outMeterView, grView, curveView, presetView;

    Control inGain, outGain, drive, harm, comp, compMix, lift, eq40, eq100, eq3k, eq10k, eq20k, sub, low, loud, grit;
    Toggle drvOn, hpf, harmOn, compOn, liftOn, eqOn, subOn, lowOn, loudOn, gritOn, match, bypass;
    Segments color, harmFreq, compMode, parTap, os;

    juce::TextButton prevPreset { "<" }, nextPreset { ">" }, slotA { "A" }, slotB { "B" }, copyAB { "A>B" }, cal { "CAL" };

    KapukaAudioProcessor::Meters meters {};
    float grShown = 0.0f;
    int calTicks = 0, shownPreset = -1;
    float holdIn = 0.0f, holdOut = 0.0f;
    int holdInTicks = 0, holdOutTicks = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KapukaEditor)
};
