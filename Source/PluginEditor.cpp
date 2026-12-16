#include "PluginEditor.h"
#include "Presets.h"

using namespace kui;

namespace
{
const juce::Identifier accentId ("accent"), powerId ("power");

juce::Colour accentOf (juce::Component& c)
{
    return juce::Colour ((juce::uint32) (juce::int64) c.getProperties().getWithDefault (accentId, (juce::int64) green.getARGB()));
}

// posicoes fixas no canvas 960x500
const juce::Rectangle<int> headerR (0, 0, W, 58);
const juce::Rectangle<int> inR (14, 68, 88, 420), outR (862, 68, 86, 420);
const juce::Rectangle<int> driveR (108, 68, 224, 218), harmR (338, 68, 155, 218), compR (499, 68, 240, 218), liftR (745, 68, 111, 218);
const juce::Rectangle<int> eqR (108, 292, 448, 196), parR (562, 292, 294, 196);
const juce::Rectangle<int> curveR (120, 322, 424, 68), grR (589, 112, 133, 16), presetR (354, 17, 178, 24);
const juce::Rectangle<int> inMeterR (30, 104, 56, 236), outMeterR (877, 104, 56, 236);

void drawMetal (juce::Graphics& g, juce::Point<float> c, float r)
{
    // disco de metal escovado: brilho em sectores + riscas concentricas
    constexpr int slices = 72;
    const float step = juce::MathConstants<float>::twoPi / slices;
    for (int i = 0; i < slices; ++i)
    {
        const float t = step * (float) i;
        const float v = juce::jlimit (0.0f, 1.0f, 0.62f + 0.24f * std::cos (2.0f * (t + 0.7f)) + 0.07f * std::cos (4.0f * t));
        juce::Path p;
        p.addPieSegment (c.x - r, c.y - r, r * 2, r * 2, t, t + step * 1.35f, 0.0f);
        g.setColour (juce::Colour (0xff4a5052).interpolatedWith (juce::Colour (0xffeef2f2), v));
        g.fillPath (p);
    }
    for (float k = r - 2.0f; k > 2.0f; k -= 2.0f)
    {
        g.setColour (juce::Colours::black.withAlpha (0.06f));
        g.drawEllipse (c.x - k, c.y - k, k * 2, k * 2, 0.8f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.drawEllipse (c.x - r + 0.8f, c.y - r + 0.8f, r * 2 - 1.6f, r * 2 - 1.6f, 1.0f);
}

void drawScrew (juce::Graphics& g, float x, float y)
{
    g.setColour (juce::Colour (0xff0b0d0e));
    g.fillEllipse (x - 5, y - 5, 10, 10);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff9aa2a4), x - 3, y - 3, juce::Colour (0xff3b4143), x + 3, y + 3, false));
    g.fillEllipse (x - 3.8f, y - 3.8f, 7.6f, 7.6f);
    g.setColour (juce::Colour (0xff1a1d1e));
    g.drawLine (x - 2.4f, y + 1.4f, x + 2.4f, y - 1.4f, 1.3f);
}
}

//==============================================================================
KapukaLnF::KapukaLnF()
{
    setColour (juce::TextButton::textColourOffId, dim);
    setColour (juce::TextButton::textColourOnId, well);
}

void KapukaLnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                  float a0, float a1, juce::Slider& s)
{
    const auto accent = accentOf (s);
    const auto c = juce::Rectangle<int> (x, y, w, h).toFloat().getCentre();
    const float r = (float) juce::jmin (w, h) * 0.5f - 2.0f;
    const float a = a0 + pos * (a1 - a0);
    const auto at = [&c] (float angle, float dist) { return juce::Point<float> (c.x + std::sin (angle) * dist, c.y - std::cos (angle) * dist); };

    // anel de LEDs
    const int ticks = r > 34.0f ? 33 : 23;
    for (int i = 0; i < ticks; ++i)
    {
        const float t = (float) i / (float) (ticks - 1), angle = a0 + t * (a1 - a0);
        const bool lit = t <= pos + 0.001f;
        const juce::Line<float> line (at (angle, r * 0.84f), at (angle, r));
        if (lit)
        {
            g.setColour (accent.withAlpha (0.22f));
            g.drawLine (line, 3.6f);
        }
        g.setColour (lit ? accent : juce::Colour (0xff48524f));
        g.drawLine (line, 1.5f);
    }

    const float body = r * 0.70f;
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (c.x - body - 3, c.y - body, body * 2 + 6, body * 2 + 7);
    g.setColour (juce::Colour (0xff0d1011));
    g.fillEllipse (c.x - body - 2.5f, c.y - body - 2.5f, body * 2 + 5, body * 2 + 5);
    drawMetal (g, c, body);

    g.setColour (juce::Colour (0xff0d1011));
    g.drawLine ({ at (a, body * 0.34f), at (a, body * 0.96f) }, 4.0f);
    g.setColour (accent);
    g.drawLine ({ at (a, body * 0.38f), at (a, body * 0.92f) }, 2.2f);
}

void KapukaLnF::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                  juce::Slider::SliderStyle, juce::Slider& s)
{
    const float cx = (float) x + (float) w * 0.5f;
    g.setColour (juce::Colour (0xff59635f));
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = (float) y + (float) h * (float) i / 10.0f;
        g.fillRect (cx - 17.0f, ty, i % 5 == 0 ? 8.0f : 5.0f, 1.0f);
        g.fillRect (cx + (i % 5 == 0 ? 9.0f : 12.0f), ty, i % 5 == 0 ? 8.0f : 5.0f, 1.0f);
    }
    g.setColour (juce::Colour (0xff070909));
    g.fillRoundedRectangle (cx - 4.0f, (float) y - 5.0f, 8.0f, (float) h + 10.0f, 4.0f);
    const float fill = juce::jmax (0.0f, (float) (y + h) - pos + 3.0f);
    g.setColour (accentOf (s).withAlpha (0.25f));
    g.fillRoundedRectangle (cx - 3.5f, pos, 7.0f, fill, 3.0f);
    g.setColour (accentOf (s));
    g.fillRoundedRectangle (cx - 1.5f, pos, 3.0f, fill, 1.5f);

    const juce::Rectangle<float> cap (cx - 16.0f, pos - 9.0f, 32.0f, 18.0f);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (cap.translated (0.0f, 3.0f), 3.0f);
    juce::ColourGradient metal (juce::Colour (0xffe9eeee), cx, cap.getY(), juce::Colour (0xff596062), cx, cap.getBottom(), false);
    metal.addColour (0.45, juce::Colour (0xffa9b1b2));
    metal.addColour (0.55, juce::Colour (0xffd4dada));
    g.setGradientFill (metal);
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (juce::Colour (0xff24292a));
    g.fillRect (cap.getX() + 3.0f, pos - 1.0f, cap.getWidth() - 6.0f, 2.0f);
}

void KapukaLnF::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto accent = accentOf (b);
    const auto full = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();

    if ((bool) b.getProperties().getWithDefault (powerId, false))
    {
        const auto c = full.getCentre();
        const float rad = juce::jmin (full.getWidth(), full.getHeight()) * 0.5f - 2.0f;
        if (on)
        {
            g.setColour (accent.withAlpha (0.25f));
            g.fillEllipse (c.x - rad - 2, c.y - rad - 2, rad * 2 + 4, rad * 2 + 4);
        }
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a4245), c.x, c.y - rad, juce::Colour (0xff171b1d), c.x, c.y + rad, false));
        g.fillEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2);
        g.setColour (on ? accent : juce::Colour (0xff0b0d0e));
        g.drawEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2, 1.2f);
        g.setColour (on ? accent : dim);
        juce::Path p;
        p.addCentredArc (c.x, c.y + 0.5f, rad * 0.48f, rad * 0.48f, 0.0f, 0.65f, 5.63f, true);
        p.startNewSubPath (c.x, c.y - rad * 0.68f);
        p.lineTo (c.x, c.y - rad * 0.08f);
        g.strokePath (p, juce::PathStrokeType (1.7f));
        return;
    }

    const auto r = full.reduced (2.0f);
    if (on)
        for (float k = 2.0f; k > 0.0f; k -= 1.0f)   // brilho
        {
            g.setColour (accent.withAlpha (0.16f));
            g.fillRoundedRectangle (r.expanded (k), 5.0f);
        }
    else
    {
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.5f), 4.0f);
    }

    const auto top = on ? accent.brighter (0.35f) : juce::Colour (over ? 0xff485154 : 0xff3c4447);
    const auto bot = on ? accent.darker (0.12f) : juce::Colour (0xff22282a);
    g.setGradientFill (juce::ColourGradient (down ? bot : top, 0, r.getY(), down ? top : bot, 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (juce::Colour (0xff0b0d0e));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

int KapukaLnF::getSliderThumbRadius (juce::Slider&) { return 9; }

void KapukaLnF::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    if ((bool) b.getProperties().getWithDefault (powerId, false))
        return;
    g.setColour (b.getToggleState() ? well : white.withAlpha (0.75f));
    g.setFont (font (11.5f, true));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (2), juce::Justification::centred, 1);
}

//==============================================================================
Control::Control (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& t,
                  const juce::String& sfx, juce::Colour accent, bool isVertical)
    : title (t), suffix (sfx), vertical (isVertical)
{
    slider.setSliderStyle (vertical ? juce::Slider::LinearVertical : juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    slider.getProperties().set (accentId, (juce::int64) accent.getARGB());
    slider.setVelocityModeParameters (0.6, 1, 0.05, true, juce::ModifierKeys::shiftModifier);
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, slider);
    if (auto* p = state.getParameter (id))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    slider.onValueChange = [this] { repaint(); };
}

void Control::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (30);
    slider.setBounds (r);
}

void Control::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().removeFromBottom (30);
    const double v = slider.getValue();
    const juce::String value = suffix == " dB" ? juce::String (v, 1) + suffix : juce::String (juce::roundToInt (v)) + suffix;
    g.setColour (white);
    g.setFont (font (12.0f, true));
    g.drawText (title, r.removeFromTop (15), juce::Justification::centred);
    g.setColour (dim);
    g.setFont (font (11.0f));
    g.drawText (value, r, juce::Justification::centred);
}

//==============================================================================
Toggle::Toggle (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& text, juce::Colour accent)
    : juce::TextButton (text)
{
    setClickingTogglesState (true);
    getProperties().set (accentId, (juce::int64) accent.getARGB());
    getProperties().set (powerId, text.isEmpty());
    setTitle (text.isEmpty() ? id : text);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, id, *this);
}

Segments::Segments (juce::AudioProcessorValueTreeState& state, const juce::String& id,
                    const juce::StringArray& labels, juce::Colour accent)
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = buttons.add (new juce::TextButton (labels[i]));
        b->getProperties().set (accentId, (juce::int64) accent.getARGB());
        b->onClick = [this, i] { attachment->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }
    attachment = std::make_unique<juce::ParameterAttachment> (*state.getParameter (id), [this] (float v)
    {
        for (int i = 0; i < buttons.size(); ++i)
            buttons[i]->setToggleState (i == juce::roundToInt (v), juce::dontSendNotification);
    });
    attachment->sendInitialUpdate();
}

void Segments::resized()
{
    auto r = getLocalBounds();
    const bool column = getHeight() > getWidth();
    for (int i = 0; i < buttons.size(); ++i)
    {
        const int left = buttons.size() - i;
        buttons[i]->setBounds (column ? r.removeFromTop (r.getHeight() / left) : r.removeFromLeft (r.getWidth() / left));
    }
}

//==============================================================================
KapukaEditor::KapukaEditor (KapukaAudioProcessor& p)
    : juce::AudioProcessorEditor (p), proc (p),
      inGain  (p.apvts, "inGain",  "INPUT",  " dB", green),
      outGain (p.apvts, "outGain", "OUTPUT", " dB", green),
      drive   (p.apvts, "drive",   "DRIVE", " %", green),
      harm    (p.apvts, "harm",    "HARMONICS", " %", green),
      comp    (p.apvts, "comp",    "COMP", " %", green),
      compMix (p.apvts, "compMix", "MIX", " %", green),
      lift    (p.apvts, "lift",    "LIFT", " %", green),
      eq40    (p.apvts, "eq40",    "40 Hz",  " dB", green),
      eq100   (p.apvts, "eq100",   "100 Hz", " dB", green),
      eq3k    (p.apvts, "eq3k",    "3 kHz",  " dB", green),
      eq10k   (p.apvts, "eq10k",   "10 kHz", " dB", green),
      eq20k   (p.apvts, "eq20k",   "20 kHz", " dB", green),
      sub     (p.apvts, "sub",     "SUB",  "", green, true),
      low     (p.apvts, "low",     "LOW",  "", green, true),
      loud    (p.apvts, "loud",    "LOUD", "", green, true),
      grit    (p.apvts, "grit",    "GRIT", "", green, true),
      drvOn  (p.apvts, "drvOn",  {}, green),
      hpf    (p.apvts, "hpf",    "HI-PASS 25", green),
      harmOn (p.apvts, "harmOn", {}, green),
      compOn (p.apvts, "compOn", {}, green),
      liftOn (p.apvts, "liftOn", {}, green),
      eqOn   (p.apvts, "eqOn",   {}, green),
      subOn  (p.apvts, "subOn",  {}, green),
      lowOn  (p.apvts, "lowOn",  {}, green),
      loudOn (p.apvts, "loudOn", {}, green),
      gritOn (p.apvts, "gritOn", {}, green),
      match  (p.apvts, "match",  "MATCH", green),
      bypass (p.apvts, "bypass", "BYPASS", amber),
      color    (p.apvts, "color",    { "A", "B", "C" }, green),
      harmFreq (p.apvts, "harmFreq", { "50 Hz", "80 Hz" }, green),
      compMode (p.apvts, "compMode", { "A  SC 100", "B  SC 40" }, green),
      parTap   (p.apvts, "parTap",   { "PRE EQ", "POST EQ" }, amber),
      os       (p.apvts, "os",       { "1x", "2x", "4x" }, green)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (canvas);

    backdrop.onPaint     = [this] (juce::Graphics& g) { paintBackdrop (g); };
    inMeterView.onPaint  = [this] (juce::Graphics& g) { drawMeter (g, inMeterR, meters.inPeak, meters.inRms); };
    outMeterView.onPaint = [this] (juce::Graphics& g) { drawMeter (g, outMeterR, meters.outPeak, meters.outRms); };
    grView.onPaint       = [this] (juce::Graphics& g) { drawGainReduction (g); };
    curveView.onPaint    = [this] (juce::Graphics& g) { drawEqCurve (g, curveR.toFloat()); };
    presetView.onPaint   = [this] (juce::Graphics& g) { drawPresetName (g); };
    backdrop.setBufferedToImage (true);   // parte fixa desenhada uma vez (PC leve)
    for (auto* layer : { &backdrop, &inMeterView, &outMeterView, &grView, &curveView, &presetView })
        canvas.addAndMakeVisible (layer);

    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &inGain, &outGain, &drive, &harm, &comp, &compMix, &lift, &eq40, &eq100, &eq3k, &eq10k, &eq20k,
             &sub, &low, &loud, &grit, &drvOn, &hpf, &harmOn, &compOn, &liftOn, &eqOn, &subOn, &lowOn, &loudOn,
             &gritOn, &match, &bypass, &color, &harmFreq, &compMode, &parTap, &os,
             &prevPreset, &nextPreset, &slotA, &slotB, &copyAB, &cal })
        canvas.addAndMakeVisible (c);

    for (auto* e : { &eq40, &eq100, &eq3k, &eq10k, &eq20k })
        e->slider.onValueChange = [this, e] { e->repaint(); curveView.repaint(); };

    const int n = (int) kapuka::getPresets().size();
    prevPreset.onClick = [this, n] { proc.applyPreset ((proc.getPresetIndex() + n - 1) % n); };
    nextPreset.onClick = [this, n] { proc.applyPreset ((proc.getPresetIndex() + 1) % n); };
    slotA.onClick = [this] { proc.switchSlot (0); };
    slotB.onClick = [this] { proc.switchSlot (1); };
    copyAB.onClick = [this] { proc.copyAtoB(); };
    cal.onClick = [this] { proc.resetRawPeak(); calTicks = 72; cal.setButtonText ("A OUVIR"); };
    cal.setTooltip ("Toca a bateria e clica: ajusta o Input para picos a -6 dBFS");

    setResizable (true, true);
    setResizeLimits (W * 3 / 4, H * 3 / 4, W * 2, H * 2);
    getConstrainer()->setFixedAspectRatio ((double) W / H);
    setSize (W, H);
    startTimerHz (24);
}

KapukaEditor::~KapukaEditor() { setLookAndFeel (nullptr); }

void KapukaEditor::paint (juce::Graphics& g) { g.fillAll (bg); }

void KapukaEditor::resized()
{
    canvas.setTransform (juce::AffineTransform());
    canvas.setBounds (0, 0, W, H);
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / W));
    layoutCanvas();
}

void KapukaEditor::layoutCanvas()
{
    backdrop.setBounds (0, 0, W, H);
    inMeterView.setBounds (inR.getX() + 4, 72, inR.getWidth() - 8, 270);
    outMeterView.setBounds (outR.getX() + 4, 72, outR.getWidth() - 8, 270);
    grView.setBounds (compR.getX() + 10, grR.getY() - 4, compR.getWidth() - 20, grR.getHeight() + 8);
    curveView.setBounds (curveR);
    presetView.setBounds (presetR);

    prevPreset.setBounds (323, 15, 28, 28);
    nextPreset.setBounds (535, 15, 28, 28);
    slotA.setBounds (582, 15, 30, 28);
    slotB.setBounds (612, 15, 30, 28);
    copyAB.setBounds (644, 15, 40, 28);
    os.setBounds (695, 15, 93, 28);
    match.setBounds (799, 15, 70, 28);
    bypass.setBounds (872, 15, 76, 28);

    inGain.setBounds (24, 354, 68, 96);
    cal.setBounds (30, 452, 56, 24);
    outGain.setBounds (871, 354, 68, 96);

    drvOn.setBounds (driveR.getRight() - 30, driveR.getY() + 6, 24, 24);
    color.setBounds (123, 105, 57, 120);
    drive.setBounds (202, 106, 112, 142);
    hpf.setBounds (123, 247, 94, 29);

    harmOn.setBounds (harmR.getRight() - 30, harmR.getY() + 6, 24, 24);
    harmFreq.setBounds (352, 106, 127, 28);
    harm.setBounds (359, 137, 112, 142);

    compOn.setBounds (compR.getRight() - 30, compR.getY() + 6, 24, 24);
    compMode.setBounds (512, 138, 212, 28);
    comp.setBounds (527, 175, 84, 111);
    compMix.setBounds (634, 175, 84, 111);

    liftOn.setBounds (liftR.getRight() - 30, liftR.getY() + 6, 24, 24);
    lift.setBounds (755, 126, 92, 126);

    eqOn.setBounds (eqR.getRight() - 30, eqR.getY() + 4, 24, 24);
    const int eqX[] = { 160, 244, 330, 415, 502 };
    int i = 0;
    for (auto* e : { &eq40, &eq100, &eq3k, &eq10k, &eq20k })
        e->setBounds (eqX[i++] - 36, 394, 72, 92);

    parTap.setBounds (parR.getRight() - 142, parR.getY() + 5, 134, 23);
    Control* faders[] = { &sub, &low, &loud, &grit };
    Toggle* powers[] = { &subOn, &lowOn, &loudOn, &gritOn };
    const int parX[] = { 607, 675, 743, 811 };
    for (int k = 0; k < 4; ++k)
    {
        powers[k]->setBounds (parX[k] - 12, 323, 24, 24);
        faders[k]->setBounds (parX[k] - 30, 350, 60, 124);
    }
}

void KapukaEditor::drawMeter (juce::Graphics& g, juce::Rectangle<int> r, float peak, float rms)
{
    // escala com marcas igualmente espacadas, como num medidor de consola
    static constexpr float marks[] = { 0.0f, -3.0f, -8.0f, -12.0f, -18.0f, -24.0f, -30.0f, -42.0f, -60.0f };
    const float top = (float) r.getY() + 8.0f, height = (float) r.getHeight() - 26.0f;
    const auto toY = [top, height] (float db)
    {
        if (db >= 0.0f) return top;
        for (int i = 1; i < 9; ++i)
            if (db >= marks[i])
                return top + height * ((float) (i - 1) + (marks[i - 1] - db) / (marks[i - 1] - marks[i])) / 8.0f;
        return top + height;
    };
    const float pDb = juce::Decibels::gainToDecibels (peak, -90.0f), rDb = juce::Decibels::gainToDecibels (rms, -90.0f);

    g.setColour (well);
    g.fillRoundedRectangle (r.toFloat(), 4.0f);
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (r.toFloat(), 4.0f, 1.2f);

    const float values[2] = { pDb, rDb };
    const float barX[2] = { (float) r.getX() + 4.0f, (float) r.getRight() - 16.0f };
    for (int k = 0; k < 2; ++k)
    {
        for (float y = top + height - 3.0f; y >= top; y -= 4.0f)   // segmentos LED
        {
            // dB no centro deste segmento
            float db = -60.0f;
            const float seg = juce::jlimit (0.0f, 7.999f, (y + 1.5f - top) / height * 8.0f);
            const int i = (int) seg;
            db = marks[i] + (marks[i + 1] - marks[i]) * (seg - (float) i);
            const auto col = db > -3.0f ? red : (db > -8.0f ? amber : green);
            g.setColour (db < values[k] ? col : col.withAlpha (0.10f));
            g.fillRect (barX[k], y, 12.0f, 3.0f);
        }
    }

    // sweet spot: zona alvo com linha no ponto exacto (pico -6, RMS -12); acende quando o nivel esta dentro
    const auto zone = [&] (int k, float lo, float point, float hi)
    {
        const bool inside = values[k] >= lo && values[k] <= hi;
        const juce::Rectangle<float> z (barX[k] - 2.0f, toY (hi), 16.0f, toY (lo) - toY (hi));
        g.setColour (green.withAlpha (inside ? 0.45f : 0.20f));
        g.fillRect (z);
        g.setColour (inside ? white : green);
        g.drawRect (z, inside ? 1.6f : 1.2f);
        g.setColour (white);
        g.fillRect (z.getX(), toY (point) - 1.0f, z.getWidth(), 2.0f);

        juce::Path mark;   // seta a apontar para o ponto alvo
        const float x = k == 0 ? z.getRight() : z.getX(), d = k == 0 ? 4.0f : -4.0f, y = toY (point);
        mark.addTriangle (x, y, x + d, y - 3.5f, x + d, y + 3.5f);
        g.fillPath (mark);
    };
    zone (0, -8.0f, -6.0f, -4.5f);
    zone (1, -14.0f, -12.0f, -10.0f);

    g.setColour (dim);
    g.setFont (font (9.5f));
    for (int i = 0; i < 8; ++i)
        g.drawText (juce::String ((int) marks[i]), r.getCentreX() - 11, juce::roundToInt (toY (marks[i])) - 5, 22, 10,
                    juce::Justification::centred);
    g.drawText ("dB", r.getCentreX() - 11, r.getBottom() - 15, 22, 11, juce::Justification::centred);

    const auto show = [] (float db) { return db < -80.0f ? juce::String ("-inf") : juce::String (db, 1); };
    const juce::Rectangle<int> txt (r.getX() - 10, r.getY() - 29, r.getWidth() + 20, 12);
    g.setFont (font (11.0f, true));
    g.setColour (pDb > -0.1f ? red : white);
    g.drawText ("PK " + show (pDb), txt, juce::Justification::centred);
    g.setColour (dim);
    g.drawText ("RMS " + show (rDb), txt.translated (0, 13), juce::Justification::centred);
}

void KapukaEditor::drawGainReduction (juce::Graphics& g)
{
    const auto bar = grR.toFloat();
    const auto grX = [&bar] (float db) { return bar.getX() + bar.getWidth() * juce::jlimit (0.0f, 1.0f, db / 6.0f); };
    g.setColour (well);
    g.fillRoundedRectangle (bar, 3.0f);
    g.setColour (green.withAlpha (0.20f));   // zona ideal 1..2 dB
    g.fillRect (grX (1.0f), bar.getY() + 1.0f, grX (2.0f) - grX (1.0f), bar.getHeight() - 2.0f);
    g.setColour (grShown > 3.0f ? amber : green);
    g.fillRect (bar.getX() + 2.0f, bar.getY() + 4.0f, juce::jmax (0.0f, grX (grShown) - bar.getX() - 2.0f), bar.getHeight() - 8.0f);
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (bar, 3.0f, 1.0f);
    g.setColour (white);
    g.setFont (font (12.0f, true));
    g.drawText ("GR", compR.getX() + 14, grR.getY(), 24, grR.getHeight(), juce::Justification::centredLeft);
    g.drawText ((grShown > 0.05f ? "-" : "") + juce::String (grShown, 1), compR.getX() + 40, grR.getY(), 44, grR.getHeight(),
                juce::Justification::centredLeft);
}

void KapukaEditor::drawEqCurve (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (well);
    g.fillRoundedRectangle (r, 4.0f);

    const float freqs[] = { 40.0f, 100.0f, 3000.0f, 10000.0f, 19000.0f };
    const float widths[] = { 0.7f, 0.75f, 0.7f, 1.0f, 0.5f };   // em oitavas
    const Control* c[] = { &eq40, &eq100, &eq3k, &eq10k, &eq20k };
    const auto xOf = [&r] (float f) { return r.getX() + r.getWidth() * std::log (f / 20.0f) / std::log (1000.0f); };

    g.setColour (juce::Colour (0xff1c2523));
    for (float f : freqs)
        g.drawVerticalLine (juce::roundToInt (xOf (f)), r.getY() + 3.0f, r.getBottom() - 3.0f);
    for (int k = 1; k < 4; ++k)
        g.drawHorizontalLine (juce::roundToInt (r.getY() + r.getHeight() * (float) k / 4.0f), r.getX() + 3.0f, r.getRight() - 3.0f);

    juce::Path path;
    const float base = r.getBottom() - 14.0f;
    for (int i = 0; i <= 200; ++i)
    {
        const float f = 20.0f * std::pow (1000.0f, (float) i / 200.0f);
        float db = 0.0f;
        for (int b = 0; b < 5; ++b)
        {
            const float oct = std::log2 (f / freqs[b]) / widths[b];
            db += (float) c[b]->slider.getValue() * std::exp (-oct * oct);
        }
        const float y = juce::jmax (r.getY() + 3.0f, base - db * (r.getHeight() - 20.0f) / 6.5f);
        if (i == 0) path.startNewSubPath (xOf (f), y);
        else        path.lineTo (xOf (f), y);
    }
    juce::Path area (path);
    area.lineTo (r.getRight(), r.getBottom() - 2.0f);
    area.lineTo (r.getX(), r.getBottom() - 2.0f);
    area.closeSubPath();
    g.setGradientFill (juce::ColourGradient (green.withAlpha (0.28f), 0, r.getY(), green.withAlpha (0.02f), 0, r.getBottom(), false));
    g.fillPath (area);
    g.setColour (green.withAlpha (0.25f));
    g.strokePath (path, juce::PathStrokeType (5.0f));
    g.setColour (green);
    g.strokePath (path, juce::PathStrokeType (1.6f));
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
}

void KapukaEditor::drawPresetName (juce::Graphics& g)
{
    g.setColour (well);
    g.fillRoundedRectangle (presetR.toFloat(), 4.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (presetR.toFloat().reduced (0.5f), 4.0f, 1.0f);
    g.setColour (white);
    g.setFont (font (13.0f, true));
    g.drawText (kapuka::getPresets()[(size_t) proc.getPresetIndex()].name, presetR, juce::Justification::centred);
}

void KapukaEditor::paintBackdrop (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b3134), 0, 0, juce::Colour (0xff181d1f), 0, (float) headerR.getHeight(), false));
    g.fillRect (headerR);
    g.setColour (juce::Colours::black);
    g.fillRect (0, headerR.getBottom(), W, 2);

    g.setColour (green.withAlpha (0.18f));
    g.setFont (font (32.0f, true));
    for (int d : { -1, 1 })
        g.drawText ("KAPUKA", 22 + d, 6, 200, 32, juce::Justification::centredLeft);
    g.setColour (green);
    g.drawText ("KAPUKA", 22, 6, 200, 32, juce::Justification::centredLeft);
    g.setColour (dim);
    g.setFont (font (10.0f, true));
    g.drawText ("DRUM BUS  |  X-SKWAD MUZIK", 23, 40, 200, 12, juce::Justification::centredLeft);

    const auto box = [&g] (juce::Rectangle<int> r, const juce::String& title, juce::Colour accent)
    {
        const auto f = r.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (f.translated (0.0f, 2.0f).expanded (1.0f), 8.0f);
        g.setGradientFill (juce::ColourGradient (panelTop, 0, f.getY(), panelBot, 0, f.getBottom(), false));
        g.fillRoundedRectangle (f, 7.0f);
        g.setColour (edge);
        g.drawRoundedRectangle (f.reduced (0.5f), 7.0f, 1.0f);
        g.setColour (accent);
        g.setFont (font (13.0f, true));
        g.drawText (title, r.getX() + 12, r.getY() + 7, r.getWidth() - 20, 18, juce::Justification::centredLeft);
    };
    box (inR, {}, green);
    box (outR, {}, green);
    box (driveR, "1  DRIVE", green);
    box (harmR,  "2  PESO", green);
    box (compR,  "3  COLA", green);
    box (liftR,  "4  BRILHO", green);
    box (eqR,    "5  HARMONIC EQ", green);
    box (parR,   "PARALELOS", amber);

    for (auto r : { inR, outR })
        for (auto p : { r.getTopLeft().translated (8, 8), r.getTopRight().translated (-8, 8),
                        r.getBottomLeft().translated (8, -8), r.getBottomRight().translated (-8, -8) })
            drawScrew (g, (float) p.x, (float) p.y);
}

void KapukaEditor::timerCallback()
{
    meters = proc.getMeters();

    // segura o pico 1,5 s, para se conseguir acertar no alvo
    const auto hold = [] (float value, float& held, int& ticks)
    {
        if (value >= held)  { held = value; ticks = 36; }
        else if (ticks > 0) --ticks;
        else                held = juce::jmax (value, held * 0.92f);
        return held;
    };
    meters.inPeak  = hold (meters.inPeak,  holdIn,  holdInTicks);
    meters.outPeak = hold (meters.outPeak, holdOut, holdOutTicks);
    grShown = juce::jmax (meters.gr, grShown * 0.85f);

    slotA.setToggleState (proc.getSlot() == 0, juce::dontSendNotification);
    slotB.setToggleState (proc.getSlot() == 1, juce::dontSendNotification);

    if (calTicks > 0 && --calTicks == 0)
    {
        cal.setButtonText ("CAL");
        const float peak = proc.getRawPeak();
        if (peak > 0.003f)   // ignora silencio
            if (auto* p = proc.apvts.getParameter ("inGain"))
            {
                const float db = juce::jlimit (-18.0f, 18.0f, -6.0f - juce::Decibels::gainToDecibels (peak));
                p->beginChangeGesture();
                p->setValueNotifyingHost (p->convertTo0to1 (db));
                p->endChangeGesture();
            }
    }

    inMeterView.repaint();
    outMeterView.repaint();
    grView.repaint();
    if (shownPreset != proc.getPresetIndex())
    {
        shownPreset = proc.getPresetIndex();
        presetView.repaint();
    }
}
