#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "TD3MODSP.hpp"
#include "MPEBridge.h"
#include <vector>
#include <array>
#include <atomic>

struct SequencerStep {
    int note = 0;      // 0..11 (C..B)
    int octave = 0;    // -1, 0, +1
    bool gate = true;
    bool accent = false;
    bool slide = false;
};

struct TD3MOPreset {
    juce::String name;
    int waveform = 0;
    float slideTime = 60.0f;
    float subLevel = 0.0f;
    int subOctave = 0;
    float cutoff = 0.45f;
    float resonance = 0.35f;
    float envMod = 0.5f;
    float normDecay = 250.0f;
    float accDecay = 120.0f;
    float accentAmt = 0.5f;
    float filterFM = 0.0f;
    float muffler = 0.0f;
    float drive = 0.0f;
    float tone = 0.5f;
    float masterVol = 0.7f;
    int osc2Wave = 3;
    float osc2Level = 0.0f;
    float osc2Semi = -12.0f;
    float osc2Fine = 0.0f;
    float osc2Ring = 0.0f;
};

class TD3MOAudioProcessor : public juce::AudioProcessor,
public juce::AudioProcessorValueTreeState::Listener {
public:
    static constexpr int kMaxSteps = 64;

    TD3MOAudioProcessor();
    ~TD3MOAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void parameterChanged(const juce::String& parameterID, float newValue) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "TD-3-MO Acid Synth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool supportsMPE() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPresetIndex_; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    bool isGateActive() const noexcept { return gateActive_.load(std::memory_order_relaxed); }
    bool isAccentActive() const noexcept { return accentActive_.load(std::memory_order_relaxed); }
    float getLfoOutput() const noexcept { return lfoOutput_.load(std::memory_order_relaxed); }

    SequencerStep getStep(int idx) const;
    void setStep(int idx, const SequencerStep& s);

    int getPatternLength() const noexcept { return patternLength_.load(std::memory_order_relaxed); }
    void setPatternLength(int len) noexcept { patternLength_.store(std::clamp(len, 1, kMaxSteps), std::memory_order_relaxed); }

    int getCurrentStep() const noexcept { return currentStep_.load(std::memory_order_relaxed); }

    bool isSeqRunning() const noexcept { return seqRunning_.load(std::memory_order_relaxed); }
    void setSeqRunning(bool run) noexcept { seqRunning_.store(run, std::memory_order_relaxed); }

    bool isHostSync() const noexcept { return hostSync_.load(std::memory_order_relaxed); }
    void setHostSync(bool sync) noexcept { hostSync_.store(sync, std::memory_order_relaxed); }

    bool isMidiOutEnabled() const noexcept { return midiOutEnabled_.load(std::memory_order_relaxed); }
    void setMidiOutEnabled(bool en) noexcept { midiOutEnabled_.store(en, std::memory_order_relaxed); }

    float getInternalBpm() const noexcept { return internalBpm_.load(std::memory_order_relaxed); }
    void setInternalBpm(float bpm) noexcept { internalBpm_.store(std::clamp(bpm, 40.0f, 300.0f), std::memory_order_relaxed); }

    int getRootNote() const noexcept { return rootNote_.load(std::memory_order_relaxed); }
    void setRootNote(int root) noexcept { rootNote_.store(std::clamp(root, 24, 60), std::memory_order_relaxed); }

    float getGateLength() const noexcept { return gateLength_.load(std::memory_order_relaxed); }
    void setGateLength(float g) noexcept { gateLength_.store(std::clamp(g, 0.1f, 0.95f), std::memory_order_relaxed); }

    void setScaleIndex(int idx) noexcept { scaleIndex_.store(std::clamp(idx, 0, 4), std::memory_order_relaxed); }
    int getScaleIndex() const noexcept { return scaleIndex_.load(std::memory_order_relaxed); }
    void duplicateFirst16ToAll();
    juce::File exportSequenceToTempMidiFile() const;

    void mutateSequence(float ratio = 0.25f);
    void randomizeSequence();
    void randomizeAll();
    void clearSequence();
    void loadFactoryPreset(int index);
    bool saveUserPreset(const juce::String& name);
    bool deleteUserPreset(int index);
    bool isUserPreset(int index) const;
    juce::StringArray getPresetNames() const;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> realtimeTranspose_ { 0 };
    int lastHostTranspose_ = 0;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
public:
    static constexpr int kScopeSize = 256;
    std::array<float, kScopeSize> scopeBuffer_{};
    std::atomic<int> scopeWritePos_{0};
private:
    td3mo::TD3MOSynth synth_;
    struct HeldNote { int channel; int note; };
    std::vector<HeldNote> heldNotes_;
    td3mo::MPEControllerState mpeState_;
    double sampleRate_ = 44100.0;

    mutable juce::SpinLock seqLock_;
    std::array<SequencerStep, kMaxSteps> steps_;
    std::vector<TD3MOPreset> presets_;
    juce::Array<juce::File> userPresetFiles_;
    int currentPresetIndex_ = 0;

    std::atomic<int> patternLength_{16};
    std::atomic<int> scaleIndex_{0};
    std::atomic<int> currentStep_{-1};
    std::atomic<bool> seqRunning_{false};
    std::atomic<bool> hostSync_{true};
    std::atomic<bool> midiOutEnabled_{true};
    std::atomic<float> internalBpm_{135.0f};
    std::atomic<int> rootNote_{36}; // C2
    std::atomic<float> gateLength_{0.55f};

    double samplePhase_ = 0.0;
    bool wasRunning_ = false;
    int activeSeqMidiNote_ = -1;
    int externalMidiHoldSamples_ = 0;
    bool seqNoteGateOpen_ = false;
    bool prevStepSlide_ = false;

    std::atomic<bool> gateActive_{false};
    std::atomic<bool> accentActive_{false};
    std::atomic<float> lfoOutput_{0.0f};

    std::atomic<float>* pWaveform_    = nullptr;
    std::atomic<float>* pSlideTime_   = nullptr;
    std::atomic<float>* pSubLevel_    = nullptr;
    std::atomic<float>* pSubOctave_   = nullptr;
    std::atomic<float>* pCutoff_      = nullptr;
    std::atomic<float>* pResonance_   = nullptr;
    std::atomic<float>* pEnvMod_      = nullptr;
    std::atomic<float>* pNormDecay_   = nullptr;
    std::atomic<float>* pAccDecay_    = nullptr;
    std::atomic<float>* pAccentAmt_   = nullptr;
    std::atomic<float>* pAccResBoost_ = nullptr;
    std::atomic<float>* pFilterFM_    = nullptr;
    std::atomic<float>* pFmEnv_       = nullptr;
    std::atomic<float>* pMuffler_     = nullptr;
    std::atomic<float>* pDrive_       = nullptr;
    std::atomic<float>* pTone_        = nullptr;
    std::atomic<float>* pMasterVol_   = nullptr;
    std::atomic<float>* pTranspose_   = nullptr;
    std::atomic<float>* pOsc2Wave_    = nullptr;
    std::atomic<float>* pOsc2Level_   = nullptr;
    std::atomic<float>* pOsc2Semi_    = nullptr;
    std::atomic<float>* pOsc2Fine_    = nullptr;
    std::atomic<float>* pOsc2Ring_    = nullptr;
    std::atomic<float>* pOsc3Level_   = nullptr;
    std::atomic<float>* pOsc3Morph_   = nullptr;
    std::atomic<float>* pOsc3Semi_    = nullptr;
    std::atomic<float>* pOsc3Fine_    = nullptr;
    std::atomic<float>* pOsc4Level_   = nullptr;
    std::atomic<float>* pOsc4Morph_   = nullptr;
    std::atomic<float>* pOsc4Semi_    = nullptr;
    std::atomic<float>* pOsc4Fine_    = nullptr;
    juce::String loadedWt4Name_ = "Internal AcidMorph (4F)";
    juce::String wt4FilePath_;
public:
    std::atomic<bool> stateNeedsUiSync_{ false };
    juce::uint32 lastStateRestoreMs_ = 0;
private:
    juce::String loadedWtName_ = "Internal AcidMorph (4F)";
    juce::String wt3FilePath_;
public:
    void saveAutoSession();
    void loadAutoSession();
    bool loadOsc3WavetableFile(const juce::File& file, bool autoSave = true) {
        if (synth_.loadOsc3Wavetable(file.getFullPathName().toStdString())) {
            wt3FilePath_ = file.getFullPathName();
            loadedWtName_ = file.getFileNameWithoutExtension() + " [" + juce::String(synth_.getOsc3NumFrames()) + "F]";
            if (autoSave) saveAutoSession();
            return true;
        }
        return false;
    }
    juce::String getLoadedWtName() const { return loadedWtName_; }
    float getOsc3MorphPos() const noexcept { return synth_.getOsc3MorphPos(); }
    void getOsc3FramePreview(float mPos, float* dst, int n) const noexcept { synth_.getOsc3FramePreview(mPos, dst, n); }
    bool loadOsc4WavetableFile(const juce::File& file, bool autoSave = true) {
        if (synth_.loadOsc4Wavetable(file.getFullPathName().toStdString())) {
            wt4FilePath_ = file.getFullPathName();
            loadedWt4Name_ = file.getFileNameWithoutExtension() + " [" + juce::String(synth_.getOsc4NumFrames()) + "F]";
            if (autoSave) saveAutoSession();
            return true;
        }
        return false;
    }
    juce::String getLoadedWt4Name() const { return loadedWt4Name_; }
    float getOsc4MorphPos() const noexcept { return synth_.getOsc4MorphPos(); }
    void getOsc4FramePreview(float mPos, float* dst, int n) const noexcept { synth_.getOsc4FramePreview(mPos, dst, n); }
private:
    std::atomic<float>* pLfoWave_     = nullptr;
    std::atomic<float>* pLfoRate_     = nullptr;
    std::atomic<float>* pLfoSync_     = nullptr;
    std::atomic<float>* pLfoRetrig_   = nullptr;
    std::atomic<float>* pChorusMix_   = nullptr;
    std::atomic<float>* pChorusRate_  = nullptr;
    std::atomic<float>* pDelayMix_    = nullptr;
    std::atomic<float>* pDelayTime_   = nullptr;
    std::atomic<float>* pDelayFb_     = nullptr;
    std::atomic<float>* pReverbMix_  = nullptr;
    std::atomic<float>* pReverbSize_ = nullptr;
    std::atomic<float>* pStepSkip_   = nullptr;
    std::atomic<float>* pModDest_[3]  = { nullptr, nullptr, nullptr };
    std::atomic<float>* pModAmt_[3]   = { nullptr, nullptr, nullptr };

    void initFactoryPresets();
    void scanUserPresets();
    void initDefaultSequence();
    void updateSynthParameters();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TD3MOAudioProcessor)
};
