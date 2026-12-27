#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <vector>
#include <array>
#include <memory>

class TD3MOLookAndFeel : public juce::LookAndFeel_V4 {
public:
    TD3MOLookAndFeel();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
};

class StepLengthBar : public juce::Component {
public:
    explicit StepLengthBar(TD3MOAudioProcessor& p);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;

    std::function<void(int)> onLengthChanged;

private:
    TD3MOAudioProcessor& processor_;
    void updateFromMouse(int x);
};

class MidiDragExportButton : public juce::Component {
public:
    explicit MidiDragExportButton(TD3MOAudioProcessor& p);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;

private:
    TD3MOAudioProcessor& processor_;
    bool dragStarted_ = false;
};

class StepNoteButton : public juce::TextButton {
public:
    std::function<void(int delta)> onStepChange;
    void mouseUp(const juce::MouseEvent& e) override {
        if (e.mods.isRightButtonDown()) {
            if (onStepChange) onStepChange(-1);
        } else if (e.mods.isLeftButtonDown()) {
            if (onStepChange) onStepChange(1);
        }
        juce::TextButton::mouseUp(e);
    }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override {
        if (wheel.deltaY > 0.0f && onStepChange) onStepChange(1);
        else if (wheel.deltaY < 0.0f && onStepChange) onStepChange(-1);
    }
};

class TD3MOAudioProcessorEditor : public juce::AudioProcessorEditor,
                                 private juce::Timer {
public:
    explicit TD3MOAudioProcessorEditor(TD3MOAudioProcessor& p);
    ~TD3MOAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void resized() override;
    void reloadCustomBackground();

private:
    void timerCallback() override;
    void refreshStepColumns();
    void refreshPresetList();
    void syncSequencerControlsFromProcessor();

    TD3MOAudioProcessor& audioProcessor;
    TD3MOLookAndFeel lookAndFeel_;
    juce::ComponentBoundsConstrainer constrainer_;
    std::unique_ptr<juce::ResizableCornerComponent> resizerCorner_;
    std::vector<juce::Image> artSlides_;
    int artIndex_ = 0;
    int artSlideTicks_ = 0;
    int fxMode_ = 0;
    juce::Image customBgImage_;
    juce::Image artCached_;
    juce::Image blitterOut_;
    void nextArtSlide();
    void runAmigaBlitter();
    float amigaPhase_ = 0.0f;
    float morphEnergy_ = 0.0f;
    bool busyPainting_ = false;

    struct KnobControl {
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    std::vector<KnobControl> knobs_;

    juce::ToggleButton waveformSwitch_;
    juce::Label waveformLabel_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> waveformAttachment_;

    juce::ToggleButton subOctaveSwitch_;
    juce::Label subOctaveLabel_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> subOctaveAttachment_;

    juce::ToggleButton fmEnvSwitch_;
    juce::Label fmEnvLabel_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> fmEnvAttachment_;

    // Presets, Scale & Randomizer Header Controls
    juce::TextButton prevPresetBtn_{"<"};
    juce::ComboBox presetBox_;
    juce::ComboBox osc2WaveBox_;
    juce::Label osc2WaveLabel_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osc2WaveAttachment_;
    juce::TextButton loadWtBtn_{"LOAD .WAV"};
    juce::TextButton wtModeBtn_{"3D"};
    bool wtView3D_ = true;
    juce::TextButton loadWt4Btn_{"LOAD .WAV"};
    juce::Label wt4FileLabel_;
    std::unique_ptr<juce::FileChooser> wt4FileChooser_;
    juce::TextButton wt4ModeBtn_{"3D"};
    bool wt4View3D_ = true;
    void drawWavetableScope(juce::Graphics& g, juce::Rectangle<float> area, int oscIndex);
    juce::Label wtFileLabel_;
    std::unique_ptr<juce::FileChooser> wtFileChooser_;

    // LFO & 3-Slot Mod Matrix Controls
    juce::ComboBox lfoWaveBox_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lfoWaveAttachment_;
    juce::ComboBox lfoSyncBox_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lfoSyncAttachment_;
    juce::ToggleButton lfoRetrigSwitch_;
    juce::Label lfoRetrigLabel_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lfoRetrigAttachment_;

    // Stereo BBD Chorus & Tape Delay Controls
    juce::ComboBox delayTimeBox_;
    juce::Label delayTimeLabel_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> delayTimeAttachment_;

    std::array<juce::ComboBox, 3> modDestBoxes_;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>, 3> modDestAttachments_;
    float lfoLedBrightness_ = 0.0f;
    juce::TextButton nextPresetBtn_{">"};
    juce::TextButton savePresetBtn_{"SAVE"};
    juce::TextButton delPresetBtn_{"DEL"};
    juce::ComboBox scaleBox_;
    juce::TextButton mutateBtn_{"MUTATE"};
    juce::TextButton rndSeqBtn_{"RND SEQ"};
    juce::TextButton rndAllBtn_{"RND ALL"};
    juce::TextButton dup16Btn_{"DUP 16"};
    juce::TextButton clearSeqBtn_{"CLEAR"};

    // Sequencer Transport & Length Controls
    juce::TextButton runStopBtn_{"RUN / STOP"};
    juce::TextButton hostSyncBtn_{"HOST SYNC"};
    juce::TextButton followBtn_{"FOLLOW"};
    juce::TextButton midiOutBtn_{"MIDI OUT"};
    MidiDragExportButton midiDragBtn_;

    juce::Slider bpmSlider_;
    juce::ComboBox rootBox_;
    juce::Slider gateSlider_;

    StepLengthBar lengthBar_;
    std::array<juce::TextButton, 4> pageBtns_;
    int currentPage_ = 0;

    struct StepColumnUI {
        juce::Label indexLabel;
        StepNoteButton noteBtn;
        juce::TextButton octBtn;
        juce::TextButton gateBtn{"G"};
        juce::TextButton accBtn{"A"};
        juce::TextButton slideBtn{"S"};
    };

    std::array<StepColumnUI, 16> stepCols_;
    int lastHighlightedStep_ = -1;
    float ledBrightness_ = 0.0f;

    void addKnob(const juce::String& paramID, const juce::String& title, bool isAccentColor = false);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TD3MOAudioProcessorEditor)
    juce::Slider transposeSlider_;
    juce::Label transposeLabel_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> transposeAttachment_;
    juce::ComboBox skinBox_;
    juce::TextButton aboutBtn_ { "ABOUT" };
    int skinMode_ = 0;
    void drawOscilloscope(juce::Graphics& g, juce::Rectangle<float> area);
    void updateSkipButtons();
    juce::TextButton skipOddBtn_  { "ODD" };
    juce::TextButton skipAllBtn_  { "ALL" };
    juce::TextButton skipEvenBtn_ { "EVEN" };
    void applySkinColors();
};
