#include "PluginEditor.h"

using namespace juce;

VocalSpaceEditor::VocalSpaceEditor (VocalSpaceProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    namespace ids = cray::ids;

    content.setLookAndFeel (&lnf);
    presetSelector.setLookAndFeel (&lnf);
    addAndMakeVisible (content);
    content.setBounds (0, 0, ui::kW, ui::kH);
    content.addAndMakeVisible (chassis);
    chassis.setBounds (0, 0, ui::kW, ui::kH);

    // formatos de lectura numerica
    auto dB   = [] (float v) { return String (v, 1) + " dB"; };
    auto pct  = [] (float v) { return String (juce::roundToInt (v * 100.0f)) + " %"; };
    auto sec  = [] (float v) { return String (v, v < 10.0f ? 2 : 1) + " s"; };
    auto ms   = [] (float v) { return String (v, 1) + " ms"; };
    auto hz   = [] (float v) { return v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String (juce::roundToInt (v)) + " Hz"; };
    auto rate = [] (float v) { return String (v, 2) + " Hz"; };

    auto addKnob = [this] (const char* id, const char* name, hw::KnobCell::Fmt fmt, int x, int y, bool big)
    {
        auto k = std::make_unique<hw::KnobCell> (proc.apvts, id, name, std::move (fmt));
        k->setBounds (x, y, big ? 130 : 86, big ? 190 : 130);
        k->onTouch = [this] (const String& n, const String& v) { lcd.setLine2 (n + "  " + v); };
        content.addAndMakeVisible (*k);
        knobs.push_back (std::move (k));
    };

    const int* X = ui::kSecX;

    // 01 INPUT
    vuIn.setBounds (X[0] + 20, 68, 196, 100);
    content.addAndMakeVisible (vuIn);
    addKnob (ids::inGain, "IN GAIN", dB, X[0] + 20, 198, false);
    sigLed.setBounds (X[0] + 140, 236, 56, 36);
    content.addAndMakeVisible (sigLed);

    // Presets vocales: escriben en parametros reales del DSP.
    presetSelector.addItem ("LOAD VOCAL PRESET...", 1);
    presetSelector.addItem ("LEAD - MODERN PLATE", 2);
    presetSelector.addItem ("LEAD - DARK PLATE", 3);
    presetSelector.addItem ("LEAD - TIGHT ROOM", 4);
    presetSelector.addItem ("LEAD - WIDE HALL", 5);
    presetSelector.addItem ("DOUBLES - WIDE CHAMBER", 6);
    presetSelector.addItem ("ADLIBS - LONG HALL", 7);
    presetSelector.setSelectedId (1, dontSendNotification);
    presetSelector.setBounds (X[1] + 10, 126, 176, 22);
    presetSelector.onChange = [this] { applyVocalPreset (presetSelector.getSelectedId()); };
    content.addAndMakeVisible (presetSelector);

    // 02 REVERB ENGINE
    lcd.setBounds (X[1] + 10, 68, 128, 54);
    content.addAndMakeVisible (lcd);
    tailLed.setBounds (X[1] + 146, 72, 40, 40);
    content.addAndMakeVisible (tailLed);
    engineSelector = std::make_unique<hw::EngineSelector> (proc.apvts, ids::engine,
                                                           StringArray { "HALL", "ROOM", "PLATE", "CHAMBER" });
    engineSelector->setBounds (X[1] + 8, 151, 180, 175);
    content.addAndMakeVisible (*engineSelector);

    // 03 SPACE
    addKnob (ids::decay,    "DECAY",     sec, X[2] + 12,  100, true);
    addKnob (ids::size,     "SIZE",      pct, X[2] + 158, 66,  false);
    addKnob (ids::preDelay, "PRE-DELAY", ms,  X[2] + 158, 198, false);

    // 04 REFLECTIONS
    addKnob (ids::erLevel,  "LEVEL",  pct, X[3] + 45, 66,  false);
    addKnob (ids::erSpread, "SPREAD", pct, X[3] + 45, 198, false);

    // 05 MODULATION
    addKnob (ids::modRate,  "RATE",  rate, X[4] + 45, 66,  false);
    addKnob (ids::modDepth, "DEPTH", pct,  X[4] + 45, 198, false);

    // 06 TONE
    addKnob (ids::damping,  "HF DAMP",  pct, X[5] + 12,  100, true);
    addKnob (ids::lowCut,   "LOW CUT",  hz,  X[5] + 158, 66,  false);
    addKnob (ids::highCut,  "HIGH CUT", hz,  X[5] + 158, 198, false);

    // 07 VOCAL CONTROL
    deEssExpandButton.setBounds (X[6] + 78, 66, 204, 28);
    deEssExpandButton.setClickingTogglesState (true);
    deEssExpandButton.onClick = [this] { setDeEssExpanded (deEssExpandButton.getToggleState()); };
    content.addAndMakeVisible (deEssExpandButton);
    grMeter.setBounds (X[6] + 10, 102, 58, 220);
    content.addAndMakeVisible (grMeter);
    addKnob (ids::deEss, "DE-ESS AMOUNT", pct, X[6] + 76, 100, false);
    deEssAmountControl = knobs.back().get();
    addKnob (ids::deEssFreq, "DETECTION", hz, X[6] + 76, 218, false);
    deEssFreqControl = knobs.back().get();
    addKnob (ids::duck, "DUCK", pct, X[6] + 160, 100, true);
    duckControl = knobs.back().get();

    // Controles avanzados reales del de-esser (segunda vista desplegable).
    addKnob (ids::deEssThreshold, "THRESHOLD", dB, X[6] + 70, 100, false);
    deEssAdvancedKnobs.push_back (knobs.back().get());
    addKnob (ids::deEssRange, "RANGE", dB, X[6] + 165, 100, false);
    deEssAdvancedKnobs.push_back (knobs.back().get());
    addKnob (ids::deEssAttack, "ATTACK", ms, X[6] + 70, 218, false);
    deEssAdvancedKnobs.push_back (knobs.back().get());
    addKnob (ids::deEssRelease, "RELEASE", ms, X[6] + 165, 218, false);
    deEssAdvancedKnobs.push_back (knobs.back().get());

    deEssModeSelector.setLookAndFeel (&lnf);
    deEssTypeSelector.setLookAndFeel (&lnf);
    deEssModeSelector.addItem ("PRE", 1);
    deEssModeSelector.addItem ("POST", 2);
    deEssModeSelector.addItem ("DUAL", 3);
    deEssModeSelector.setBounds (X[6] + 5, 102, 60, 24);
    content.addAndMakeVisible (deEssModeSelector);
    deEssModeAttach = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, ids::deEssMode, deEssModeSelector);

    deEssTypeSelector.addItem ("WIDE", 1);
    deEssTypeSelector.addItem ("SPLIT", 2);
    deEssTypeSelector.setBounds (X[6] + 5, 132, 60, 24);
    content.addAndMakeVisible (deEssTypeSelector);
    deEssTypeAttach = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, ids::deEssType, deEssTypeSelector);

    deEssAuditionButton.setBounds (X[6] + 5, 172, 62, 22);
    content.addAndMakeVisible (deEssAuditionButton);
    deEssAuditionAttach = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ids::deEssAudition, deEssAuditionButton);

    deEssStereoLinkButton.setBounds (X[6] + 5, 200, 62, 22);
    content.addAndMakeVisible (deEssStereoLinkButton);
    deEssStereoLinkAttach = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ids::deEssStereoLink, deEssStereoLinkButton);

    setDeEssExpanded (false);

    // 08 OUTPUT
    vuOut.setBounds (X[7] + 10, 68, 196, 100);
    content.addAndMakeVisible (vuOut);
    addKnob (ids::outGain, "OUT GAIN", dB, X[7] + 8, 198, false);
    mixFader = std::make_unique<hw::KnobCell> (proc.apvts, ids::mix, "MIX", pct, Slider::LinearVertical);
    mixFader->setBounds (X[7] + 100, 176, 52, 154);
    mixFader->onTouch = [this] (const String& n, const String& v) { lcd.setLine2 (n + "  " + v); };
    content.addAndMakeVisible (*mixFader);
    bypassSwitch.setBounds (X[7] + 160, 190, 48, 100);
    content.addAndMakeVisible (bypassSwitch);
    bypassAttach = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ids::bypass, bypassSwitch);
    bypassLed.setBounds (X[7] + 172, 298, 24, 24);
    content.addAndMakeVisible (bypassLed);

    setResizable (true, true);
    setResizeLimits (960, (int) (960.0 * ui::kH / ui::kW), 2880, (int) (2880.0 * ui::kH / ui::kW));
    getConstrainer()->setFixedAspectRatio ((double) ui::kW / (double) ui::kH);
    setSize (1440, (int) (1440.0 * ui::kH / ui::kW));

    startTimerHz (30);
}

VocalSpaceEditor::~VocalSpaceEditor()
{
    stopTimer();
    content.setLookAndFeel (nullptr);
    presetSelector.setLookAndFeel (nullptr);
    deEssModeSelector.setLookAndFeel (nullptr);
    deEssTypeSelector.setLookAndFeel (nullptr);
}


void VocalSpaceEditor::setDeEssExpanded (bool expanded)
{
    deEssExpanded = expanded;
    // La vista principal conserva Amount/Frequency/Duck; la avanzada los sustituye.
    if (deEssAmountControl != nullptr) deEssAmountControl->setVisible (! expanded);
    if (deEssFreqControl != nullptr) deEssFreqControl->setVisible (! expanded);
    if (duckControl != nullptr) duckControl->setVisible (! expanded);
    grMeter.setVisible (! expanded);
    for (auto* control : deEssAdvancedKnobs) if (control != nullptr) control->setVisible (expanded);
    deEssModeSelector.setVisible (expanded);
    deEssTypeSelector.setVisible (expanded);
    deEssAuditionButton.setVisible (expanded);
    deEssStereoLinkButton.setVisible (expanded);
    deEssExpandButton.setToggleState (expanded, dontSendNotification);
    deEssExpandButton.repaint();
}

void VocalSpaceEditor::applyVocalPreset (int presetId)
{
    struct Preset
    {
        float engine, size, decay, predelay, erLevel, erSpread, modRate, modDepth;
        float lowCut, highCut, damping, deEss, deEssFreq, duck, mix, inGain, outGain;
    };

    static const Preset presets[] = {
        { 2, 0.42f, 1.65f, 58.0f, 0.16f, 0.42f, 0.32f, 0.10f, 180.0f, 10500.0f, 0.36f, 0.34f, 7200.0f, 0.30f, 1.0f, 0.0f, 0.0f },
        { 2, 0.38f, 1.35f, 48.0f, 0.12f, 0.35f, 0.22f, 0.08f, 210.0f, 7800.0f, 0.62f, 0.48f, 6500.0f, 0.34f, 1.0f, 0.0f, 0.0f },
        { 1, 0.28f, 0.72f, 22.0f, 0.52f, 0.24f, 0.18f, 0.04f, 160.0f, 9800.0f, 0.42f, 0.28f, 7000.0f, 0.20f, 1.0f, 0.0f, 0.0f },
        { 0, 0.72f, 2.65f, 72.0f, 0.30f, 0.68f, 0.42f, 0.16f, 190.0f, 11500.0f, 0.32f, 0.32f, 7400.0f, 0.42f, 1.0f, 0.0f, 0.0f },
        { 3, 0.58f, 1.10f, 34.0f, 0.40f, 0.82f, 0.55f, 0.22f, 220.0f, 12500.0f, 0.28f, 0.30f, 7600.0f, 0.18f, 1.0f, 0.0f, 0.0f },
        { 0, 0.78f, 3.80f, 96.0f, 0.24f, 0.76f, 0.36f, 0.18f, 200.0f, 12000.0f, 0.34f, 0.38f, 7000.0f, 0.48f, 1.0f, 0.0f, 0.0f }
    };

    if (presetId < 2 || presetId > (int) (sizeof (presets) / sizeof (presets[0])) + 1)
        return;

    const auto& v = presets[presetId - 2];
    auto set = [this] (const char* id, float value)
    {
        if (auto* param = proc.apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    };

    set (cray::ids::engine, v.engine); set (cray::ids::size, v.size);
    set (cray::ids::decay, v.decay); set (cray::ids::preDelay, v.predelay);
    set (cray::ids::erLevel, v.erLevel); set (cray::ids::erSpread, v.erSpread);
    set (cray::ids::modRate, v.modRate); set (cray::ids::modDepth, v.modDepth);
    set (cray::ids::lowCut, v.lowCut); set (cray::ids::highCut, v.highCut);
    set (cray::ids::damping, v.damping); set (cray::ids::deEss, v.deEss);
    set (cray::ids::deEssFreq, v.deEssFreq); set (cray::ids::duck, v.duck);
    set (cray::ids::mix, v.mix); set (cray::ids::inGain, v.inGain);
    set (cray::ids::outGain, v.outGain);
}

void VocalSpaceEditor::resized()
{
    const float s = (float) getWidth() / (float) ui::kW;
    content.setTransform (AffineTransform::scale (s));
}

void VocalSpaceEditor::timerCallback()
{
    auto& m = proc.meters;
    vuIn.setLevels (m.inRms.load(), m.inPeak.load());
    vuOut.setLevels (m.outRms.load(), m.outPeak.load());
    grMeter.setGr (m.grDb.load());
    sigLed.setOn (m.inPeak.load() > 0.001f);          // senal presente (> -60 dBFS)
    tailLed.setOn (m.wet.load() > 0.0005f);           // cola de reverb activa (> -66 dBFS)
    bypassLed.setOn (proc.apvts.getRawParameterValue (cray::ids::bypass)->load() > 0.5f);

    static const char* names[4] = { "HALL", "ROOM", "PLATE", "CHAMBER" };
    const int e = juce::jlimit (0, 3, (int) std::lround (proc.apvts.getRawParameterValue (cray::ids::engine)->load()));
    lcd.setMain (names[e]);
}
