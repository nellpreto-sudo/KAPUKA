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

// posicoes fixas no canvas 960x560
const juce::Rectangle<int> headerR (0, 0, W, 54);
const juce::Rectangle<int> inR (10, 62, 92, 488), outR (858, 62, 92, 488);
const juce::Rectangle<int> driveR (110, 62, 220, 236), harmR (336, 62, 152, 236), compR (494, 62, 238, 236), liftR (738, 62, 112, 236);
const juce::Rectangle<int> eqR (110, 306, 440, 244), parR (556, 306, 294, 244);
const juce::Rectangle<int> curveR (124, 338, 412, 92), grR (582, 108, 138, 20);
const juce::Rectangle<int> inMeterR (26, 92, 48, 280), outMeterR (874, 92, 48, 280);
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
    const auto area = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 3.0f;
    const auto c = area.getCentre();
    const float a = a0 + pos * (a1 - a0);

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r, r, 0.0f, a0, a1, true);
    value.addCentredArc (c.x, c.y, r, r, 0.0f, a0, a, true);
    g.setColour (well);
    g.strokePath (track, juce::PathStrokeType (4.0f));
    g.setColour (accent);
    g.strokePath (value, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float body = r - 6.0f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a514d), c.x - body, c.y - body,
                                             juce::Colour (0xff1b1f1d), c.x + body, c.y + body, false));
    g.fillEllipse (c.x - body, c.y - body, body * 2.0f, body * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - body, c.y - body, body * 2.0f, body * 2.0f, 1.5f);

    g.setColour (white);
    g.drawLine (c.x + std::sin (a) * body * 0.45f, c.y - std::cos (a) * body * 0.45f,
                c.x + std::sin (a) * body * 0.92f, c.y - std::cos (a) * body * 0.92f, 2.4f);
}

void KapukaLnF::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                  juce::Slider::SliderStyle, juce::Slider& s)
{
    const float cx = (float) x + (float) w * 0.5f;
    g.setColour (well);
    g.fillRoundedRectangle (cx - 3.0f, (float) y - 4.0f, 6.0f, (float) h + 8.0f, 3.0f);
    g.setColour (accentOf (s));
    g.fillRoundedRectangle (cx - 2.0f, pos, 4.0f, juce::jmax (0.0f, (float) (y + h) - pos + 4.0f), 2.0f);

    const juce::Rectangle<float> cap (cx - 17.0f, pos - 8.0f, 34.0f, 16.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb9c2bd), cx, cap.getY(),
                                             juce::Colour (0xff4c5450), cx, cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (well);
    g.fillRect (cap.getX() + 4.0f, pos - 1.0f, cap.getWidth() - 8.0f, 2.0f);
}

void KapukaLnF::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool)
{
    const auto accent = accentOf (b);
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();

    if ((bool) b.getProperties().getWithDefault (powerId, false))
    {
        const auto c = r.getCentre();
        const float rad = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f - 1.0f;
        if (on)
        {
            g.setColour (accent.withAlpha (0.22f));
            g.fillEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2);
        }
        g.setColour (on ? accent : dim);
        juce::Path p;
        p.addCentredArc (c.x, c.y, rad * 0.55f, rad * 0.55f, 0.0f, 0.65f, 5.63f, true);
        p.startNewSubPath (c.x, c.y - rad * 0.8f);
        p.lineTo (c.x, c.y - rad * 0.15f);
        g.strokePath (p, juce::PathStrokeType (1.8f));
        return;
    }

    g.setColour (on ? accent : well);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? accent : (over ? dim : edge));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void KapukaLnF::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    if ((bool) b.getProperties().getWithDefault (powerId, false))
        return;
    g.setColour (b.getToggleState() ? well : white.withAlpha (0.75f));
    g.setFont (font (12.0f, true));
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
    slider.setBounds (vertical ? r.reduced (0, 10) : r);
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
      eq1k    (p.apvts, "eq1k",    "1 kHz",  " dB", green),
      eq3k    (p.apvts, "eq3k",    "3 kHz",  " dB", green),
      eq10k   (p.apvts, "eq10k",   "10 kHz", " dB", green),
      sub     (p.apvts, "sub",     "SUB",  "", amber, true),
      low     (p.apvts, "low",     "LOW",  "", amber, true),
      loud    (p.apvts, "loud",    "LOUD", "", amber, true),
      grit    (p.apvts, "grit",    "GRIT", "", amber, true),
      drvOn  (p.apvts, "drvOn",  {}, green),
      hpf    (p.apvts, "hpf",    "HI-PASS 30", green),
      harmOn (p.apvts, "harmOn", {}, green),
      compOn (p.apvts, "compOn", {}, green),
      liftOn (p.apvts, "liftOn", {}, green),
      eqOn   (p.apvts, "eqOn",   {}, green),
      subOn  (p.apvts, "subOn",  {}, amber),
      lowOn  (p.apvts, "lowOn",  {}, amber),
      loudOn (p.apvts, "loudOn", {}, amber),
      gritOn (p.apvts, "gritOn", {}, amber),
      match  (p.apvts, "match",  "MATCH", green),
      bypass (p.apvts, "bypass", "BYPASS", amber),
      color    (p.apvts, "color",    { "A", "B", "C" }, green),
      harmFreq (p.apvts, "harmFreq", { "50 Hz", "80 Hz" }, green),
      compMode (p.apvts, "compMode", { "A  SC 100", "B  SC 40" }, green),
      parTap   (p.apvts, "parTap",   { "PRE EQ", "POST EQ" }, amber),
      os       (p.apvts, "os",       { "1x", "2x", "4x" }, green)
{
    setLookAndFeel (&lnf);
    canvas.onPaint = [this] (juce::Graphics& g) { paintCanvas (g); };
    addAndMakeVisible (canvas);

    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &inGain, &outGain, &drive, &harm, &comp, &compMix, &lift, &eq40, &eq100, &eq1k, &eq3k, &eq10k,
             &sub, &low, &loud, &grit, &drvOn, &hpf, &harmOn, &compOn, &liftOn, &eqOn, &subOn, &lowOn, &loudOn,
             &gritOn, &match, &bypass, &color, &harmFreq, &compMode, &parTap, &os,
             &prevPreset, &nextPreset, &slotA, &slotB, &copyAB, &cal })
        canvas.addAndMakeVisible (c);

    for (auto* e : { &eq40, &eq100, &eq1k, &eq3k, &eq10k })
        e->slider.onValueChange = [this, e] { e->repaint(); canvas.repaint (curveR); };

    const int n = (int) kapuka::getPresets().size();
    prevPreset.onClick = [this, n] { proc.applyPreset ((proc.getPresetIndex() + n - 1) % n); canvas.repaint(); };
    nextPreset.onClick = [this, n] { proc.applyPreset ((proc.getPresetIndex() + 1) % n); canvas.repaint(); };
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
    prevPreset.setBounds (318, 14, 26, 26);
    nextPreset.setBounds (530, 14, 26, 26);
    slotA.setBounds (578, 14, 28, 26);
    slotB.setBounds (608, 14, 28, 26);
    copyAB.setBounds (638, 14, 40, 26);
    os.setBounds (692, 14, 90, 26);
    match.setBounds (794, 14, 72, 26);
    bypass.setBounds (874, 14, 74, 26);

    inGain.setBounds (16, 390, 80, 110);
    cal.setBounds (22, 512, 68, 26);
    outGain.setBounds (864, 390, 80, 110);

    drvOn.setBounds (driveR.getRight() - 30, driveR.getY() + 6, 24, 24);
    color.setBounds (driveR.getX() + 14, 104, 56, 120);
    drive.setBounds (driveR.getX() + 84, 108, 122, 140);
    hpf.setBounds (driveR.getX() + 14, 256, 92, 28);

    harmOn.setBounds (harmR.getRight() - 30, harmR.getY() + 6, 24, 24);
    harmFreq.setBounds (harmR.getX() + 14, 104, harmR.getWidth() - 28, 28);
    harm.setBounds (harmR.getX() + 14, 148, harmR.getWidth() - 28, 138);

    compOn.setBounds (compR.getRight() - 30, compR.getY() + 6, 24, 24);
    compMode.setBounds (compR.getX() + 14, 140, compR.getWidth() - 28, 26);
    comp.setBounds (compR.getX() + 8, 176, 122, 116);
    compMix.setBounds (compR.getX() + 130, 188, 98, 104);

    liftOn.setBounds (liftR.getRight() - 30, liftR.getY() + 6, 24, 24);
    lift.setBounds (liftR.getX() + 6, 126, liftR.getWidth() - 12, 134);

    eqOn.setBounds (eqR.getRight() - 30, eqR.getY() + 5, 24, 24);
    int x = eqR.getX() + 10;
    for (auto* e : { &eq40, &eq100, &eq1k, &eq3k, &eq10k })
    {
        e->setBounds (x, 440, 84, 104);
        x += 84;
    }

    parTap.setBounds (parR.getRight() - 140, parR.getY() + 7, 132, 20);
    Control* faders[] = { &sub, &low, &loud, &grit };
    Toggle* powers[] = { &subOn, &lowOn, &loudOn, &gritOn };
    for (int i = 0; i < 4; ++i)
    {
        const int fx = parR.getX() + 10 + i * 69;
        powers[i]->setBounds (fx + 22, 338, 24, 24);
        faders[i]->setBounds (fx, 362, 68, 184);
    }
}

void KapukaEditor::drawMeter (juce::Graphics& g, juce::Rectangle<int> r, float peak, float rms, bool target)
{
    const auto toY = [&r] (float db)
    {
        return (float) r.getBottom() - (float) r.getHeight() * juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    };
    const float pDb = juce::Decibels::gainToDecibels (peak, -90.0f), rDb = juce::Decibels::gainToDecibels (rms, -90.0f);

    g.setColour (well);
    g.fillRect (r);

    const int w = (r.getWidth() - 6) / 2;
    const float values[2] = { pDb, rDb };
    for (int k = 0; k < 2; ++k)
    {
        const int x = r.getX() + 2 + k * (w + 2);
        for (float db = -48.0f; db < 0.0f; db += 1.5f)   // segmentos LED
        {
            if (db >= values[k]) break;
            g.setColour (db > -3.0f ? red : (db > -9.0f ? amber : green));
            g.fillRect ((float) x, toY (db + 1.5f) + 1.0f, (float) w, toY (db) - toY (db + 1.5f) - 1.0f);
        }
    }

    if (target)   // zona alvo: pico -8..-4.5, RMS -14..-10
    {
        const auto zone = [&] (int k, float lo, float hi)
        {
            const juce::Rectangle<float> z ((float) (r.getX() + 1 + k * (w + 2)), toY (hi),
                                            (float) w + 2.0f, toY (lo) - toY (hi));
            g.setColour (green.withAlpha (0.20f));
            g.fillRect (z);
            g.setColour (green);
            g.drawRect (z, 1.2f);
        };
        zone (0, -8.0f, -4.5f);
        zone (1, -14.0f, -10.0f);
    }

    g.setFont (font (9.0f));
    for (int db : { 0, -6, -12, -24, -36 })
    {
        const int y = juce::roundToInt (toY ((float) db));
        g.setColour (edge);
        g.fillRect (r.getRight() + 1, y, 3, 1);
        g.setColour (dim);
        g.drawText (juce::String (db), r.getRight() + 4, y - 5, 20, 10, juce::Justification::centredLeft);
    }
    g.drawText ("PK", r.getX(), r.getBottom() + 2, r.getWidth() / 2, 10, juce::Justification::centred);
    g.drawText ("RMS", r.getCentreX(), r.getBottom() + 2, r.getWidth() / 2, 10, juce::Justification::centred);

    auto txt = juce::Rectangle<int> (r.getX() - 14, r.getY() - 24, r.getWidth() + 28, 11);
    const auto show = [] (float db) { return db < -80.0f ? juce::String ("-inf") : juce::String (db, 1); };
    g.setFont (font (10.5f, true));
    g.setColour (pDb > -0.1f ? red : white);
    g.drawText ("PK " + show (pDb), txt, juce::Justification::centred);
    g.setColour (dim);
    g.drawText ("RMS " + show (rDb), txt.translated (0, 11), juce::Justification::centred);
}

void KapukaEditor::drawEqCurve (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (well);
    g.fillRoundedRectangle (r, 5.0f);

    const float freqs[] = { 40.0f, 100.0f, 1000.0f, 3000.0f, 10000.0f };
    const float widths[] = { 0.7f, 0.75f, 0.8f, 0.7f, 1.0f };   // em oitavas
    const Control* c[] = { &eq40, &eq100, &eq1k, &eq3k, &eq10k };
    const auto xOf = [&r] (float f) { return r.getX() + r.getWidth() * std::log (f / 20.0f) / std::log (1000.0f); };

    g.setColour (edge);
    for (float f : freqs)
        g.drawVerticalLine (juce::roundToInt (xOf (f)), r.getY() + 4.0f, r.getBottom() - 4.0f);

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
        const float y = juce::jmax (r.getY() + 3.0f, base - db * (r.getHeight() - 22.0f) / 6.5f);
        if (i == 0) path.startNewSubPath (xOf (f), y);
        else        path.lineTo (xOf (f), y);
    }
    g.setColour (green);
    g.strokePath (path, juce::PathStrokeType (2.0f));
}

void KapukaEditor::paintCanvas (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (panel);
    g.fillRect (headerR);

    g.setColour (green);
    g.setFont (font (28.0f, true));
    g.drawText ("KAPUKA", 16, 8, 160, 30, juce::Justification::centredLeft);
    g.setColour (dim);
    g.setFont (font (10.0f, true));
    g.drawText ("DRUM BUS  |  X-SKWAD MUZIK", 17, 36, 200, 12, juce::Justification::centredLeft);

    g.setColour (well);
    g.fillRoundedRectangle (348.0f, 14.0f, 178.0f, 26.0f, 4.0f);
    g.setColour (white);
    g.setFont (font (13.0f, true));
    g.drawText (kapuka::getPresets()[(size_t) proc.getPresetIndex()].name, 348, 14, 178, 26, juce::Justification::centred);

    const auto box = [&g] (juce::Rectangle<int> r, const juce::String& title, juce::Colour accent)
    {
        g.setColour (panel);
        g.fillRoundedRectangle (r.toFloat(), 8.0f);
        g.setColour (edge);
        g.drawRoundedRectangle (r.toFloat(), 8.0f, 1.0f);
        g.setColour (accent);
        g.setFont (font (13.0f, true));
        g.drawText (title, r.getX() + 12, r.getY() + 8, r.getWidth() - 20, 18, juce::Justification::centredLeft);
    };
    box (inR, {}, green);
    box (outR, {}, green);
    box (driveR, "1  DRIVE", green);
    box (harmR,  "2  PESO", green);
    box (compR,  "3  COLA", green);
    box (liftR,  "4  BRILHO", green);
    box (eqR,    "5  HARMONIC EQ", green);
    box (parR,   "PARALELOS", amber);

    // setas do fluxo de sinal
    g.setColour (green);
    for (int x : { driveR.getRight(), harmR.getRight(), compR.getRight() })
    {
        juce::Path arrow;
        arrow.addTriangle ((float) x, 174.0f, (float) x, 186.0f, (float) x + 6.0f, 180.0f);
        g.fillPath (arrow);
    }

    // reducao de ganho (0..6 dB), zona ideal 1..2 dB
    g.setColour (well);
    g.fillRect (grR);
    const auto grX = [] (float db) { return (float) grR.getX() + (float) grR.getWidth() * juce::jlimit (0.0f, 1.0f, db / 6.0f); };
    g.setColour (green.withAlpha (0.22f));
    g.fillRect (grX (1.0f), (float) grR.getY(), grX (2.0f) - grX (1.0f), (float) grR.getHeight());
    g.setColour (grShown > 3.0f ? amber : green);
    g.fillRect ((float) grR.getX(), (float) grR.getY() + 6.0f, grX (grShown) - (float) grR.getX(), (float) grR.getHeight() - 12.0f);
    g.setColour (white);
    g.setFont (font (12.0f, true));
    g.drawText ("GR", compR.getX() + 14, grR.getY(), 60, grR.getHeight(), juce::Justification::centredLeft);
    g.drawText ((grShown > 0.05f ? "-" : "") + juce::String (grShown, 1), compR.getX() + 40, grR.getY(), 44, grR.getHeight(),
                juce::Justification::centredLeft);

    drawEqCurve (g, curveR.toFloat());
    drawMeter (g, inMeterR, meters.inPeak, meters.inRms, true);
    drawMeter (g, outMeterR, meters.outPeak, meters.outRms, false);
}

void KapukaEditor::timerCallback()
{
    meters = proc.getMeters();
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

    canvas.repaint (inR.withHeight (326));
    canvas.repaint (outR.withHeight (326));
    canvas.repaint (compR.getX(), grR.getY(), compR.getWidth(), grR.getHeight());
}
