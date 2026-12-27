#include "BinaryData.h"
#include "PluginEditor.h"

struct SkinTheme {
    const char* name;
    uint32_t bgMain, cardBg, cardBorder, labelNormal, labelAccent, secTitle1, secTitle2, boxBg, boxText, boxOutline, scopeTrace, scopeGrid;
    bool isAmigaBevel, isRusFlag;
};
static const SkinTheme kSkins[11] = {
    { "DARK",       0xff141518, 0xff191a1f, 0xff32353f, 0xffd4d6dc, 0xffff7733, 0xffff7733, 0xff4ea8de, 0xff14161b, 0xfff2f4f8, 0xff2e323c, 0xffff6600, 0xff1b2420, false, false },
    { "AMIGA",      0xff8e9199, 0xffa6a9b0, 0xfff2f4f8, 0xff0b0d12, 0xff8c1d00, 0xff10141c, 0xff003388, 0xff0b0d10, 0xff39ff14, 0xff363940, 0xff39ff14, 0xff14331c, true,  false },
    { "RUS",        0xff141518, 0xffffffff, 0xff7d8594, 0xff05070b, 0xff05070b, 0xffffd166, 0xffffffff, 0xffffffff, 0xff080a0f, 0xff141820, 0xffff6600, 0xff1b2420, false, true  },
    { "303 SILVER", 0xffb8bcc4, 0xffcfd3db, 0xff4a4f59, 0xff111318, 0xffb33600, 0xffb33600, 0xff1c3d6e, 0xff111317, 0xffffb000, 0xff3a3f4a, 0xffffb000, 0xff262014, false, false },
    { "ACID UV",    0xff0e081c, 0xff170d2e, 0xff6b21a8, 0xffe9d5ff, 0xff00ff9c, 0xff00ff9c, 0xffff2a85, 0xff090514, 0xff00ff9c, 0xff7e22ce, 0xff00ff9c, 0xff1b1036, false, false },
    { "SOVIET",     0xff1d221c, 0xff282f26, 0xff5a6656, 0xffd2dec8, 0xffffaa2b, 0xff5cff6a, 0xffffaa2b, 0xff0a120a, 0xff5cff6a, 0xff3f4d3b, 0xff5cff6a, 0xff142b16, false, false },
    { "CYBER 2077", 0xff0b0c10, 0xff13151c, 0xfffcee09, 0xffe2e8f0, 0xfffcee09, 0xfffcee09, 0xff00f0ff, 0xff090a0e, 0xfffcee09, 0xff00f0ff, 0xff00f0ff, 0xff10262b, false, false },
    { "TR-909",     0xffc2bdb0, 0xffdad5c8, 0xff5c584f, 0xff1a1917, 0xffd94e00, 0xffd94e00, 0xff8f1d1d, 0xff1c1b18, 0xffff7722, 0xff4a463f, 0xffff6600, 0xff291c12, false, false },
    { "MS-DOS",     0xff000066, 0xff000084, 0xff00aaaa, 0xff55ffff, 0xffffff55, 0xffffff55, 0xff55ffff, 0xff000044, 0xffffff55, 0xff00aaaa, 0xff55ffff, 0xff002b44, false, false },
    { "GAMEBOY",    0xff6b8c10, 0xff8bac0f, 0xff0f380f, 0xff0f380f, 0xff306230, 0xff0f380f, 0xff0f380f, 0xff0f380f, 0xff9bbc0f, 0xff306230, 0xff9bbc0f, 0xff1d4214, false, false },
    { "SYNTHWAVE",  0xff120724, 0xff1d0c38, 0xffff2a85, 0xfffce7f3, 0xff00f5d4, 0xffff2a85, 0xff00f5d4, 0xff0c041a, 0xff00f5d4, 0xffff2a85, 0xffff2a85, 0xff291036, false, false }
};
TD3MOLookAndFeel::TD3MOLookAndFeel() {
    setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe6e6e6));
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff4c5260));
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff141416));
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff141518));
    setColour(juce::ComboBox::textColourId, juce::Colour(0xffe6e6e6));
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff3e414a));
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff18191d));
    setColour(juce::PopupMenu::textColourId, juce::Colour(0xffe6e6e6));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xffff5500));
}

void TD3MOLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float rotaryStartAngle,
                                        float rotaryEndAngle, juce::Slider& slider) {
    const auto bounds = juce::Rectangle<float>(float(x), float(y), float(width), float(height)).reduced(2.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const bool isAccent = slider.getProperties().getWithDefault("isAccent", false);
    const juce::Colour glowCol = isAccent ? juce::Colour(0xffff5500) : juce::Colour(0xffffbe0b);

    const float tickOuter = radius * 0.99f;
    for (int i = 0; i <= 20; ++i) {
        const float t = float(i) / 20.0f;
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const bool isMajor = (i % 5 == 0);
        const bool isActive = (t <= sliderPos + 0.002f);

        const float tickInner = isMajor ? (radius * 0.84f) : (radius * 0.90f);
        const float x1 = centre.x + std::sin(a) * tickInner;
        const float y1 = centre.y - std::cos(a) * tickInner;
        const float x2 = centre.x + std::sin(a) * tickOuter;
        const float y2 = centre.y - std::cos(a) * tickOuter;

        g.setColour(isActive ? glowCol.withAlpha(isMajor ? 1.0f : 0.85f)
                             : (isMajor ? juce::Colour(0xff727887) : juce::Colour(0xff3c4049)));
        g.drawLine(x1, y1, x2, y2, isMajor ? 1.9f : 1.0f);
    }

    const float wellR = radius * 0.79f;
    g.setColour(juce::Colour(0xff090a0c));
    g.fillEllipse(centre.x - wellR, centre.y - wellR, wellR * 2.0f, wellR * 2.0f);
    g.setColour(juce::Colour(0xff2c303a));
    g.drawEllipse(centre.x - wellR, centre.y - wellR, wellR * 2.0f, wellR * 2.0f, 1.0f);

    const float arcR = radius * 0.76f;
    juce::Path activePath;
    activePath.addCentredArc(centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
    g.setColour(glowCol.withAlpha(0.32f));
    g.strokePath(activePath, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(glowCol);
    g.strokePath(activePath, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float knobR = radius * 0.66f;
    for (int sh = 4; sh >= 1; --sh) {
        const float off = float(sh) * 1.35f;
        g.setColour(juce::Colours::black.withAlpha(0.22f));
        g.fillEllipse(centre.x - knobR + off * 0.7f, centre.y - knobR + off, knobR * 2.02f, knobR * 2.02f);
    }

    juce::ColourGradient skirtGrad(juce::Colour(0xff6c7280), centre.x - knobR * 0.5f, centre.y - knobR * 0.9f,
                                   juce::Colour(0xff101114), centre.x + knobR * 0.5f, centre.y + knobR * 0.9f, false);
    g.setGradientFill(skirtGrad);
    g.fillEllipse(centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

    const float knurlIn = knobR * 0.76f;
    const float knurlOut = knobR * 0.98f;
    for (int k = 0; k < 32; ++k) {
        const float ka = angle + (float(k) / 32.0f) * 6.283185f;
        const float kx1 = centre.x + std::sin(ka) * knurlIn;
        const float ky1 = centre.y - std::cos(ka) * knurlIn;
        const float kx2 = centre.x + std::sin(ka) * knurlOut;
        const float ky2 = centre.y - std::cos(ka) * knurlOut;
        const float shine = 0.5f - 0.5f * std::cos(ka - 0.6f);
        g.setColour(juce::Colours::white.withAlpha(0.04f + shine * 0.22f));
        g.drawLine(kx1, ky1, kx2, ky2, 1.1f);
    }

    g.setColour(juce::Colours::white.withAlpha(0.32f));
    g.drawEllipse(centre.x - knobR + 0.5f, centre.y - knobR + 0.5f, (knobR - 0.5f) * 2.0f, (knobR - 0.5f) * 2.0f, 1.0f);

    const float capR = knobR * 0.72f;
    juce::ColourGradient capGrad(juce::Colour(0xff3c404b), centre.x - capR * 0.45f, centre.y - capR * 0.45f,
                                 juce::Colour(0xff121317), centre.x + capR * 0.85f, centre.y + capR * 0.85f, true);
    g.setGradientFill(capGrad);
    g.fillEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

    g.setColour(juce::Colour(0xff08090b));
    g.drawEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.4f);
    g.setColour(juce::Colours::white.withAlpha(0.18f));
    g.drawEllipse(centre.x - capR + 1.2f, centre.y - capR + 1.2f, (capR - 1.2f) * 2.0f, (capR - 1.2f) * 2.0f, 0.9f);

    juce::Path pointer;
    const float ptrLen = knobR * 0.84f;
    const float ptrW = 2.8f;
    pointer.addRoundedRectangle(-ptrW * 0.5f, -knobR * 0.95f, ptrW, ptrLen, 1.3f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));

    g.setColour(glowCol.withAlpha(0.65f));
    g.strokePath(pointer, juce::PathStrokeType(2.8f));
    g.setColour(juce::Colours::white);
    g.fillPath(pointer);

    g.setColour(juce::Colour(0xff0b0c0e));
    g.fillEllipse(centre.x - 2.4f, centre.y - 2.4f, 4.8f, 4.8f);
}

void TD3MOLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                        bool, bool) {
    auto bounds = button.getLocalBounds().toFloat().reduced(4.0f);
    const bool state = button.getToggleState();

    const float swW = 36.0f;
    const float swH = 19.0f;
    const float swX = bounds.getCentreX() - swW * 0.5f;
    const float swY = bounds.getCentreY() - swH * 0.5f;

    g.setColour(juce::Colour(0xff121315));
    g.fillRoundedRectangle(swX, swY, swW, swH, 4.0f);
    g.setColour(juce::Colour(0xff52555e));
    g.drawRoundedRectangle(swX, swY, swW, swH, 4.0f, 1.2f);

    const float batW = 13.0f;
    const float batH = 13.0f;
    const float batX = state ? (swX + swW - batW - 3.0f) : (swX + 3.0f);
    const float batY = swY + 3.0f;

    g.setColour(state ? juce::Colour(0xffff5500) : juce::Colour(0xffd0d3dc));
    g.fillRoundedRectangle(batX, batY, batW, batH, 3.0f);
}

juce::Font TD3MOLookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight) {
    return juce::Font(juce::FontOptions(std::min(11.0f, float(buttonHeight) * 0.44f), juce::Font::bold));
}

StepLengthBar::StepLengthBar(TD3MOAudioProcessor& p) : processor_(p) {}

void StepLengthBar::paint(juce::Graphics& g) {
    auto b = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(juce::Colour(0xff121316));
    g.fillRoundedRectangle(b, 4.0f);

    const int len = processor_.getPatternLength();
    const float ratio = float(len) / 64.0f;
    auto fillArea = b.reduced(2.0f);
    fillArea.setWidth(fillArea.getWidth() * ratio);

    g.setColour(juce::Colour(0xffff5500).withAlpha(0.75f));
    g.fillRoundedRectangle(fillArea, 3.0f);

    g.setColour(juce::Colour(0xff3e414a));
    for (int i = 1; i < 4; ++i) {
        const float x = b.getX() + b.getWidth() * (float(i) * 0.25f);
        g.drawVerticalLine(int(x), b.getY() + 2.0f, b.getBottom() - 2.0f);
    }

    g.drawRoundedRectangle(b, 4.0f, 1.0f);

    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.drawText("STEPS: " + juce::String(len) + "/64",
               getLocalBounds(), juce::Justification::centred);
}

void StepLengthBar::mouseDown(const juce::MouseEvent& e) {
    if (e.mods.isLeftButtonDown()) updateFromMouse(e.x);
}

void StepLengthBar::mouseDrag(const juce::MouseEvent& e) {
    if (e.mods.isLeftButtonDown()) updateFromMouse(e.x);
}

void StepLengthBar::updateFromMouse(int x) {
    const float w = float(std::max(1, getWidth()));
    const float norm = std::clamp(float(x) / w, 0.0f, 1.0f);
    const int newLen = std::clamp(int(std::round(norm * 63.0f)) + 1, 1, 64);
    if (newLen != processor_.getPatternLength()) {
        processor_.setPatternLength(newLen);
        repaint();
        if (onLengthChanged) onLengthChanged(newLen);
    }
}

MidiDragExportButton::MidiDragExportButton(TD3MOAudioProcessor& p) : processor_(p) {
    setMouseCursor(juce::MouseCursor::DraggingHandCursor);
}

void MidiDragExportButton::paint(juce::Graphics& g) {
    auto b = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(dragStarted_ ? juce::Colour(0xff009944) : juce::Colour(0xff2c3545));
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(juce::Colour(0xff5a6880));
    g.drawRoundedRectangle(b, 4.0f, 1.0f);

    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText(dragStarted_ ? "SAVED!" : "SAVE MID", getLocalBounds(), juce::Justification::centred);
}

void MidiDragExportButton::mouseDown(const juce::MouseEvent& e) {
    auto midFile = processor_.exportSequenceToTempMidiFile();
    if (!midFile.existsAsFile()) return;

    if (e.mods.isRightButtonDown()) {
        midFile.revealToUser();
        return;
    }

    dragStarted_ = true;
    repaint();
}

void MidiDragExportButton::mouseDrag(const juce::MouseEvent&) {}

TD3MOAudioProcessorEditor::TD3MOAudioProcessorEditor(TD3MOAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p), midiDragBtn_(p), lengthBar_(p) {
    setLookAndFeel(&lookAndFeel_);
    reloadCustomBackground();

    // Row 1: Main 303 + Devil Fish Filter & Envelope Controls (knobs 0..6)
    addKnob("cutoff",      "CUTOFF",      true);
    addKnob("resonance",   "RESONANCE",   true);
    addKnob("envMod",      "ENV MOD",     true);
    addKnob("normDecay",   "NORM DECAY",  false);
    addKnob("accDecay",    "ACC DECAY",   true);
    addKnob("accentAmt",   "ACCENT",      true);
    addKnob("accResBoost", "ACC RES",     true);

    // Row 2: Modded Out / Drive / Sub / Slide / Master (knobs 7..13)
    addKnob("slideTime", "SLIDE TIME", false);
    addKnob("subLevel",  "SUB LEVEL",  true);
    addKnob("filterFM",  "FILTER FM",  true);
    addKnob("muffler",   "MUFFLER",    true);
    addKnob("drive",     "OVERDRIVE",  true);
    addKnob("tone",      "TONE",       false);
    addKnob("masterVol", "VOLUME",     false);

    // Row 3: Dual VCO / Psy-Bass Engine (knobs 14..17)
    addKnob("osc2Level", "OSC 2 MIX",  true);
    addKnob("osc2Semi",  "OSC 2 SEMI", false);
    addKnob("osc2Fine",  "OSC 2 FINE", false);
    addKnob("osc2Ring",  "RING 2->1",  true);

    osc2WaveLabel_.setText("OSC 2 WAVE", juce::dontSendNotification);
    osc2WaveLabel_.setJustificationType(juce::Justification::centred);
    osc2WaveLabel_.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    osc2WaveLabel_.setColour(juce::Label::textColourId, juce::Colour(0xffff7733));
    addAndMakeVisible(osc2WaveLabel_);

    osc2WaveBox_.addItemList({ "SAW", "SQUARE", "TRIANGLE", "SINE" }, 1);
    osc2WaveAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "osc2Wave", osc2WaveBox_);
    addAndMakeVisible(osc2WaveBox_);

    // LFO & Mod Matrix Knobs (indices 18..21)
    addKnob("lfoRate", "LFO RATE", true);
    addKnob("modAmt1", "MOD 1 AMT", false);
    addKnob("modAmt2", "MOD 2 AMT", false);
    addKnob("modAmt3", "MOD 3 AMT", false);

    // Row 4: Stereo BBD Chorus & Tape Delay Knobs (indices 22..25)
    addKnob("chorusMix",  "CHORUS MIX",  true);
    addKnob("chorusRate", "CHORUS RATE", false);
    addKnob("delayMix",   "DELAY MIX",   true);
    addKnob("delayFb",    "DELAY FB",    false);
    addKnob("reverbMix",  "REV MIX",     true);
    addKnob("reverbSize", "REV SIZE",    false);

    delayTimeLabel_.setText("DELAY TIME", juce::dontSendNotification);
    delayTimeLabel_.setJustificationType(juce::Justification::centred);
    delayTimeLabel_.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    delayTimeLabel_.setColour(juce::Label::textColourId, juce::Colour(0xff4ea8de));
    addAndMakeVisible(delayTimeLabel_);

    delayTimeBox_.addItemList({ "1/32", "1/16", "1/16D", "1/8", "1/8D", "1/4", "1/4D", "1/2" }, 1);
    delayTimeAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "delayTime", delayTimeBox_);
    addAndMakeVisible(delayTimeBox_);

    lfoWaveBox_.addItemList({ "SINE", "TRI", "SAW DN", "SAW UP", "SQUARE", "S&H RND" }, 1);
    lfoWaveAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "lfoWave", lfoWaveBox_);
    addAndMakeVisible(lfoWaveBox_);

    lfoSyncBox_.addItemList({ "FREE", "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T" }, 1);
    lfoSyncAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "lfoSync", lfoSyncBox_);
    addAndMakeVisible(lfoSyncBox_);

    addAndMakeVisible(lfoRetrigSwitch_);
    lfoRetrigAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "lfoRetrig", lfoRetrigSwitch_);
    lfoRetrigLabel_.setText("RETRIG", juce::dontSendNotification);
    lfoRetrigLabel_.setJustificationType(juce::Justification::centred);
    lfoRetrigLabel_.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    lfoRetrigLabel_.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    addAndMakeVisible(lfoRetrigLabel_);

    const juce::StringArray modDests{"OFF", "CUTOFF", "RESONANCE", "FILTER FM", "ENV MOD",
                                     "OSC1 PITCH", "OSC2 PITCH", "OSC2 MIX", "RING 2->1", "OVERDRIVE", "VOLUME", "WT A POS", "WT A PITCH", "WT A MIX", "WT B POS", "WT B PITCH", "WT B MIX"};
    for (size_t s = 0; s < 3; ++s) {
        modDestBoxes_[s].addItemList(modDests, 1);
        modDestAttachments_[s] = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            audioProcessor.apvts, "modDest" + juce::String(int(s + 1)), modDestBoxes_[s]);
        addAndMakeVisible(modDestBoxes_[s]);
    }

    auto initSwitch = [this](juce::ToggleButton& sw, juce::Label& lbl, const juce::String& text,
                             const juce::String& paramID,
                             std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att) {
        addAndMakeVisible(sw);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, paramID, sw);
        lbl.setText(text, juce::dontSendNotification);
        lbl.setJustificationType(juce::Justification::centred);
        lbl.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        lbl.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
        addAndMakeVisible(lbl);
    };

    initSwitch(waveformSwitch_,  waveformLabel_,  "SAW / SQR",     "waveform",  waveformAttachment_);
    initSwitch(subOctaveSwitch_, subOctaveLabel_, "-1 / -2 OCT",   "subOctave", subOctaveAttachment_);
    initSwitch(fmEnvSwitch_,     fmEnvLabel_,     "FM DIRECT/ENV", "fmEnv",     fmEnvAttachment_);

    refreshPresetList();
    presetBox_.setSelectedId(audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox_.onChange = [this] {
        const int idx = presetBox_.getSelectedId() - 1;
        if (idx >= 0 && idx != audioProcessor.getCurrentProgram()) {
            audioProcessor.loadFactoryPreset(idx);
            syncSequencerControlsFromProcessor();
            updateSkipButtons();
    refreshStepColumns();
        audioProcessor.saveAutoSession();
            refreshPresetList();
            audioProcessor.saveAutoSession();
        }
    };
    addAndMakeVisible(presetBox_);

    auto stepPreset = [this](int delta) {
        const int total = audioProcessor.getNumPrograms();
        if (total <= 0) return;
        const int cur = std::max(0, presetBox_.getSelectedId() - 1);
        const int next = (cur + delta + total) % total;
        presetBox_.setSelectedId(next + 1, juce::sendNotificationSync);
    };

    prevPresetBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff25272e));
    prevPresetBtn_.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    prevPresetBtn_.onClick = [stepPreset] { stepPreset(-1); };
    addAndMakeVisible(prevPresetBtn_);

    nextPresetBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff25272e));
    nextPresetBtn_.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    nextPresetBtn_.onClick = [stepPreset] { stepPreset(1); };
    addAndMakeVisible(nextPresetBtn_);

    savePresetBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff00873e));
    savePresetBtn_.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    savePresetBtn_.onClick = [this] {
        auto* aw = new juce::AlertWindow("Save TD-3-MO Preset",
                                         "Enter preset name (saves synth + 64-step sequence):",
                                         juce::MessageBoxIconType::NoIcon, this);
        const int nextNum = audioProcessor.getNumPrograms() - 11;
        aw->addTextEditor("presetName", "DarkPsy_Patch_" + juce::String(std::max(1, nextNum)).paddedLeft('0', 2), "Name:");
        aw->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
        aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

        aw->enterModalState(true, juce::ModalCallbackFunction::create([this, aw](int result) {
            if (result == 1) {
                const auto name = aw->getTextEditorContents("presetName");
                if (audioProcessor.saveUserPreset(name)) {
                    refreshPresetList();
                }
            }
        }), true);
    };
    addAndMakeVisible(savePresetBtn_);

    delPresetBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff7a1c1c));
    delPresetBtn_.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    delPresetBtn_.setEnabled(audioProcessor.isUserPreset(audioProcessor.getCurrentProgram()));
    delPresetBtn_.onClick = [this] {
        const int idx = presetBox_.getSelectedId() - 1;
        if (audioProcessor.deleteUserPreset(idx)) {
            refreshPresetList();
        }
    };
    addAndMakeVisible(delPresetBtn_);

    scaleBox_.addItemList({ "PHRYGIAN", "LOCRIAN", "HIJAZ", "DARK CHROM", "MINOR" }, 1);
    scaleBox_.setSelectedId(audioProcessor.getScaleIndex() + 1, juce::dontSendNotification);
    scaleBox_.onChange = [this] {
        const int idx = scaleBox_.getSelectedId() - 1;
        if (idx >= 0) audioProcessor.setScaleIndex(idx);
    };
    addAndMakeVisible(scaleBox_);

    auto styleActionBtn = [this](juce::TextButton& btn, juce::Colour col) {
        btn.setColour(juce::TextButton::buttonColourId, col);
        btn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        addAndMakeVisible(btn);
    };

    styleActionBtn(mutateBtn_, juce::Colour(0xff005bb5));
    mutateBtn_.onClick = [this] {
        audioProcessor.mutateSequence(0.25f);
        refreshStepColumns();
        audioProcessor.saveAutoSession();
    };

    styleActionBtn(rndSeqBtn_, juce::Colour(0xff2c303a));
    rndSeqBtn_.onClick = [this] {
        audioProcessor.randomizeSequence();
        refreshStepColumns();
        audioProcessor.saveAutoSession();
    };

    styleActionBtn(rndAllBtn_, juce::Colour(0xffc94200));
    rndAllBtn_.onClick = [this] {
        audioProcessor.randomizeAll();
        refreshStepColumns();
        audioProcessor.saveAutoSession();
    };

    styleActionBtn(dup16Btn_, juce::Colour(0xff2b4c5e));
    dup16Btn_.onClick = [this] {
audioProcessor.duplicateFirst16ToAll();
refreshStepColumns();
        audioProcessor.saveAutoSession();
};
styleActionBtn(clearSeqBtn_, juce::Colour(0xff262830));
clearSeqBtn_.onClick = [this] {
audioProcessor.clearSequence();
refreshStepColumns();
        audioProcessor.saveAutoSession();
};
runStopBtn_.setClickingTogglesState(true);
runStopBtn_.setToggleState(audioProcessor.isSeqRunning(), juce::dontSendNotification);
runStopBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff25272e));
runStopBtn_.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff009944));
runStopBtn_.onClick = [this] { audioProcessor.setSeqRunning(runStopBtn_.getToggleState()); };
addAndMakeVisible(runStopBtn_);
hostSyncBtn_.setClickingTogglesState(true);
hostSyncBtn_.setToggleState(audioProcessor.isHostSync(), juce::dontSendNotification);
hostSyncBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff25272e));
hostSyncBtn_.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffd94800));
hostSyncBtn_.onClick = [this] { audioProcessor.setHostSync(hostSyncBtn_.getToggleState()); };
addAndMakeVisible(hostSyncBtn_);
followBtn_.setClickingTogglesState(true);
followBtn_.setToggleState(true, juce::dontSendNotification);
followBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff25272e));
followBtn_.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff386fa4));
addAndMakeVisible(followBtn_);
midiOutBtn_.setClickingTogglesState(true);
midiOutBtn_.setToggleState(audioProcessor.isMidiOutEnabled(), juce::dontSendNotification);
midiOutBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff25272e));
midiOutBtn_.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffb5179e));
midiOutBtn_.onClick = [this] { audioProcessor.setMidiOutEnabled(midiOutBtn_.getToggleState()); };
addAndMakeVisible(midiOutBtn_);
auto getSkinPrefs = []() {
        juce::PropertiesFile::Options opts;
        opts.applicationName = "DreamACiD";
        opts.folderName = "DreamACiD";
        opts.filenameSuffix = ".settings";
        return std::make_unique<juce::PropertiesFile>(opts);
    };
    if (auto pf = getSkinPrefs())
        skinMode_ = std::clamp(pf->getIntValue("defaultSkin", 0), 0, 10);

    for (int i = 0; i < 11; ++i) skinBox_.addItem(kSkins[i].name, i + 1);
    skinBox_.addSeparator();
    skinBox_.addItem("* SAVE DEFAULT", 12);
    skinBox_.setSelectedId(skinMode_ + 1, juce::dontSendNotification);
    skinBox_.onChange = [this, getSkinPrefs] {
        int sel = skinBox_.getSelectedId();
        if (sel == 12) {
            if (auto pf = getSkinPrefs()) {
                pf->setValue("defaultSkin", skinMode_);
                pf->saveIfNeeded();
            }
            skinBox_.setSelectedId(skinMode_ + 1, juce::dontSendNotification);
            return;
        }
        skinMode_ = std::clamp(sel - 1, 0, 10);
        applySkinColors();
        repaint();
    };
    addAndMakeVisible(skinBox_);
    addAndMakeVisible(aboutBtn_);
aboutBtn_.onClick = [this] {
auto title = juce::String(juce::CharPointer_UTF8("Dream ACiD v5.0  //  sCRAM pROJECT"));
auto msg   = juce::String(juce::CharPointer_UTF8(
"Сделано в России с любовью, sCRAM pROJECT (c) 2027\n\n"
"(посвящается моей единственной и не повторимой женщине - Карине!)"
));
juce::AlertWindow::showMessageBoxAsync(
juce::MessageBoxIconType::InfoIcon,
title,
msg,
"OK",
this
);
};
transposeLabel_.setText("", juce::dontSendNotification);
transposeLabel_.setJustificationType(juce::Justification::centredRight);
transposeLabel_.setFont(juce::FontOptions(9.5f, juce::Font::bold));
transposeLabel_.setColour(juce::Label::textColourId, juce::Colour(0xffffb703));
addAndMakeVisible(transposeLabel_);
transposeSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
transposeSlider_.setRange(-24.0, 24.0, 1.0);
transposeSlider_.setValue(double(audioProcessor.realtimeTranspose_.load()), juce::dontSendNotification);
transposeSlider_.onDragStart = [this] {
if (auto* p = audioProcessor.apvts.getParameter("transpose")) p->beginChangeGesture();
};
transposeSlider_.onDragEnd = [this] {
if (auto* p = audioProcessor.apvts.getParameter("transpose")) p->endChangeGesture();
};
transposeSlider_.onValueChange = [this] {
const int st = juce::roundToInt(transposeSlider_.getValue());
audioProcessor.realtimeTranspose_.store(st);
if (auto* p = audioProcessor.apvts.getParameter("transpose"))
p->setValueNotifyingHost(p->convertTo0to1(float(st)));
};
transposeSlider_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 22);
transposeSlider_.setDoubleClickReturnValue(true, 0.0);
transposeSlider_.textFromValueFunction = [](double val) { return "TR:" + juce::String(int(std::round(val))); };
addAndMakeVisible(transposeSlider_);
addAndMakeVisible(midiDragBtn_);
    auto setSkipMode = [this](int mode) {
        if (auto* p = audioProcessor.apvts.getParameter("stepSkipMode")) {
            p->beginChangeGesture();
            p->setValueNotifyingHost(float(mode) / 2.0f);
            p->endChangeGesture();
        }
        updateSkipButtons();
        refreshStepColumns();
        audioProcessor.saveAutoSession();
    };
    skipOddBtn_.onClick  = [setSkipMode] { setSkipMode(0); };
    skipAllBtn_.onClick  = [setSkipMode] { setSkipMode(1); };
    skipEvenBtn_.onClick = [setSkipMode] { setSkipMode(2); };
    addAndMakeVisible(skipOddBtn_);
    addAndMakeVisible(skipAllBtn_);
    addAndMakeVisible(skipEvenBtn_);
    updateSkipButtons();
bpmSlider_.setSliderStyle(juce::Slider::LinearBar);
bpmSlider_.setRange(40.0, 260.0, 0.5);
bpmSlider_.setValue(audioProcessor.getInternalBpm(), juce::dontSendNotification);
bpmSlider_.setTextValueSuffix(" BPM");
bpmSlider_.onValueChange = [this] { audioProcessor.setInternalBpm(float(bpmSlider_.getValue())); };
addAndMakeVisible(bpmSlider_);
const char* rootNames[] = { "C1","C#1","D1","D#1","E1","F1","F#1","G1","G#1","A1","A#1","B1",
"C2","C#2","D2","D#2","E2","F2","F#2","G2","G#2","A2","A#2","B2",
"C3","C#3","D3","D#3","E3","F3","F#3","G3","G#3","A3","A#3","B3" };
for (int i = 0; i < 36; ++i) rootBox_.addItem(rootNames[i], 24 + i);
rootBox_.setSelectedId(audioProcessor.getRootNote(), juce::dontSendNotification);
rootBox_.onChange = [this] { audioProcessor.setRootNote(rootBox_.getSelectedId()); };
addAndMakeVisible(rootBox_);
gateSlider_.setSliderStyle(juce::Slider::LinearBar);
gateSlider_.setRange(15.0, 95.0, 1.0);
gateSlider_.setValue(audioProcessor.getGateLength() * 100.0f, juce::dontSendNotification);
gateSlider_.setTextValueSuffix("%");
gateSlider_.onValueChange = [this] {
audioProcessor.setGateLength(float(gateSlider_.getValue()) * 0.01f);
};
addAndMakeVisible(gateSlider_);
lengthBar_.onLengthChanged = [this](int) { refreshStepColumns(); };
addAndMakeVisible(lengthBar_);
const char* pageTitles[4] = { "1-16", "17-32", "33-48", "49-64" };
for (size_t pIdx = 0; pIdx < 4; ++pIdx) {
pageBtns_[pIdx].setButtonText(pageTitles[pIdx]);
pageBtns_[pIdx].setClickingTogglesState(true);
pageBtns_[pIdx].setRadioGroupId(404);
pageBtns_[pIdx].setToggleState(pIdx == 0, juce::dontSendNotification);
pageBtns_[pIdx].setColour(juce::TextButton::buttonColourId, juce::Colour(0xff22242a));
pageBtns_[pIdx].setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffff5500));
pageBtns_[pIdx].onClick = [this, pIdx] {
if (pageBtns_[pIdx].getToggleState()) {
currentPage_ = int(pIdx);
refreshStepColumns();
        audioProcessor.saveAutoSession();
}
};
addAndMakeVisible(pageBtns_[pIdx]);
}
for (size_t col = 0; col < 16; ++col) {
auto& ui = stepCols_[col];
ui.indexLabel.setJustificationType(juce::Justification::centred);
ui.indexLabel.setFont(juce::FontOptions(10.5f, juce::Font::bold));
addAndMakeVisible(ui.indexLabel);
ui.noteBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff17181d));
ui.noteBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff0f0f0));
ui.noteBtn.onStepChange = [this, col](int delta) {
const int stepIdx = currentPage_ * 16 + int(col);
auto s = audioProcessor.getStep(stepIdx);
s.note = (s.note + delta + 12) % 12;
audioProcessor.setStep(stepIdx, s);
refreshStepColumns();
        audioProcessor.saveAutoSession();
};
addAndMakeVisible(ui.noteBtn);
ui.octBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff24262d));
ui.octBtn.onClick = [this, col] {
const int stepIdx = currentPage_ * 16 + int(col);
auto s = audioProcessor.getStep(stepIdx);
s.octave = (s.octave == 0) ? 1 : ((s.octave == 1) ? -1 : 0);
audioProcessor.setStep(stepIdx, s);
refreshStepColumns();
        audioProcessor.saveAutoSession();
};
addAndMakeVisible(ui.octBtn);
auto setupStepToggle = [this, col](juce::TextButton& btn, juce::Colour onCol, auto setter) {
btn.setClickingTogglesState(true);
btn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1b1c20));
btn.setColour(juce::TextButton::buttonOnColourId, onCol);
btn.onClick = [this, col, &btn, setter] {
const int stepIdx = currentPage_ * 16 + int(col);
auto s = audioProcessor.getStep(stepIdx);
setter(s, btn.getToggleState());
audioProcessor.setStep(stepIdx, s);
};
addAndMakeVisible(btn);
};
setupStepToggle(ui.gateBtn,  juce::Colour(0xff009944), [](SequencerStep& s, bool v) { s.gate = v; });
setupStepToggle(ui.accBtn,   juce::Colour(0xffff5500), [](SequencerStep& s, bool v) { s.accent = v; });
setupStepToggle(ui.slideBtn, juce::Colour(0xff0088cc), [](SequencerStep& s, bool v) { s.slide = v; });
}
refreshStepColumns();
        audioProcessor.saveAutoSession();
setResizable(false, false);
constrainer_.setMinimumSize(800, 450);
constrainer_.setMaximumSize(2200, 1400);
resizerCorner_ = std::make_unique<juce::ResizableCornerComponent>(this, &constrainer_);
addAndMakeVisible(*resizerCorner_);
    // Row 5: OSC 3 Wavetable (Xfer Serum 2048) -> knobs_[28..31] (ДО setSize!)
    addKnob("osc3Morph", "WT MORPH",   true);
    addKnob("osc3Level", "OSC 3 MIX",  true);
    addKnob("osc3Semi",  "OSC 3 SEMI", false);
    addKnob("osc3Fine",  "OSC 3 FINE", false);
    addKnob("osc4Morph", "WT B MORPH", true);
    addKnob("osc4Level", "OSC 4 MIX",  true);
    addKnob("osc4Semi",  "OSC 4 SEMI", false);
    addKnob("osc4Fine",  "OSC 4 FINE", false);
    setSize(1140, 745);

    loadWtBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a2d34));
    loadWtBtn_.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff00e5ff));
    loadWtBtn_.onClick = [this] {
        wtFileChooser_ = std::make_unique<juce::FileChooser>(
            "Select Xfer Serum Wavetable (.wav)", juce::File{}, "*.wav");
        wtFileChooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc) {
                const auto file = fc.getResult();
                if (file.existsAsFile() && audioProcessor.loadOsc3WavetableFile(file)) {
                    wtFileLabel_.setText("WT: " + audioProcessor.getLoadedWtName(), juce::dontSendNotification);
                }
            });
    };
    addAndMakeVisible(loadWtBtn_);

    wtFileLabel_.setText("WT: " + audioProcessor.getLoadedWtName(), juce::dontSendNotification);
    wtFileLabel_.setJustificationType(juce::Justification::centredLeft);
    wtFileLabel_.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    wtFileLabel_.setColour(juce::Label::textColourId, juce::Colour(0xff00e5ff));
    addAndMakeVisible(wtFileLabel_);

    wtModeBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a2d34));
    wtModeBtn_.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfffcee09));
    wtModeBtn_.onClick = [this] {
        wtView3D_ = !wtView3D_;
        wtModeBtn_.setButtonText(wtView3D_ ? "3D" : "2D");
        repaint();
    };
    addAndMakeVisible(wtModeBtn_);

    loadWt4Btn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a2d34));
    loadWt4Btn_.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff00e5ff));
    loadWt4Btn_.onClick = [this] {
        wt4FileChooser_ = std::make_unique<juce::FileChooser>(
            "Select Xfer Serum Wavetable B (.wav)", juce::File{}, "*.wav");
        wt4FileChooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc) {
                const auto file = fc.getResult();
                if (file.existsAsFile() && audioProcessor.loadOsc4WavetableFile(file)) {
                    wt4FileLabel_.setText("WT: " + audioProcessor.getLoadedWt4Name(), juce::dontSendNotification);
                }
            });
    };
    addAndMakeVisible(loadWt4Btn_);

    wt4FileLabel_.setText("WT: " + audioProcessor.getLoadedWt4Name(), juce::dontSendNotification);
    wt4FileLabel_.setJustificationType(juce::Justification::centredLeft);
    wt4FileLabel_.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    wt4FileLabel_.setColour(juce::Label::textColourId, juce::Colour(0xff00e5ff));
    addAndMakeVisible(wt4FileLabel_);

    wt4ModeBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a2d34));
    wt4ModeBtn_.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfffcee09));
    wt4ModeBtn_.onClick = [this] {
        wt4View3D_ = !wt4View3D_;
        wt4ModeBtn_.setButtonText(wt4View3D_ ? "3D" : "2D");
        repaint();
    };
    addAndMakeVisible(wt4ModeBtn_);
applySkinColors();
    startTimerHz(30);
}
TD3MOAudioProcessorEditor::~TD3MOAudioProcessorEditor() {
    audioProcessor.saveAutoSession();
stopTimer();
knobs_.clear();
waveformAttachment_.reset();
subOctaveAttachment_.reset();
fmEnvAttachment_.reset();
osc2WaveAttachment_.reset();
lfoWaveAttachment_.reset();
lfoSyncAttachment_.reset();
lfoRetrigAttachment_.reset();
delayTimeAttachment_.reset();
for (auto& a : modDestAttachments_) a.reset();
transposeAttachment_.reset();
setLookAndFeel(nullptr);
}

void TD3MOAudioProcessorEditor::refreshPresetList() {
    presetBox_.clear(juce::dontSendNotification);
    auto* root = presetBox_.getRootMenu();
    const auto names = audioProcessor.getPresetNames();
    const int cur = audioProcessor.getCurrentProgram();

    juce::PopupMenu acidMenu, psyMenu, wtMenu, userMenu;
    for (int i = 0; i < names.size(); ++i) {
        const bool isTicked = (i == cur);
        if (i < 8) {
            acidMenu.addItem(i + 1, names[i], true, isTicked);
        } else if (i < 12) {
            psyMenu.addItem(i + 1, names[i], true, isTicked);
        } else if (i < 18) {
            wtMenu.addItem(i + 1, names[i], true, isTicked);
        } else {
            userMenu.addItem(i + 1, names[i].replace("[USER] ", ""), true, isTicked);
        }
    }

    root->addSectionHeader("DREAM ACID v5.0 // BANK");
    root->addSubMenu("ACID 303 CLASSICS", acidMenu);
    root->addSubMenu("PSYTRANCE & DARKPSY", psyMenu);
    root->addSubMenu("DUAL WAVETABLE v5.0", wtMenu);
    if (userMenu.getNumItems() > 0) {
        root->addSeparator();
        root->addSubMenu("USER PATCHES", userMenu);
    }

    presetBox_.setSelectedId(cur + 1, juce::dontSendNotification);
    delPresetBtn_.setEnabled(audioProcessor.isUserPreset(cur));
}

void TD3MOAudioProcessorEditor::syncSequencerControlsFromProcessor() {
    hostSyncBtn_.setToggleState(audioProcessor.isHostSync(), juce::dontSendNotification);
    midiOutBtn_.setToggleState(audioProcessor.isMidiOutEnabled(), juce::dontSendNotification);
    bpmSlider_.setValue(audioProcessor.getInternalBpm(), juce::dontSendNotification);
    rootBox_.setSelectedId(audioProcessor.getRootNote(), juce::dontSendNotification);
    gateSlider_.setValue(audioProcessor.getGateLength() * 100.0f, juce::dontSendNotification);
}

void TD3MOAudioProcessorEditor::mouseDown(const juce::MouseEvent& e) {
    {
        const float wtSx = float(getWidth()) / 1140.0f, wtSy = float(getHeight()) / 745.0f;
        const auto pt = e.position.transformedBy(juce::AffineTransform::scale(1.0f / wtSx, 1.0f / wtSy));
        if (juce::Rectangle<float>(16.0f, 52.0f, 273.0f, 54.0f).contains(pt)) {
            wt4View3D_ = !wt4View3D_;
            wt4ModeBtn_.setButtonText(wt4View3D_ ? "3D" : "2D");
            repaint();
            return;
        }
        if (juce::Rectangle<float>(16.0f, 496.0f, 273.0f, 58.0f).contains(pt)) {
            wtView3D_ = !wtView3D_;
            wtModeBtn_.setButtonText(wtView3D_ ? "3D" : "2D");
            repaint();
            return;
        }
    }
    const float sx = float(getWidth()) / 1140.0f;
    const float sy = float(getHeight()) / 745.0f;
    const float bx = float(e.x) / sx;
    const float by = float(e.y) / sy;

    if (bx >= 14.0f && bx <= 290.0f && by >= 206.0f && by <= 260.0f) {
        fxMode_ = (fxMode_ + (e.mods.isRightButtonDown() ? 5 : 1)) % 6;
        runAmigaBlitter();
        repaint(0, 0, int(std::ceil(305.0f * sx)), int(std::ceil(745.0f * sy)));
    } else if (bx >= 10.0f && bx <= 295.0f && by > 260.0f && by <= 445.0f) {
        nextArtSlide();
        repaint(0, 0, int(std::ceil(305.0f * sx)), int(std::ceil(745.0f * sy)));
    }
}

void TD3MOAudioProcessorEditor::nextArtSlide() {
    if (artSlides_.empty()) return;
    artIndex_ = (artIndex_ + 1) % static_cast<int>(artSlides_.size());
    customBgImage_ = artSlides_[static_cast<size_t>(artIndex_)];
    artCached_ = juce::Image();
    artSlideTicks_ = 0;
    runAmigaBlitter();
}

void TD3MOAudioProcessorEditor::runAmigaBlitter() {
    constexpr int w = 96;
    constexpr int h = 144;
    if (!customBgImage_.isValid()) return;

    if (!artCached_.isValid() || artCached_.getWidth() != w || artCached_.getHeight() != h) {
        juce::Image sw(juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
        juce::Graphics ig(sw);
        ig.drawImage(customBgImage_, 0, 0, w, h, 0, 0, customBgImage_.getWidth(), customBgImage_.getHeight());
        artCached_ = sw;
    }
    juce::Image frame(juce::Image::ARGB, w, h, true, juce::SoftwareImageType());

    juce::Image::BitmapData src(artCached_, juce::Image::BitmapData::readOnly);
    juce::Image::BitmapData dst(frame, juce::Image::BitmapData::writeOnly);

    const int mode = fxMode_ % 6;
    if (mode == 5) {
        for (int y = 0; y < h; ++y)
            std::memcpy(dst.getLinePointer(y), src.getLinePointer(y), size_t(w) * 4);
        blitterOut_ = frame;
        return;
    }

    static float sinLut[2048];
    static bool lutInit = false;
    if (!lutInit) {
        for (int i = 0; i < 2048; ++i)
            sinLut[i] = std::sin(float(i) * 6.2831853f / 2048.0f);
        lutInit = true;
    }
    auto fastSin = [](float rad) noexcept -> float {
        return sinLut[int(rad * 325.94932f) & 2047];
    };
    auto fastCos = [&fastSin](float rad) noexcept -> float {
        return fastSin(rad + 1.5707963f);
    };

    const float ph = amigaPhase_;
    const float energy = 0.55f + morphEnergy_ * 0.85f;
    const float angle = (mode == 2) ? (ph * 0.95f) : (ph * 0.55f);
    const float zoom = (mode == 2) ? (1.12f + 0.48f * fastSin(ph * 0.48f) * energy) : 1.0f;
    const int fpCa = int(fastCos(angle) * zoom * 256.0f);
    const int fpSa = int(fastSin(angle) * zoom * 256.0f);
    const int halfW = w >> 1;
    const int halfH = h >> 1;

    int waveX[w], waveY[h];
    for (int x = 0; x < w; ++x)
        waveX[x] = int((fastSin(ph * 1.1f + x * 0.14f) + 0.45f * fastCos(ph * 1.6f - x * 0.22f)) * (5.5f * energy));
    for (int y = 0; y < h; ++y)
        waveY[y] = int((fastCos(ph * 1.3f + y * 0.10f) + 0.45f * fastSin(ph * 0.9f + y * 0.16f)) * (6.5f * energy));

    for (int y = 0; y < h; ++y) {
        const int wy = waveY[y];
        const int dy = y - halfH;
        const int twistShift = int(fastSin(ph * 1.5f + y * 0.09f) * 18.0f * energy);
        const int twistScale = int((1.0f + 0.35f * fastCos(ph * 1.05f + y * 0.06f) * energy) * 256.0f);
        auto* dLine = reinterpret_cast<uint32_t*>(dst.getLinePointer(y));

        for (int x = 0; x < w; ++x) {
            int sx = x, sy = y;
            if (mode == 0) {
                sx = (x + wy + waveX[(x + y) % w]) % w;
                sy = (y + waveX[x] + (wy >> 1)) % h;
            } else if (mode == 1) {
                int dx = x - halfW;
                int adx = (dx < 0) ? -dx : dx;
                int ady = (dy < 0) ? -dy : dy;
                if (adx > ady) { int sw = adx; adx = ady; ady = sw; }
                sx = (((adx * fpCa - ady * fpSa) >> 8) + halfW + wy) % w;
                sy = (((adx * fpSa + ady * fpCa) >> 8) + halfH) % h;
            } else if (mode == 2) {
                const int dx = x - halfW;
                sx = (((dx * fpCa - dy * fpSa) >> 8) + halfW + int(ph * 16.0f)) % w;
                sy = (((dx * fpSa + dy * fpCa) >> 8) + halfH + int(ph * 12.0f)) % h;
            } else if (mode == 3) {
                const int dx = x - halfW;
                sx = (((dx * twistScale) >> 8) + halfW + twistShift) % w;
                sy = (y + (waveX[x] >> 1)) % h;
            } else {
                const int dx = x - halfW;
                const int r2 = (dx * dx + ((dy * dy) >> 2)) + 16;
                const int invR = 12288 / r2;
                sx = (((dx * invR) >> 4) + int(ph * 26.0f)) % w;
                sy = (((dy * invR) >> 4) + int(ph * 34.0f)) % h;
            }
            if (sx < 0) sx += w;
            if (sy < 0) sy += h;
            const auto* sLine = reinterpret_cast<const uint32_t*>(src.getLinePointer(sy));
            dLine[x] = sLine[sx];
        }
    }
    blitterOut_ = frame;
}

void TD3MOAudioProcessorEditor::reloadCustomBackground() {
    artSlides_.clear();
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i) {
        int dataSize = 0;
        if (const char* ptr = BinaryData::getNamedResource(BinaryData::namedResourceList[i], dataSize)) {
            auto img = juce::ImageFileFormat::loadFrom(ptr, static_cast<size_t>(dataSize));
            if (img.isValid()) artSlides_.push_back(img);
        }
    }
    auto cfgDir = juce::File::getSpecialLocation(juce::File::userHomeDirectory)
                      .getChildFile(".config/TD3MO_Synth");
    if (cfgDir.isDirectory()) {
        for (const auto& f : cfgDir.findChildFiles(juce::File::findFiles, false, "*.jpg;*.jpeg;*.png;*.gif")) {
            auto img = juce::ImageFileFormat::loadFrom(f);
            if (img.isValid()) artSlides_.push_back(img);
        }
    }
    if (!artSlides_.empty()) {
        artIndex_ = 0;
        customBgImage_ = artSlides_[0];
    }
    artCached_ = juce::Image();
    runAmigaBlitter();
}

void TD3MOAudioProcessorEditor::drawOscilloscope(juce::Graphics& g, juce::Rectangle<float> area) {
    const auto& th = kSkins[std::clamp(skinMode_, 0, 10)];
    g.setColour(juce::Colour(0xff070a08));
    g.fillRoundedRectangle(area, th.isAmigaBevel ? 2.0f : 6.0f);
    if (th.isAmigaBevel) {
        g.setColour(juce::Colour(0xff42454c));
        g.drawLine(area.getX(), area.getY(), area.getRight(), area.getY(), 2.0f);
        g.drawLine(area.getX(), area.getY(), area.getX(), area.getBottom(), 2.0f);
        g.setColour(juce::Colour(0xfff0f2f7));
        g.drawLine(area.getX(), area.getBottom(), area.getRight(), area.getBottom(), 2.0f);
        g.drawLine(area.getRight(), area.getY(), area.getRight(), area.getBottom(), 2.0f);
    } else {
        g.setColour(juce::Colour(th.scopeTrace));
        g.drawRoundedRectangle(area, 6.0f, 1.5f);
    }
    auto inner = area.reduced(6.0f);
    g.setColour(juce::Colour(th.scopeGrid));
    for (int gx = 1; gx < 8; ++gx) g.drawVerticalLine(int(inner.getX() + inner.getWidth() * (float(gx) / 8.0f)), inner.getY() + 14.0f, inner.getBottom() - 4.0f);
    for (int gy = 1; gy < 4; ++gy) g.drawHorizontalLine(int(inner.getY() + 14.0f + (inner.getHeight() - 18.0f) * (float(gy) / 4.0f)), inner.getX(), inner.getRight());
    g.setColour(juce::Colour(th.scopeTrace));
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText(juce::String(th.name) + " // CRT SCOPE", int(inner.getX() + 2), int(inner.getY()), int(inner.getWidth() - 4), 13, juce::Justification::centredLeft);
    const int wp = audioProcessor.scopeWritePos_.load(std::memory_order_relaxed);
    const int N = TD3MOAudioProcessor::kScopeSize;
    juce::Path wave;
    const float midY = inner.getY() + 14.0f + (inner.getHeight() - 18.0f) * 0.5f;
    const float ampY = (inner.getHeight() - 22.0f) * 0.46f;
    for (int i = 0; i < N; ++i) {
        const float s = std::clamp(audioProcessor.scopeBuffer_[size_t((wp - N + i) & (N - 1))], -1.25f, 1.25f);
        const float px = inner.getX() + (float(i) / float(N - 1)) * inner.getWidth();
        const float py = midY - s * ampY;
        if (i == 0) wave.startNewSubPath(px, py); else wave.lineTo(px, py);
    }
    const juce::Colour traceCol(th.scopeTrace);
    g.setColour(traceCol.withAlpha(0.28f));
    g.strokePath(wave, juce::PathStrokeType(4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(traceCol);
    g.strokePath(wave, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void TD3MOAudioProcessorEditor::drawWavetableScope(juce::Graphics& g, juce::Rectangle<float> area, int oscIndex) {
    const auto& th = kSkins[std::clamp(skinMode_, 0, 10)];
    g.setColour(juce::Colour(0xff0b0c10));
    g.fillRoundedRectangle(area, 4.0f);
    g.setColour(juce::Colour(th.scopeGrid));
    g.drawRoundedRectangle(area, 4.0f, 1.0f);

    auto inner = area.reduced(4.0f, 3.0f);
    const juce::Colour traceCol(th.scopeTrace);
    const bool is3D = (oscIndex == 4) ? wt4View3D_ : wtView3D_;
    const float activeMorph = (oscIndex == 4) ? audioProcessor.getOsc4MorphPos() : audioProcessor.getOsc3MorphPos();
    constexpr int kPts = 64;
    float pts[kPts];

    if (!is3D) {
        // === РЕЖИМ 2D: детальная форма текущего кадра + заливка ===
        g.setColour(juce::Colour(th.scopeGrid).withAlpha(0.55f));
        g.drawHorizontalLine(int(inner.getCentreY()), inner.getX(), inner.getRight());
        for (int gx = 1; gx < 4; ++gx)
            g.drawVerticalLine(int(inner.getX() + inner.getWidth() * (float(gx) / 4.0f)), inner.getY(), inner.getBottom());

        if (oscIndex == 4) audioProcessor.getOsc4FramePreview(activeMorph, pts, kPts); else audioProcessor.getOsc3FramePreview(activeMorph, pts, kPts);
        juce::Path wave, fillWave;
        const float midY = inner.getCentreY();
        const float ampY = inner.getHeight() * 0.44f;

        fillWave.startNewSubPath(inner.getX(), midY);
        for (int i = 0; i < kPts; ++i) {
            const float px = inner.getX() + (float(i) / float(kPts - 1)) * inner.getWidth();
            const float py = midY - std::clamp(pts[i], -1.1f, 1.1f) * ampY;
            if (i == 0) wave.startNewSubPath(px, py); else wave.lineTo(px, py);
            fillWave.lineTo(px, py);
        }
        fillWave.lineTo(inner.getRight(), midY);
        fillWave.closeSubPath();

        g.setColour(traceCol.withAlpha(0.18f));
        g.fillPath(fillWave);
        g.setColour(traceCol.withAlpha(0.32f));
        g.strokePath(wave, juce::PathStrokeType(3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(traceCol);
        g.strokePath(wave, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    } else {
        // === РЕЖИМ 3D: изометрический водопад из 12 слоёв + подсветка активного среза ===
        constexpr int kSlices = 12;
        const float skewX = inner.getWidth() * 0.20f;
        const float sliceW = inner.getWidth() - skewX;
        const float baseStartY = inner.getY() + inner.getHeight() * 0.34f;
        const float baseEndY   = inner.getY() + inner.getHeight() * 0.78f;
        const float ampY       = inner.getHeight() * 0.24f;

        int activeSlice = std::clamp(int(std::round(activeMorph * float(kSlices - 1))), 0, kSlices - 1);

        for (int s = 0; s < kSlices; ++s) {
            const float tSlice = float(s) / float(kSlices - 1);
            const bool isCurrent = (s == activeSlice);
            const float mPos = isCurrent ? activeMorph : tSlice;
            if (oscIndex == 4) audioProcessor.getOsc4FramePreview(mPos, pts, kPts); else audioProcessor.getOsc3FramePreview(mPos, pts, kPts);

            const float xOff = inner.getX() + (1.0f - tSlice) * skewX;
            const float yBase = baseStartY + tSlice * (baseEndY - baseStartY);

            juce::Path slicePath;
            for (int i = 0; i < kPts; ++i) {
                const float px = xOff + (float(i) / float(kPts - 1)) * sliceW;
                const float py = yBase - std::clamp(pts[i], -1.1f, 1.1f) * ampY;
                if (i == 0) slicePath.startNewSubPath(px, py); else slicePath.lineTo(px, py);
            }

            if (isCurrent) {
                g.setColour(traceCol.withAlpha(0.35f));
                g.strokePath(slicePath, juce::PathStrokeType(3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour(juce::Colour(0xffffffff));
                g.strokePath(slicePath, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            } else {
                const float alpha = 0.16f + 0.34f * tSlice;
                g.setColour(traceCol.withAlpha(alpha));
                g.strokePath(slicePath, juce::PathStrokeType(1.0f));
            }
        }
    }
}

void TD3MOAudioProcessorEditor::paint(juce::Graphics& g) {
    const float sx = float(getWidth()) / 1140.0f, sy = float(getHeight()) / 745.0f;
    g.addTransform(juce::AffineTransform::scale(sx, sy));
    const auto& th = kSkins[std::clamp(skinMode_, 0, 10)];
    g.fillAll(juce::Colour(th.bgMain));
    const int artW = 285;
    const auto wt4Area = juce::Rectangle<float>(10.0f, 10.0f, float(artW), 186.0f);
    const auto artArea = juce::Rectangle<float>(10.0f, 202.0f, float(artW), 243.0f);
    const auto wtArea = juce::Rectangle<float>(10.0f, 451.0f, float(artW), 198.0f);
    const auto scopeArea = juce::Rectangle<float>(10.0f, 655.0f, float(artW), 80.0f);
    g.setColour(juce::Colour(0xff0d0e10));
    g.fillRoundedRectangle(artArea, th.isAmigaBevel ? 2.0f : 6.0f);
    if (blitterOut_.isValid()) {
        g.saveState();
        juce::Path clipPath; clipPath.addRoundedRectangle(artArea.reduced(1.0f), th.isAmigaBevel ? 1.0f : 5.0f);
        g.reduceClipRegion(clipPath);
        g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
        g.drawImage(blitterOut_, artArea.reduced(1.0f), juce::RectanglePlacement::stretchToFit);
        g.restoreState();
    }
    g.setColour(juce::Colour(th.cardBorder));
    g.drawRoundedRectangle(artArea, th.isAmigaBevel ? 2.0f : 6.0f, 1.5f);
    // Рамка секции OSC 3 // SERUM WAVETABLE
    g.setColour(juce::Colour(th.cardBg));
    g.fillRoundedRectangle(wtArea, th.isAmigaBevel ? 2.0f : 6.0f);
    g.setColour(juce::Colour(th.cardBorder));
    g.drawRoundedRectangle(wtArea, th.isAmigaBevel ? 2.0f : 6.0f, 1.5f);
    g.setColour(juce::Colour(th.scopeTrace));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    // Верхний блок: OSC 4 // SERUM WAVETABLE B
    g.setColour(juce::Colour(th.cardBg));
    g.fillRoundedRectangle(wt4Area, th.isAmigaBevel ? 2.0f : 6.0f);
    g.setColour(juce::Colour(th.cardBorder));
    g.drawRoundedRectangle(wt4Area, th.isAmigaBevel ? 2.0f : 6.0f, 1.5f);
    g.setColour(juce::Colour(th.scopeTrace));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("OSC 4 // SERUM WAVETABLE B", 18, 13, 225, 14, juce::Justification::centredLeft);
    drawWavetableScope(g, juce::Rectangle<float>(16.0f, 52.0f, 273.0f, 54.0f), 4);

    // Нижний блок: OSC 3 // SERUM WAVETABLE A
    g.drawText("OSC 3 // SERUM WAVETABLE A", 18, 454, 225, 14, juce::Justification::centredLeft);
    drawWavetableScope(g, juce::Rectangle<float>(16.0f, 496.0f, 273.0f, 58.0f), 3);

    drawOscilloscope(g, scopeArea);
    const auto badgeArea = juce::Rectangle<float>(16.0f, 207.0f, 273.0f, 52.0f);
    g.setColour(juce::Colour(0xff0b0c10).withAlpha(0.84f));
    g.fillRoundedRectangle(badgeArea, th.isAmigaBevel ? 2.0f : 6.0f);
    g.setColour(juce::Colour(th.scopeTrace).withAlpha(0.85f));
    g.drawRoundedRectangle(badgeArea, th.isAmigaBevel ? 2.0f : 6.0f, 1.2f);
    g.setColour(juce::Colour(th.scopeTrace).withAlpha(0.45f));
    g.setFont(juce::FontOptions(23.0f, juce::Font::bold));
    g.drawText("Dream ACiD v5.0", 23, 209, 258, 28, juce::Justification::centred);
    g.setColour(juce::Colour(0xfffefefe));
    g.drawText("Dream ACiD v5.0", 22, 208, 258, 28, juce::Justification::centred);
    static const char* kFxNames[6] = { "PLASMA", "KALEIDO", "ROTOZOOM", "TWISTER", "TUNNEL", "STATIC" };
    g.setColour(juce::Colour(th.scopeTrace));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
g.drawText("for True sPACE tRAVELERS", 20, 231, 195, 14, juce::Justification::centredLeft);
g.setColour(juce::Colour(0xffd0d5dd));
g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
g.drawText("by sCRAM pROJECT (c) 2027", 20, 243, 195, 14, juce::Justification::centredLeft);
g.setColour(juce::Colour(0xff14161e));
g.fillRoundedRectangle(216.0f, 233.0f, 68.0f, 22.0f, 4.0f);
g.setColour(juce::Colour(0xfffcee09));
g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
juce::String fxTag = juce::String(kFxNames[fxMode_ % 6]);
if (artSlides_.size() > 1) fxTag += " " + juce::String(artIndex_ + 1) + "/" + juce::String(int(artSlides_.size()));
g.drawText(fxTag, 217, 234, 66, 20, juce::Justification::centred);
    const float ledX = 262.0f, ledY = 215.0f;
    g.setColour(juce::Colour(0xff999ba3));
    g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
    g.drawText("GATE", 252, 39, 34, 12, juce::Justification::centred);
    g.setColour(juce::Colour(0xff08090b));
    g.fillEllipse(ledX - 2.0f, ledY - 2.0f, 18.0f, 18.0f);
    const juce::Colour ledOff(0xff3a1408), ledOn(th.scopeTrace);
    g.setColour(ledOff.interpolatedWith(ledOn, ledBrightness_));
    g.fillEllipse(ledX, ledY, 14.0f, 14.0f);
    if (ledBrightness_ > 0.05f) { g.setColour(ledOn.withAlpha(ledBrightness_ * 0.60f)); g.fillEllipse(ledX - 5.0f, ledY - 5.0f, 24.0f, 24.0f); }
    const float rightX = float(artW + 20), rightW = float(1140 - artW - 30);
    const float fullY = 10.0f, fullH = 725.0f, vcoW = 376.0f;
    const float lfoX = rightX + vcoW + 6.0f, lfoW = rightW - vcoW - 6.0f;
    auto drawAmigaBevelCard = [&g](float x, float y, float w, float h) {
        g.setColour(juce::Colour(0xffa6a9b0)); g.fillRect(x, y, w, h);
        g.setColour(juce::Colour(0xfff2f4f8)); g.fillRect(x, y, w, 2.0f); g.fillRect(x, y, 2.0f, h);
        g.setColour(juce::Colour(0xff363940)); g.fillRect(x, y + h - 2.0f, w, 2.0f); g.fillRect(x + w - 2.0f, y, 2.0f, h);
    };
    if (th.isAmigaBevel) {
        drawAmigaBevelCard(rightX, 10.0f, rightW, 46.0f); drawAmigaBevelCard(rightX, 62.0f, rightW, 120.0f);
        drawAmigaBevelCard(rightX, 188.0f, rightW, 120.0f); drawAmigaBevelCard(rightX, 314.0f, vcoW, 92.0f);
        drawAmigaBevelCard(lfoX, 314.0f, lfoW, 92.0f); drawAmigaBevelCard(rightX, 412.0f, rightW, 84.0f);
        drawAmigaBevelCard(rightX, 502.0f, rightW, 233.0f);
    } else if (th.isRusFlag) {
        g.saveState(); juce::Path clip; clip.addRoundedRectangle(rightX, fullY, rightW, fullH, 8.0f); g.reduceClipRegion(clip);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff4f6fa), rightX, 10.0f, juce::Colour(0xffe2e7f0), rightX, 311.0f, false)); g.fillRect(rightX, 10.0f, rightW, 302.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff0044cc), rightX, 311.0f, juce::Colour(0xff002885), rightX, 499.0f, false)); g.fillRect(rightX, 311.0f, rightW, 189.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xffde2418), rightX, 499.0f, juce::Colour(0xff99130b), rightX, 735.0f, false)); g.fillRect(rightX, 499.0f, rightW, 237.0f);
        g.restoreState();
        g.setColour(juce::Colours::white.withAlpha(0.55f));
        g.fillRoundedRectangle(rightX + 4.0f, 12.0f, rightW - 8.0f, 44.0f, 6.0f); g.fillRoundedRectangle(rightX + 4.0f, 62.0f, rightW - 8.0f, 120.0f, 6.0f); g.fillRoundedRectangle(rightX + 4.0f, 188.0f, rightW - 8.0f, 120.0f, 6.0f);
        g.setColour(juce::Colour(0xff7d8594));
        g.drawRoundedRectangle(rightX + 4.0f, 12.0f, rightW - 8.0f, 44.0f, 6.0f, 1.3f); g.drawRoundedRectangle(rightX + 4.0f, 62.0f, rightW - 8.0f, 120.0f, 6.0f, 1.3f); g.drawRoundedRectangle(rightX + 4.0f, 188.0f, rightW - 8.0f, 120.0f, 6.0f, 1.3f);
        g.setColour(juce::Colour(0xff080b12).withAlpha(0.24f));
        g.fillRoundedRectangle(rightX + 4.0f, 314.0f, vcoW - 4.0f, 92.0f, 6.0f); g.fillRoundedRectangle(lfoX, 314.0f, lfoW - 4.0f, 92.0f, 6.0f);
        g.fillRoundedRectangle(rightX + 4.0f, 412.0f, rightW - 8.0f, 84.0f, 6.0f); g.fillRoundedRectangle(rightX + 4.0f, 502.0f, rightW - 8.0f, 231.0f, 6.0f);
        g.setColour(juce::Colours::white.withAlpha(0.65f));
        g.drawRoundedRectangle(rightX + 4.0f, 314.0f, vcoW - 4.0f, 92.0f, 6.0f, 1.1f); g.drawRoundedRectangle(lfoX, 314.0f, lfoW - 4.0f, 92.0f, 6.0f, 1.1f);
        g.drawRoundedRectangle(rightX + 4.0f, 412.0f, rightW - 8.0f, 84.0f, 6.0f, 1.1f); g.drawRoundedRectangle(rightX + 4.0f, 502.0f, rightW - 8.0f, 231.0f, 6.0f, 1.1f);
        g.setColour(juce::Colour(0xff7a8291)); g.drawRoundedRectangle(rightX, fullY, rightW, fullH, 8.0f, 2.0f);
    } else {
        g.setColour(juce::Colour(th.cardBg));
        g.fillRoundedRectangle(rightX, 10.0f, rightW, 46.0f, 6.0f); g.fillRoundedRectangle(rightX, 62.0f, rightW, 120.0f, 6.0f);
        g.fillRoundedRectangle(rightX, 188.0f, rightW, 120.0f, 6.0f); g.fillRoundedRectangle(rightX, 314.0f, vcoW, 92.0f, 6.0f);
        g.fillRoundedRectangle(lfoX, 314.0f, lfoW, 92.0f, 6.0f); g.fillRoundedRectangle(rightX, 412.0f, rightW, 84.0f, 6.0f);
        g.fillRoundedRectangle(rightX, 502.0f, rightW, 233.0f, 6.0f);
        g.setColour(juce::Colour(th.cardBorder));
        g.drawRoundedRectangle(rightX, 10.0f, rightW, 46.0f, 6.0f, 1.2f); g.drawRoundedRectangle(rightX, 62.0f, rightW, 120.0f, 6.0f, 1.2f);
        g.drawRoundedRectangle(rightX, 188.0f, rightW, 120.0f, 6.0f, 1.2f); g.drawRoundedRectangle(rightX, 314.0f, vcoW, 92.0f, 6.0f, 1.2f);
        g.drawRoundedRectangle(lfoX, 314.0f, lfoW, 92.0f, 6.0f, 1.2f); g.drawRoundedRectangle(rightX, 412.0f, rightW, 84.0f, 6.0f, 1.2f);
        g.drawRoundedRectangle(rightX, 502.0f, rightW, 233.0f, 6.0f, 1.2f);
    }
    g.setColour(juce::Colour(th.secTitle1)); g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("DUAL VCO // PSY-BASS", int(rightX + 10), 317, 160, 15, juce::Justification::centredLeft);
    g.drawText("LFO // MOD MATRIX", int(lfoX + 10), 317, 140, 15, juce::Justification::centredLeft);
    g.setColour(juce::Colour(th.secTitle2));
    g.drawText("BBD CHORUS", int(rightX + 10), 426, 96, 15, juce::Justification::centredLeft);
    g.drawText("TAPE DELAY", int(rightX + 10), 446, 96, 15, juce::Justification::centredLeft);
    g.drawText("FDN REVERB", int(rightX + 10), 466, 96, 15, juce::Justification::centredLeft);
    const float lfoLedX = lfoX + 146.0f, lfoLedY = 319.0f;
    g.setColour(juce::Colour(0xff0b0c0e)); g.fillEllipse(lfoLedX - 1.5f, lfoLedY - 1.5f, 13.0f, 13.0f);
    const juce::Colour lfoOff(0xff0b2e3a), lfoOn(th.scopeTrace);
    g.setColour(lfoOff.interpolatedWith(lfoOn, lfoLedBrightness_)); g.fillEllipse(lfoLedX, lfoLedY, 10.0f, 10.0f);
    g.setColour(juce::Colour(th.cardBorder)); g.drawRect(juce::Rectangle<int>(0, 0, 1140, 745).reduced(1), 2);
    busyPainting_ = false;
}
void TD3MOAudioProcessorEditor::resized() {
const float sx = float(getWidth()) / 1140.0f;
const float sy = float(getHeight()) / 745.0f;
const int artW = 285;
const int consoleX = artW + 28;
const int consoleW = 1140 - consoleX - 18;
// Header Presets, SAVE/DEL, Scale, MUTATE (25%), RND, DUP, Transpose, CLEAR, ABOUT
prevPresetBtn_.setBounds(consoleX, 21, 22, 26);
    presetBox_.setBounds(consoleX + 23, 21, 160, 26);
    nextPresetBtn_.setBounds(consoleX + 184, 21, 22, 26);
    savePresetBtn_.setBounds(consoleX + 209, 21, 44, 26);
    delPresetBtn_.setBounds(consoleX + 255, 21, 30, 26);
    scaleBox_.setBounds(consoleX + 288, 21, 78, 26);
    mutateBtn_.setBounds(consoleX + 369, 21, 52, 26);
    rndSeqBtn_.setBounds(consoleX + 423, 21, 52, 26);
    rndAllBtn_.setBounds(consoleX + 477, 21, 52, 26);
    dup16Btn_.setBounds(consoleX + 531, 21, 44, 26);
    transposeLabel_.setBounds(0, 0, 0, 0);
    transposeSlider_.setBounds(consoleX + 577, 21, 80, 26);
    clearSeqBtn_.setBounds(consoleX + 659, 21, 40, 26);
    skinBox_.setBounds(consoleX + 701, 21, 74, 26);
    aboutBtn_.setBounds(consoleX + 777, 21, 40, 26);
const int topRowY = 68;
const int botRowY = 194;
const int knobW = 86;
const int knobH = 88;
const int labelH = 16;
// Row 1: 2 Switches + 7 main knobs (CUTOFF, RESONANCE, ENV MOD, NORM DECAY, ACC DECAY, ACCENT, ACC RES)
const int switchW = 82;
const int colStep = consoleW / 8;
auto colX = [consoleX, colStep](int col, int itemW) {
return consoleX + col * colStep + (colStep - itemW) / 2;
};
waveformLabel_.setBounds(colX(0, switchW), topRowY + 2, switchW, labelH);
waveformSwitch_.setBounds(colX(0, switchW), topRowY + 20, switchW, 28);
subOctaveLabel_.setBounds(colX(0, switchW), topRowY + 56, switchW, labelH);
subOctaveSwitch_.setBounds(colX(0, switchW), topRowY + 74, switchW, 28);
for (size_t i = 0; i < 7 && i < knobs_.size(); ++i) {
const int x = colX(int(i) + 1, knobW);
knobs_[i].label->setBounds(x, topRowY + 2, knobW, labelH);
knobs_[i].slider->setBounds(x, topRowY + 18, knobW, knobH);
knobs_[i].slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 15);
}
fmEnvLabel_.setBounds(colX(0, switchW), botRowY + 28, switchW, labelH);
fmEnvSwitch_.setBounds(colX(0, switchW), botRowY + 46, switchW, 28);
for (size_t i = 7; i < 14 && i < knobs_.size(); ++i) {
const int x = colX(int(i - 7) + 1, knobW);
knobs_[i].label->setBounds(x, botRowY + 2, knobW, labelH);
knobs_[i].slider->setBounds(x, botRowY + 18, knobW, knobH);
knobs_[i].slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 15);
}
const int osc2Y = 318;
osc2WaveLabel_.setBounds(consoleX + 2, osc2Y + 24, 82, 14);
osc2WaveBox_.setBounds(consoleX + 2, osc2Y + 40, 82, 24);
const int osc2StartX = consoleX + 88;
const int osc2StepX = 70;
for (size_t i = 14; i < 18 && i < knobs_.size(); ++i) {
const int idx = int(i - 14);
const int x = osc2StartX + idx * osc2StepX;
knobs_[i].label->setBounds(x, osc2Y + 14, 68, 13);
knobs_[i].slider->setBounds(x, osc2Y + 27, 68, 58);
}
// Row 3 Right: LFO + 3-Slot Mod Matrix (knobs 18..21)
const int lfoBaseX = consoleX + 382;
lfoWaveBox_.setBounds(lfoBaseX, osc2Y + 18, 76, 21);
lfoSyncBox_.setBounds(lfoBaseX, osc2Y + 42, 76, 21);
lfoRetrigLabel_.setBounds(lfoBaseX, osc2Y + 65, 42, 16);
lfoRetrigSwitch_.setBounds(lfoBaseX + 42, osc2Y + 64, 38, 18);
knobs_[18].label->setBounds(lfoBaseX + 80, osc2Y + 14, 68, 13);
knobs_[18].slider->setBounds(lfoBaseX + 80, osc2Y + 27, 68, 58);
const int slotStartX = lfoBaseX + 154;
const int slotW = 94;
for (size_t s = 0; s < 3; ++s) {
const int sxPos = slotStartX + int(s) * (slotW + 4);
modDestBoxes_[s].setBounds(sxPos, osc2Y + 4, slotW, 20);
knobs_[19 + s].label->setBounds(sxPos, osc2Y + 25, slotW, 12);
knobs_[19 + s].slider->setBounds(sxPos + 13, osc2Y + 36, 68, 50);
}
// Row 4: Stereo BBD Chorus & Tape Delay (y = 416, knobs 22..25 + delayTimeBox_)
const int fxY = 418;
knobs_[22].label->setBounds(colX(1, knobW), fxY + 2, knobW, 13);
knobs_[22].slider->setBounds(colX(1, knobW), fxY + 15, knobW, 62);
knobs_[23].label->setBounds(colX(2, knobW), fxY + 2, knobW, 13);
knobs_[23].slider->setBounds(colX(2, knobW), fxY + 15, knobW, 62);
knobs_[24].label->setBounds(colX(3, knobW), fxY + 2, knobW, 13);
knobs_[24].slider->setBounds(colX(3, knobW), fxY + 15, knobW, 62);
delayTimeLabel_.setBounds(colX(4, 92), fxY + 18, 92, 14);
delayTimeBox_.setBounds(colX(4, 92), fxY + 36, 92, 24);
knobs_[25].label->setBounds(colX(5, knobW), fxY + 2, knobW, 13);
knobs_[25].slider->setBounds(colX(5, knobW), fxY + 15, knobW, 62);
knobs_[26].label->setBounds(colX(6, knobW), fxY + 2, knobW, 13);
knobs_[26].slider->setBounds(colX(6, knobW), fxY + 15, knobW, 62);
knobs_[27].label->setBounds(colX(7, knobW), fxY + 2, knobW, 13);
knobs_[27].slider->setBounds(colX(7, knobW), fxY + 15, knobW, 62);
const int seqTopY = 510;
runStopBtn_.setBounds(consoleX, seqTopY, 74, 24);
hostSyncBtn_.setBounds(consoleX + 77, seqTopY, 68, 24);
bpmSlider_.setBounds(consoleX + 148, seqTopY, 66, 24);
rootBox_.setBounds(consoleX + 217, seqTopY, 50, 24);
gateSlider_.setBounds(consoleX + 270, seqTopY, 44, 24);
lengthBar_.setBounds(consoleX + 317, seqTopY, 84, 24);
for (size_t pIdx = 0; pIdx < 4; ++pIdx) {
    pageBtns_[pIdx].setBounds(consoleX + 404 + int(pIdx) * 31, seqTopY, 29, 24);
}
skipOddBtn_.setBounds(consoleX + 531, seqTopY, 31, 24);
skipAllBtn_.setBounds(consoleX + 562, seqTopY, 30, 24);
skipEvenBtn_.setBounds(consoleX + 592, seqTopY, 34, 24);
followBtn_.setBounds(consoleX + 630, seqTopY, 52, 24);
midiOutBtn_.setBounds(consoleX + 685, seqTopY, 58, 24);
midiDragBtn_.setBounds(consoleX + 746, seqTopY, consoleW - 746, 24);
// 16 Visible Step Columns
const int colW = consoleW / 16;
for (size_t col = 0; col < 16; ++col) {
const int cx = consoleX + int(col) * colW + 2;
const int cw = colW - 4;
auto& ui = stepCols_[col];
ui.indexLabel.setBounds(cx, 542, cw, 16);
ui.noteBtn.setBounds(cx, 560, cw, 24);
ui.octBtn.setBounds(cx, 588, cw, 22);
ui.gateBtn.setBounds(cx, 616, cw, 34);
ui.accBtn.setBounds(cx, 654, cw, 34);
ui.slideBtn.setBounds(cx, 692, cw, 34);
}
// Left Column OSC 3 Wavetable Section (x = 10..295, y = 451..649)
wtModeBtn_.setBounds(252, 453, 36, 16);
loadWtBtn_.setBounds(16, 471, 84, 21);
wtFileLabel_.setBounds(104, 471, 184, 21);
if (knobs_.size() >= 32) for (size_t k = 0; k < 4; ++k) {
    const int kx = 16 + int(k) * 69;
    knobs_[28 + k].label->setBounds(kx, 558, 66, 12);
    knobs_[28 + k].slider->setBounds(kx, 570, 66, 74);
}
// Верхний блок OSC 4 Wavetable B (y = 10..196)
wt4ModeBtn_.setBounds(252, 12, 36, 16);
loadWt4Btn_.setBounds(16, 29, 84, 20);
wt4FileLabel_.setBounds(104, 29, 184, 20);
if (knobs_.size() >= 36) for (size_t k = 0; k < 4; ++k) {
    const int kx = 16 + int(k) * 69;
    knobs_[32 + k].label->setBounds(kx, 109, 66, 12);
    knobs_[32 + k].slider->setBounds(kx, 121, 66, 70);
}
for (int i = 0; i < getNumChildComponents(); ++i) {
if (auto* c = getChildComponent(i)) {
c->setTransform(juce::AffineTransform());
if (c == resizerCorner_.get()) {
c->setBounds(getWidth() - 18, getHeight() - 18, 18, 18);
c->toFront(false);
} else {
const auto b = c->getBounds();
c->setBounds(juce::roundToInt(b.getX() * sx),
juce::roundToInt(b.getY() * sy),
std::max(1, juce::roundToInt(b.getWidth() * sx)),
std::max(1, juce::roundToInt(b.getHeight() * sy)));
}
}
}
}
void TD3MOAudioProcessorEditor::addKnob(const juce::String& paramID, const juce::String& title, bool isAccentColor) {
    KnobControl kc;
    kc.slider = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag,
                                                juce::Slider::TextBoxBelow);
    kc.slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 15);
    kc.slider->getProperties().set("isAccent", isAccentColor);
    addAndMakeVisible(*kc.slider);

    kc.label = std::make_unique<juce::Label>();
    kc.label->setText(title, juce::dontSendNotification);
    kc.label->setJustificationType(juce::Justification::centred);
    kc.label->setFont(juce::FontOptions(10.2f, juce::Font::bold));
    const bool isOnWhite = (knobs_.size() < 14);
    if (isOnWhite)
        kc.label->setColour(juce::Label::textColourId, isAccentColor ? juce::Colour(0xffbd2600) : juce::Colour(0xff0d1117));
    else
        kc.label->setColour(juce::Label::textColourId, isAccentColor ? juce::Colour(0xffffa040) : juce::Colour(0xffffffff));
    addAndMakeVisible(*kc.label);

    kc.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, paramID, *kc.slider);

    knobs_.push_back(std::move(kc));
}

void TD3MOAudioProcessorEditor::applySkinColors() {
    const auto& th = kSkins[std::clamp(skinMode_, 0, 10)];
    for (size_t i = 0; i < knobs_.size(); ++i) {
        const bool isAccent = knobs_[i].slider->getProperties().getWithDefault("isAccent", false);
        if (th.isRusFlag && i >= 14) {
            knobs_[i].slider->setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff14161b));
            knobs_[i].slider->setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xfff2f4f8));
            knobs_[i].slider->setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff3d4350));
            knobs_[i].label->setColour(juce::Label::textColourId, isAccent ? juce::Colour(0xffffd166) : juce::Colours::white);
        } else {
            knobs_[i].slider->setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(th.boxBg));
            knobs_[i].slider->setColour(juce::Slider::textBoxTextColourId, juce::Colour(th.boxText));
            knobs_[i].slider->setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(th.boxOutline));
            knobs_[i].label->setColour(juce::Label::textColourId, juce::Colour(isAccent ? th.labelAccent : th.labelNormal));
        }
        for (int c = 0; c < knobs_[i].slider->getNumChildComponents(); ++c) {
            if (auto* lbl = dynamic_cast<juce::Label*>(knobs_[i].slider->getChildComponent(c))) {
                lbl->setColour(juce::Label::backgroundColourId, knobs_[i].slider->findColour(juce::Slider::textBoxBackgroundColourId));
                lbl->setColour(juce::Label::textColourId, knobs_[i].slider->findColour(juce::Slider::textBoxTextColourId));
                lbl->setColour(juce::Label::outlineColourId, knobs_[i].slider->findColour(juce::Slider::textBoxOutlineColourId));
            }
        }
    }
    const juce::Colour swCol(th.labelNormal);
    waveformLabel_.setColour(juce::Label::textColourId, swCol);
    subOctaveLabel_.setColour(juce::Label::textColourId, swCol);
    fmEnvLabel_.setColour(juce::Label::textColourId, swCol);
    lfoRetrigLabel_.setColour(juce::Label::textColourId, th.isRusFlag ? juce::Colours::white : swCol);
    osc2WaveLabel_.setColour(juce::Label::textColourId, juce::Colour(th.secTitle1));
    delayTimeLabel_.setColour(juce::Label::textColourId, juce::Colour(th.secTitle2));

    const juce::Colour trBg(th.boxBg), trTxt(th.boxText), trOut(th.boxOutline);
    transposeSlider_.setColour(juce::Slider::textBoxBackgroundColourId, trBg);
    transposeSlider_.setColour(juce::Slider::textBoxTextColourId, trTxt);
    transposeSlider_.setColour(juce::Slider::textBoxOutlineColourId, trOut);
    transposeSlider_.setColour(juce::Slider::backgroundColourId, juce::Colour(th.cardBorder));
    transposeSlider_.setColour(juce::Slider::trackColourId, juce::Colour(th.scopeTrace));
    for (int c = 0; c < transposeSlider_.getNumChildComponents(); ++c) {
        if (auto* lbl = dynamic_cast<juce::Label*>(transposeSlider_.getChildComponent(c))) {
            lbl->setColour(juce::Label::backgroundColourId, trBg);
            lbl->setColour(juce::Label::textColourId, trTxt);
            lbl->setColour(juce::Label::outlineColourId, trOut);
        }
    }
}

void TD3MOAudioProcessorEditor::updateSkipButtons() {
    int mode = 1;
    if (auto* p = audioProcessor.apvts.getRawParameterValue("stepSkipMode"))
        mode = int(p->load());
    skipOddBtn_.setColour(juce::TextButton::buttonColourId,  mode == 0 ? juce::Colour(0xffe63946) : juce::Colour(0xff23262f));
    skipAllBtn_.setColour(juce::TextButton::buttonColourId,  mode == 1 ? juce::Colour(0xff2a9d8f) : juce::Colour(0xff23262f));
    skipEvenBtn_.setColour(juce::TextButton::buttonColourId, mode == 2 ? juce::Colour(0xffe63946) : juce::Colour(0xff23262f));
    skipOddBtn_.setColour(juce::TextButton::textColourOffId,  juce::Colours::white);
    skipAllBtn_.setColour(juce::TextButton::textColourOffId,  juce::Colours::white);
    skipEvenBtn_.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
}

void TD3MOAudioProcessorEditor::refreshStepColumns() {
static const char* kNoteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
const int patLen = audioProcessor.getPatternLength();
const int activeStep = audioProcessor.getCurrentStep();
for (size_t col = 0; col < 16; ++col) {
const int stepIdx = currentPage_ * 16 + int(col);
const auto s = audioProcessor.getStep(stepIdx);
auto& ui = stepCols_[col];
const bool inRange = (stepIdx < patLen);
const bool isPlayingStep = (stepIdx == activeStep);
ui.indexLabel.setText(juce::String(stepIdx + 1), juce::dontSendNotification);
if (isPlayingStep) {
ui.indexLabel.setColour(juce::Label::textColourId, juce::Colour(0xffff5500));
} else {
ui.indexLabel.setColour(juce::Label::textColourId, inRange ? juce::Colour(0xffe0e0e0) : juce::Colour(0xff555862));
}
ui.noteBtn.setButtonText(kNoteNames[std::clamp(s.note, 0, 11)]);
ui.octBtn.setButtonText(s.octave == 1 ? "+1" : (s.octave == -1 ? "-1" : "0"));
ui.gateBtn.setToggleState(s.gate, juce::dontSendNotification);
ui.accBtn.setToggleState(s.accent, juce::dontSendNotification);
ui.slideBtn.setToggleState(s.slide, juce::dontSendNotification);
const float alpha = inRange ? 1.0f : 0.35f;
ui.noteBtn.setAlpha(alpha);
ui.octBtn.setAlpha(alpha);
ui.gateBtn.setAlpha(alpha);
ui.accBtn.setAlpha(alpha);
ui.slideBtn.setAlpha(alpha);
}
lengthBar_.repaint();
}
void TD3MOAudioProcessorEditor::timerCallback() {
    if (audioProcessor.stateNeedsUiSync_.exchange(false, std::memory_order_acq_rel)) {
        refreshPresetList();
        syncSequencerControlsFromProcessor();
        updateSkipButtons();
        refreshStepColumns();
        wtFileLabel_.setText("WT: " + audioProcessor.getLoadedWtName(), juce::dontSendNotification);
        wt4FileLabel_.setText("WT: " + audioProcessor.getLoadedWt4Name(), juce::dontSendNotification);
        repaint();
    }
if (!isVisible() || !isShowing() || getPeer() == nullptr) return;
const int curTr = audioProcessor.realtimeTranspose_.load();
if (!transposeSlider_.isMouseButtonDown() && juce::roundToInt(transposeSlider_.getValue()) != curTr) {
transposeSlider_.setValue(double(curTr), juce::dontSendNotification);
}
const bool gateActive = audioProcessor.isGateActive();
const bool accentActive = audioProcessor.isAccentActive();
const float target = gateActive ? (accentActive ? 1.0f : 0.45f) : 0.0f;
ledBrightness_ += (target - ledBrightness_) * 0.35f;
const float rawLfo = audioProcessor.getLfoOutput();
lfoLedBrightness_ = std::clamp((rawLfo + 1.0f) * 0.5f, 0.0f, 1.0f);
if (artSlides_.size() > 1 && ++artSlideTicks_ >= 360) {
nextArtSlide();
}
if ((fxMode_ % 6) != 5) {
amigaPhase_ += 0.085f;
if (amigaPhase_ > 6283.185f) amigaPhase_ -= 6283.185f;
const float targetEnergy = std::clamp(ledBrightness_ * 1.45f + std::abs(rawLfo) * 0.75f, 0.0f, 2.2f);
const float coeff = (targetEnergy > morphEnergy_) ? 0.45f : 0.12f;
morphEnergy_ += (targetEnergy - morphEnergy_) * coeff;
runAmigaBlitter();
}
runStopBtn_.setToggleState(audioProcessor.isSeqRunning(), juce::dontSendNotification);
const int curStep = audioProcessor.getCurrentStep();
if (curStep != lastHighlightedStep_) {
lastHighlightedStep_ = curStep;
if (curStep >= 0 && followBtn_.getToggleState()) {
const int targetPage = curStep / 16;
if (targetPage != currentPage_ && targetPage < 4) {
currentPage_ = targetPage;
pageBtns_[size_t(currentPage_)].setToggleState(true, juce::dontSendNotification);
}
}
refreshStepColumns();
}
const float sx = float(getWidth()) / 1140.0f;
const float sy = float(getHeight()) / 745.0f;
repaint(0, 0, int(std::ceil(305.0f * sx)), int(std::ceil(745.0f * sy)));
}
