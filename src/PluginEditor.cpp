#include "BinaryData.h"
#include "PluginEditor.h"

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
                                     "OSC1 PITCH", "OSC2 PITCH", "OSC2 MIX", "RING 2->1", "OVERDRIVE", "VOLUME"};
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
    waveformLabel_.setColour(juce::Label::textColourId, juce::Colour(0xff0d1117));
    subOctaveLabel_.setColour(juce::Label::textColourId, juce::Colour(0xff0d1117));
    fmEnvLabel_.setColour(juce::Label::textColourId, juce::Colour(0xff0d1117));

    refreshPresetList();
    presetBox_.onChange = [this] {
        const int idx = presetBox_.getSelectedId() - 1;
        if (idx >= 0) {
            audioProcessor.loadFactoryPreset(idx);
            syncSequencerControlsFromProcessor();
            refreshStepColumns();
            delPresetBtn_.setEnabled(audioProcessor.isUserPreset(idx));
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
    };

    styleActionBtn(rndSeqBtn_, juce::Colour(0xff2c303a));
    rndSeqBtn_.onClick = [this] {
        audioProcessor.randomizeSequence();
        refreshStepColumns();
    };

    styleActionBtn(rndAllBtn_, juce::Colour(0xffc94200));
    rndAllBtn_.onClick = [this] {
        audioProcessor.randomizeAll();
        refreshStepColumns();
    };

    styleActionBtn(dup16Btn_, juce::Colour(0xff2b4c5e));
    dup16Btn_.onClick = [this] {
audioProcessor.duplicateFirst16ToAll();
refreshStepColumns();
};
styleActionBtn(clearSeqBtn_, juce::Colour(0xff262830));
clearSeqBtn_.onClick = [this] {
audioProcessor.clearSequence();
refreshStepColumns();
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
skinBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff262932));
    skinBtn_.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    skinBtn_.onClick = [this] {
        tricolorSkin_ = !tricolorSkin_;
        skinBtn_.setButtonText(tricolorSkin_ ? "RUS" : "DARK");
        skinBtn_.setColour(juce::TextButton::buttonColourId,
                           tricolorSkin_ ? juce::Colour(0xff0039a6) : juce::Colour(0xff262932));
        applySkinColors();
        repaint();
    };
    addAndMakeVisible(skinBtn_);
    addAndMakeVisible(aboutBtn_);
aboutBtn_.onClick = [this] {
auto title = juce::String(juce::CharPointer_UTF8("Dream ACiD v4.0  //  sCRAM pROJECT"));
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
};
addAndMakeVisible(ui.noteBtn);
ui.octBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff24262d));
ui.octBtn.onClick = [this, col] {
const int stepIdx = currentPage_ * 16 + int(col);
auto s = audioProcessor.getStep(stepIdx);
s.octave = (s.octave == 0) ? 1 : ((s.octave == 1) ? -1 : 0);
audioProcessor.setStep(stepIdx, s);
refreshStepColumns();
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
setResizable(false, false);
constrainer_.setMinimumSize(800, 450);
constrainer_.setMaximumSize(2200, 1400);
resizerCorner_ = std::make_unique<juce::ResizableCornerComponent>(this, &constrainer_);
addAndMakeVisible(*resizerCorner_);
setSize(1140, 745);
startTimerHz(15);
}
TD3MOAudioProcessorEditor::~TD3MOAudioProcessorEditor() {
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
    presetBox_.addItemList(audioProcessor.getPresetNames(), 1);
    const int cur = audioProcessor.getCurrentProgram();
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
    const float sx = float(getWidth()) / 1140.0f;
    const float sy = float(getHeight()) / 745.0f;
    const float bx = float(e.x) / sx;
    const float by = float(e.y) / sy;

    if (bx >= 16.0f && bx <= 250.0f && by >= 15.0f && by <= 67.0f) {
        amigaFxEnabled_ = !amigaFxEnabled_;
        repaint();
    }
}

void TD3MOAudioProcessorEditor::runAmigaBlitter() {
    constexpr int w = 142;
    constexpr int h = 360;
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

    if (!amigaFxEnabled_) {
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

    const float ph = amigaPhase_;
    const float invW = 1.0f / float(w);

    for (int y = 0; y < h; ++y) {
        const float yf = float(y);
        const float srcYf = std::clamp(yf + fastSin(yf * 0.011f + ph * 0.52f) * 14.0f
                                          + fastSin(yf * 0.021f - ph * 0.37f) * 6.5f,
                                       0.0f, float(h - 2));
        const int sy0 = int(srcYf);
        const uint32_t wy = uint32_t((srcYf - float(sy0)) * 256.0f);
        const uint32_t iwy = 256u - wy;

        const float rowShift = fastSin(yf * 0.015f + ph * 0.61f) * 12.0f
                             + fastSin(yf * 0.029f - ph * 0.43f) * 5.5f;
        const float horizExpand = fastSin(yf * 0.013f - ph * 0.48f) * 17.0f
                                + fastSin(ph * 0.35f) * 9.0f;

        const auto* sLine0 = reinterpret_cast<const uint32_t*>(src.getLinePointer(sy0));
        const auto* sLine1 = reinterpret_cast<const uint32_t*>(src.getLinePointer(sy0 + 1));
        auto* dLine = reinterpret_cast<uint32_t*>(dst.getLinePointer(y));

        for (int x = 0; x < w; ++x) {
            const float xf = float(x);
            const float normX = xf * invW;
            const float srcXf = xf + rowShift
                              + fastSin(normX * 3.1415926f) * horizExpand
                              + fastSin(normX * 6.2831853f + ph * 0.55f) * 7.0f;

            const int shiftInt = int(std::floor(srcXf));
            const uint32_t wx = uint32_t((srcXf - float(shiftInt)) * 256.0f);
            const uint32_t iwx = 256u - wx;

            int x0 = shiftInt;
            if (x0 < 0) x0 = -x0; else if (x0 >= w) x0 = 2 * w - 2 - x0;
            x0 = std::clamp(x0, 0, w - 2);
            const int x1 = x0 + 1;

            const uint32_t c00 = sLine0[x0];
            const uint32_t c10 = sLine0[x1];
            const uint32_t c01 = sLine1[x0];
            const uint32_t c11 = sLine1[x1];

            uint32_t r0 = (((c00 >> 16) & 0xFFu) * iwx + ((c10 >> 16) & 0xFFu) * wx) >> 8;
            uint32_t r1 = (((c01 >> 16) & 0xFFu) * iwx + ((c11 >> 16) & 0xFFu) * wx) >> 8;
            uint32_t r  = (r0 * iwy + r1 * wy) >> 8;

            uint32_t g0 = (((c00 >> 8) & 0xFFu) * iwx + ((c10 >> 8) & 0xFFu) * wx) >> 8;
            uint32_t g1 = (((c01 >> 8) & 0xFFu) * iwx + ((c11 >> 8) & 0xFFu) * wx) >> 8;
            uint32_t g  = (g0 * iwy + g1 * wy) >> 8;

            uint32_t b0 = ((c00 & 0xFFu) * iwx + (c10 & 0xFFu) * wx) >> 8;
            uint32_t b1 = ((c01 & 0xFFu) * iwx + (c11 & 0xFFu) * wx) >> 8;
            uint32_t b  = (b0 * iwy + b1 * wy) >> 8;

            dLine[x] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
    }
    blitterOut_ = frame;
}

void TD3MOAudioProcessorEditor::reloadCustomBackground() {
    auto cfgDir = juce::File::getSpecialLocation(juce::File::userHomeDirectory)
                      .getChildFile(".config/TD3MO_Synth");
    for (const auto* name : { "background.png", "background.jpg", "background.jpeg", "background.webp" }) {
        auto f = cfgDir.getChildFile(name);
        if (f.existsAsFile()) {
            auto loaded = juce::ImageFileFormat::loadFrom(f);
            if (loaded.isValid()) {
                customBgImage_ = loaded;
                artCached_ = juce::Image();
                runAmigaBlitter();
                return;
            }
        }
    }
    if (BinaryData::LSD_jpgSize > 0) {
        customBgImage_ = juce::ImageFileFormat::loadFrom(BinaryData::LSD_jpg, BinaryData::LSD_jpgSize);
    }
    artCached_ = juce::Image();
    runAmigaBlitter();
}

void TD3MOAudioProcessorEditor::paint(juce::Graphics& g) {
    const float sx = float(getWidth()) / 1140.0f;
    const float sy = float(getHeight()) / 745.0f;
    g.addTransform(juce::AffineTransform::scale(sx, sy));

    g.fillAll(juce::Colour(0xff141518));

    const int artW = 285;
    const auto artArea = juce::Rectangle<float>(10.0f, 10.0f, float(artW), 725.0f);

    g.setColour(juce::Colour(0xff0d0e10));
    g.fillRoundedRectangle(artArea, 6.0f);

    if (blitterOut_.isValid()) {
        g.saveState();
        juce::Path clipPath;
        clipPath.addRoundedRectangle(artArea.reduced(1.0f), 5.0f);
        g.reduceClipRegion(clipPath);
        g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
        g.drawImage(blitterOut_, artArea.reduced(1.0f), juce::RectanglePlacement::stretchToFit);

        juce::ColourGradient botVig(juce::Colours::transparentBlack, 0.0f, 680.0f,
                                    juce::Colours::black.withAlpha(0.55f), 0.0f, 735.0f, false);
        g.setGradientFill(botVig);
        g.fillRect(artArea.getX(), 680.0f, artArea.getWidth(), 55.0f);
        g.restoreState();
    }

    g.setColour(juce::Colour(0xffff5500));
    g.drawRoundedRectangle(artArea, 6.0f, 1.5f);

    const auto badgeArea = juce::Rectangle<float>(16.0f, 15.0f, 273.0f, 52.0f);
    g.setColour(juce::Colour(0xff0b0c10).withAlpha(0.84f));
    g.fillRoundedRectangle(badgeArea, 6.0f);
    g.setColour(juce::Colour(0xffff5500).withAlpha(0.85f));
    g.drawRoundedRectangle(badgeArea, 6.0f, 1.2f);

    g.setColour(juce::Colour(0xffff5500).withAlpha(0.45f));
    g.setFont(juce::FontOptions(23.0f, juce::Font::bold));
    g.drawText("Dream ACiD v4.0", 23, 17, 258, 28, juce::Justification::centred);

    g.setColour(juce::Colour(0xfffefefe));
    g.drawText("Dream ACiD v4.0", 22, 16, 258, 28, juce::Justification::centred);

    g.setColour(juce::Colour(0xffffb703));
    g.setFont(juce::FontOptions(10.2f, juce::Font::bold));
    g.drawText("for True sPACE tRAVELERS", 18, 39, 269, 14, juce::Justification::centred);

    g.setColour(juce::Colour(0xffd0d5dd));
    g.setFont(juce::FontOptions(9.8f, juce::Font::bold));
    g.drawText("by sCRAM pROJECT (c) 2027", 18, 51, 269, 14, juce::Justification::centred);

    const float ledX = 262.0f;
    const float ledY = 23.0f;
    g.setColour(juce::Colour(0xff999ba3));
    g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
    g.drawText("GATE", 252, 39, 34, 12, juce::Justification::centred);

    g.setColour(juce::Colour(0xff08090b));
    g.fillEllipse(ledX - 2.0f, ledY - 2.0f, 18.0f, 18.0f);

    const juce::Colour ledOff(0xff3a1408);
    const juce::Colour ledOn(0xffff3b00);
    g.setColour(ledOff.interpolatedWith(ledOn, ledBrightness_));
    g.fillEllipse(ledX, ledY, 14.0f, 14.0f);

    if (ledBrightness_ > 0.05f) {
        g.setColour(ledOn.withAlpha(ledBrightness_ * 0.60f));
        g.fillEllipse(ledX - 5.0f, ledY - 5.0f, 24.0f, 24.0f);
    }

    const float rightX = float(artW + 20);
    const float rightW = float(1140 - artW - 30);
    const float fullY = 10.0f;
    const float fullH = 725.0f;
    const float vcoW = 376.0f;
    const float lfoX = rightX + vcoW + 6.0f;
    const float lfoW = rightW - vcoW - 6.0f;

    if (tricolorSkin_) {
        g.saveState();
        juce::Path clip;
        clip.addRoundedRectangle(rightX, fullY, rightW, fullH, 8.0f);
        g.reduceClipRegion(clip);

        // Top band: Soft pearl-white (easy on eyes, super readable)
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff4f6fa), rightX, 10.0f,
                                               juce::Colour(0xffe2e7f0), rightX, 311.0f, false));
        g.fillRect(rightX, 10.0f, rightW, 302.0f);

        // Middle band: Deep Russian Blue
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff0044cc), rightX, 311.0f,
                                               juce::Colour(0xff002885), rightX, 499.0f, false));
        g.fillRect(rightX, 311.0f, rightW, 189.0f);

        // Bottom band: Deep Russian Red
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xffde2418), rightX, 499.0f,
                                               juce::Colour(0xff99130b), rightX, 735.0f, false));
        g.fillRect(rightX, 499.0f, rightW, 237.0f);
        g.restoreState();

        // White band cards + dark-grey dividers
        g.setColour(juce::Colours::white.withAlpha(0.55f));
        g.fillRoundedRectangle(rightX + 4.0f, 12.0f, rightW - 8.0f, 44.0f, 6.0f);
        g.fillRoundedRectangle(rightX + 4.0f, 62.0f, rightW - 8.0f, 120.0f, 6.0f);
        g.fillRoundedRectangle(rightX + 4.0f, 188.0f, rightW - 8.0f, 120.0f, 6.0f);

        g.setColour(juce::Colour(0xff7d8594));
        g.drawRoundedRectangle(rightX + 4.0f, 12.0f, rightW - 8.0f, 44.0f, 6.0f, 1.3f);
        g.drawRoundedRectangle(rightX + 4.0f, 62.0f, rightW - 8.0f, 120.0f, 6.0f, 1.3f);
        g.drawRoundedRectangle(rightX + 4.0f, 188.0f, rightW - 8.0f, 120.0f, 6.0f, 1.3f);

        // Blue & Red band cards
        g.setColour(juce::Colour(0xff080b12).withAlpha(0.24f));
        g.fillRoundedRectangle(rightX + 4.0f, 314.0f, vcoW - 4.0f, 92.0f, 6.0f);
        g.fillRoundedRectangle(lfoX, 314.0f, lfoW - 4.0f, 92.0f, 6.0f);
        g.fillRoundedRectangle(rightX + 4.0f, 412.0f, rightW - 8.0f, 84.0f, 6.0f);
        g.fillRoundedRectangle(rightX + 4.0f, 502.0f, rightW - 8.0f, 231.0f, 6.0f);

        g.setColour(juce::Colours::white.withAlpha(0.65f));
        g.drawRoundedRectangle(rightX + 4.0f, 314.0f, vcoW - 4.0f, 92.0f, 6.0f, 1.1f);
        g.drawRoundedRectangle(lfoX, 314.0f, lfoW - 4.0f, 92.0f, 6.0f, 1.1f);
        g.drawRoundedRectangle(rightX + 4.0f, 412.0f, rightW - 8.0f, 84.0f, 6.0f, 1.1f);
        g.drawRoundedRectangle(rightX + 4.0f, 502.0f, rightW - 8.0f, 231.0f, 6.0f, 1.1f);

        g.setColour(juce::Colour(0xff7a8291));
        g.drawRoundedRectangle(rightX, fullY, rightW, fullH, 8.0f, 2.0f);
    } else {
        g.setColour(juce::Colour(0xff191a1f));
        g.fillRoundedRectangle(rightX, 10.0f, rightW, 46.0f, 6.0f);
        g.fillRoundedRectangle(rightX, 62.0f, rightW, 120.0f, 6.0f);
        g.fillRoundedRectangle(rightX, 188.0f, rightW, 120.0f, 6.0f);
        g.fillRoundedRectangle(rightX, 314.0f, vcoW, 92.0f, 6.0f);
        g.fillRoundedRectangle(lfoX, 314.0f, lfoW, 92.0f, 6.0f);
        g.fillRoundedRectangle(rightX, 412.0f, rightW, 84.0f, 6.0f);
        g.fillRoundedRectangle(rightX, 502.0f, rightW, 233.0f, 6.0f);

        g.setColour(juce::Colour(0xff32353f));
        g.drawRoundedRectangle(rightX, 10.0f, rightW, 46.0f, 6.0f, 1.0f);
        g.drawRoundedRectangle(rightX, 62.0f, rightW, 120.0f, 6.0f, 1.0f);
        g.drawRoundedRectangle(rightX, 188.0f, rightW, 120.0f, 6.0f, 1.0f);
        g.drawRoundedRectangle(rightX, 314.0f, vcoW, 92.0f, 6.0f, 1.0f);
        g.drawRoundedRectangle(lfoX, 314.0f, lfoW, 92.0f, 6.0f, 1.0f);
        g.drawRoundedRectangle(rightX, 412.0f, rightW, 84.0f, 6.0f, 1.0f);
        g.drawRoundedRectangle(rightX, 502.0f, rightW, 233.0f, 6.0f, 1.0f);
    }

    g.setColour(tricolorSkin_ ? juce::Colour(0xffffd166) : juce::Colour(0xffff7733));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("DUAL VCO // PSY-BASS", int(rightX + 10), 317, 160, 15, juce::Justification::centredLeft);
    g.drawText("LFO // MOD MATRIX", int(lfoX + 10), 317, 140, 15, juce::Justification::centredLeft);

    g.setColour(tricolorSkin_ ? juce::Colours::white : juce::Colour(0xff4ea8de));
    g.drawText("STEREO BBD CHORUS // TAPE DELAY", int(rightX + 10), 415, 250, 15, juce::Justification::centredLeft);

    const float lfoLedX = lfoX + 146.0f;
const float lfoLedY = 319.0f;
g.setColour(juce::Colour(0xff0b0c0e));
g.fillEllipse(lfoLedX - 1.5f, lfoLedY - 1.5f, 13.0f, 13.0f);
const juce::Colour lfoOff(0xff0b2e3a);
const juce::Colour lfoOn(0xff00d4ff);
g.setColour(lfoOff.interpolatedWith(lfoOn, lfoLedBrightness_));
g.fillEllipse(lfoLedX, lfoLedY, 10.0f, 10.0f);
g.setColour(juce::Colour(0xff3d4048));
g.drawRect(juce::Rectangle<int>(0, 0, 1140, 745).reduced(1), 2);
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
    presetBox_.setBounds(consoleX + 23, 21, 166, 26);
    nextPresetBtn_.setBounds(consoleX + 190, 21, 22, 26);
    savePresetBtn_.setBounds(consoleX + 215, 21, 38, 26);
    delPresetBtn_.setBounds(consoleX + 255, 21, 30, 26);
    scaleBox_.setBounds(consoleX + 288, 21, 78, 26);
    mutateBtn_.setBounds(consoleX + 369, 21, 52, 26);
    rndSeqBtn_.setBounds(consoleX + 423, 21, 52, 26);
    rndAllBtn_.setBounds(consoleX + 477, 21, 52, 26);
    dup16Btn_.setBounds(consoleX + 531, 21, 44, 26);
    transposeLabel_.setBounds(0, 0, 0, 0);
    transposeSlider_.setBounds(consoleX + 578, 21, 96, 26);
    clearSeqBtn_.setBounds(consoleX + 677, 21, 44, 26);
    skinBtn_.setBounds(consoleX + 723, 21, 44, 26);
    aboutBtn_.setBounds(consoleX + 769, 21, 48, 26);
const int topRowY = 68;
const int botRowY = 194;
const int knobW = 86;
const int knobH = 88;
const int labelH = 16;
// Row 1: 2 Switches + 7 main knobs (CUTOFF, RESONANCE, ENV MOD, NORM DECAY, ACC DECAY, ACCENT, ACC RES)
const int switchW = 82;
waveformLabel_.setBounds(consoleX, topRowY + 2, switchW, labelH);
waveformSwitch_.setBounds(consoleX, topRowY + 20, switchW, 28);
subOctaveLabel_.setBounds(consoleX, topRowY + 56, switchW, labelH);
subOctaveSwitch_.setBounds(consoleX, topRowY + 74, switchW, 28);
const int startX1 = consoleX + switchW + 8;
const int stepX1 = (consoleW - switchW - 8) / 7;
for (size_t i = 0; i < 7 && i < knobs_.size(); ++i) {
const int x = startX1 + int(i) * stepX1 + (stepX1 - knobW) / 2;
knobs_[i].label->setBounds(x, topRowY + 2, knobW, labelH);
knobs_[i].slider->setBounds(x, topRowY + 18, knobW, knobH);
}
// Row 2: FM ENV switch + 7 modded knobs (indices 7..13)
fmEnvLabel_.setBounds(consoleX, botRowY + 28, switchW, labelH);
fmEnvSwitch_.setBounds(consoleX, botRowY + 46, switchW, 28);
for (size_t i = 7; i < 14 && i < knobs_.size(); ++i) {
const int idx = int(i - 7);
const int x = startX1 + idx * stepX1 + (stepX1 - knobW) / 2;
knobs_[i].label->setBounds(x, botRowY + 2, knobW, labelH);
knobs_[i].slider->setBounds(x, botRowY + 18, knobW, knobH);
}
// Row 3 Left: OSC 2 Psy-Bass Section (knobs 14..17)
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
// Chorus Mix & Rate (knobs 22, 23)
knobs_[22].label->setBounds(consoleX + 180, fxY + 2, 86, 13);
knobs_[22].slider->setBounds(consoleX + 180, fxY + 15, 86, 62);
knobs_[23].label->setBounds(consoleX + 276, fxY + 2, 86, 13);
knobs_[23].slider->setBounds(consoleX + 276, fxY + 15, 86, 62);
// Delay Mix (knob 24) + Delay Time ComboBox + Delay FB (knob 25)
knobs_[24].label->setBounds(consoleX + 410, fxY + 2, 86, 13);
knobs_[24].slider->setBounds(consoleX + 410, fxY + 15, 86, 62);
delayTimeLabel_.setBounds(consoleX + 506, fxY + 18, 96, 14);
delayTimeBox_.setBounds(consoleX + 506, fxY + 36, 96, 24);
knobs_[25].label->setBounds(consoleX + 612, fxY + 2, 86, 13);
knobs_[25].slider->setBounds(consoleX + 612, fxY + 15, 86, 62);
// Sequencer Top Bar (y = 510)
const int seqTopY = 510;
runStopBtn_.setBounds(consoleX, seqTopY, 82, 24);
hostSyncBtn_.setBounds(consoleX + 86, seqTopY, 76, 24);
bpmSlider_.setBounds(consoleX + 166, seqTopY, 76, 24);
rootBox_.setBounds(consoleX + 246, seqTopY, 56, 24);
gateSlider_.setBounds(consoleX + 306, seqTopY, 48, 24);
lengthBar_.setBounds(consoleX + 358, seqTopY, 114, 24);
for (size_t pIdx = 0; pIdx < 4; ++pIdx) {
pageBtns_[pIdx].setBounds(consoleX + 476 + int(pIdx) * 34, seqTopY, 32, 24);
}
followBtn_.setBounds(consoleX + 616, seqTopY, 58, 24);
midiOutBtn_.setBounds(consoleX + 678, seqTopY, 64, 24);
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
    for (size_t i = 0; i < knobs_.size(); ++i) {
        const bool isAccent = knobs_[i].slider->getProperties().getWithDefault("isAccent", false);
        if (tricolorSkin_ && i < 14) {
            knobs_[i].slider->setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xffffffff));
            knobs_[i].slider->setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xff080a0f));
            knobs_[i].slider->setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff141820));
            knobs_[i].label->setColour(juce::Label::textColourId, juce::Colour(0xff05070b));
        } else if (tricolorSkin_) {
            knobs_[i].slider->setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff14161b));
            knobs_[i].slider->setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xfff2f4f8));
            knobs_[i].slider->setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff3d4350));
            knobs_[i].label->setColour(juce::Label::textColourId, isAccent ? juce::Colour(0xffffd166) : juce::Colours::white);
        } else {
            knobs_[i].slider->setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff14161b));
            knobs_[i].slider->setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xfff2f4f8));
            knobs_[i].slider->setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff2e323c));
            knobs_[i].label->setColour(juce::Label::textColourId, isAccent ? juce::Colour(0xffff7733) : juce::Colour(0xffd4d6dc));
        }
        // Force JUCE Slider TextBox label to pick up the new colours immediately
        for (int c = 0; c < knobs_[i].slider->getNumChildComponents(); ++c) {
            if (auto* lbl = dynamic_cast<juce::Label*>(knobs_[i].slider->getChildComponent(c))) {
                lbl->setColour(juce::Label::backgroundColourId,
                               knobs_[i].slider->findColour(juce::Slider::textBoxBackgroundColourId));
                lbl->setColour(juce::Label::textColourId,
                               knobs_[i].slider->findColour(juce::Slider::textBoxTextColourId));
                lbl->setColour(juce::Label::outlineColourId,
                               knobs_[i].slider->findColour(juce::Slider::textBoxOutlineColourId));
            }
        }
    }
    const auto swCol = tricolorSkin_ ? juce::Colour(0xff05070b) : juce::Colour(0xffcccccc);
    waveformLabel_.setColour(juce::Label::textColourId, swCol);
    subOctaveLabel_.setColour(juce::Label::textColourId, swCol);
    fmEnvLabel_.setColour(juce::Label::textColourId, swCol);

    // Style Transpose slider & its TR value box to match the active skin
    const auto trBg  = tricolorSkin_ ? juce::Colour(0xffffffff) : juce::Colour(0xff14161b);
    const auto trTxt = tricolorSkin_ ? juce::Colour(0xff080a0f) : juce::Colour(0xfff2f4f8);
    const auto trOut = tricolorSkin_ ? juce::Colour(0xff141820) : juce::Colour(0xff2e323c);
    transposeSlider_.setColour(juce::Slider::textBoxBackgroundColourId, trBg);
    transposeSlider_.setColour(juce::Slider::textBoxTextColourId, trTxt);
    transposeSlider_.setColour(juce::Slider::textBoxOutlineColourId, trOut);
    transposeSlider_.setColour(juce::Slider::backgroundColourId,
                               tricolorSkin_ ? juce::Colour(0xff6b7280) : juce::Colour(0xff262932));
    transposeSlider_.setColour(juce::Slider::trackColourId,
                               tricolorSkin_ ? juce::Colour(0xff0039a6) : juce::Colour(0xffff5500));
    for (int c = 0; c < transposeSlider_.getNumChildComponents(); ++c) {
        if (auto* lbl = dynamic_cast<juce::Label*>(transposeSlider_.getChildComponent(c))) {
            lbl->setColour(juce::Label::backgroundColourId, trBg);
            lbl->setColour(juce::Label::textColourId, trTxt);
            lbl->setColour(juce::Label::outlineColourId, trOut);
        }
    }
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
if (amigaFxEnabled_) {
amigaPhase_ += 0.052f;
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
