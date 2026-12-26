#ifndef DREAMACID_SEQUENCER_HPP
#define DREAMACID_SEQUENCER_HPP

#include "TD3MODSP_PPC.hpp"
#include <cstdlib>
#include <cstring>
#include <cmath>

namespace td3mo_ppc {

struct SeqStep {
    int note;     // 0..11
    int octave;   // -1, 0, +1
    bool gate;
    bool accent;
    bool slide;
};

struct FactoryPreset {
    const char* name;
    int waveform;
    float slideTime;
    float subLevel;
    int subOctave;
    float cutoff;
    float resonance;
    float envMod;
    float normDecay;
    float accDecay;
    float accentAmt;
    float filterFM;
    float muffler;
    float drive;
    float tone;
    float masterVol;
    int osc2Wave;
    float osc2Level;
    float osc2Semi;
    float osc2Fine;
    float osc2Ring;
};

class SequencerEngine {
public:
    enum { kMaxSteps = 64, kNumPresets = 12 };

    SequencerEngine()
        : patternLength_(16), scaleIndex_(0), stepSkipMode_(1), currentStep_(-1),
          seqRunning_(false), hostSync_(true), internalBpm_(135.0f),
          rootNote_(36), gateLength_(0.55f), transpose_(0),
          sampleRate_(44100.0), samplePhase_(0.0), wasRunning_(false),
          activeMidiNote_(-1), noteGateOpen_(false), prevSlide_(false),
          gateActive_(false), accentActive_(false), rngState_(0x51A7F00Du) {
        initDefaultSequence();
    }

    void setSampleRate(double sr) { sampleRate_ = (sr > 0.0) ? sr : 44100.0; }

    void initDefaultSequence() {
        static const int notes[16]   = { 0, 0, 12, 0, 3, 0, 7, 10, 0, 12, 0, 7, 5, 3, 7, 10 };
        static const int gates[16]   = { 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1 };
        static const int acc[16]     = { 1, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1 };
        static const int slides[16]  = { 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1 };

        for (int i = 0; i < kMaxSteps; ++i) {
            const int idx = i % 16;
            steps_[i].note   = notes[idx] % 12;
            steps_[i].octave = (notes[idx] >= 12) ? 1 : 0;
            steps_[i].gate   = (gates[idx] != 0);
            steps_[i].accent = (acc[idx] != 0);
            steps_[i].slide  = (slides[idx] != 0);
        }
    }

    void duplicate16ToAll() {
        for (int i = 16; i < kMaxSteps; ++i) steps_[i] = steps_[i % 16];
    }

    void clearSequence() {
        for (int i = 0; i < kMaxSteps; ++i) {
            steps_[i].note = 0;
            steps_[i].octave = 0;
            steps_[i].gate = false;
            steps_[i].accent = false;
            steps_[i].slide = false;
        }
    }

    // 25% scale-aware pattern mutation (v4.0 signature feature)
    void mutateSequence(float ratio) {
        static const int scales[5][7] = {
            { 0, 1, 3, 5, 7, 8, 10 }, // Phrygian
            { 0, 1, 3, 5, 6, 8, 10 }, // Locrian
            { 0, 1, 4, 5, 7, 8, 10 }, // Hijaz
            { 0, 1, 2, 6, 7, 8, 11 }, // Dark Chromatic
            { 0, 2, 3, 5, 7, 8, 10 }  // Natural Minor
        };
        const int sc = clampi(scaleIndex_, 0, 4);
        const int len = clampi(patternLength_, 1, kMaxSteps);
        int count = static_cast<int>(len * clampf(ratio, 0.05f, 1.0f) + 0.5f);
        if (count < 1) count = 1;

        int indices[kMaxSteps];
        for (int i = 0; i < len; ++i) indices[i] = i;
        for (int i = len - 1; i > 0; --i) {
            const int j = nextInt(i + 1);
            const int tmp = indices[i];
            indices[i] = indices[j];
            indices[j] = tmp;
        }

        for (int m = 0; m < count; ++m) {
            SeqStep& st = steps_[indices[m]];
            const int mode = nextInt(3);
            if (mode == 0) {
                st.note = scales[sc][nextInt(7)];
            } else if (mode == 1) {
                const int rOct = nextInt(100);
                st.octave = (rOct < 25) ? -1 : ((rOct > 72) ? 1 : 0);
            } else {
                if (nextInt(2) == 0) st.accent = !st.accent;
                else st.slide = !st.slide;
            }
        }
    }

    void randomizeSequence() {
        static const int scales[5][7] = {
            { 0, 1, 3, 5, 7, 8, 10 },
            { 0, 1, 3, 5, 6, 8, 10 },
            { 0, 1, 4, 5, 7, 8, 10 },
            { 0, 1, 2, 6, 7, 8, 11 },
            { 0, 2, 3, 5, 7, 8, 10 }
        };
        const int sc = clampi(scaleIndex_, 0, 4);
        for (int i = 0; i < kMaxSteps; ++i) {
            steps_[i].note = scales[sc][nextInt(7)];
            const int rOct = nextInt(100);
            steps_[i].octave = (rOct < 24) ? -1 : ((rOct > 72) ? 1 : 0);
            steps_[i].gate = ((i % 4) == 0) ? (nextInt(100) < 94) : (nextInt(100) < 74);
            steps_[i].accent = steps_[i].gate && (nextInt(100) < 36);
            steps_[i].slide  = steps_[i].gate && (nextInt(100) < 32);
        }
    }

    static const FactoryPreset& getFactoryPreset(int index) {
        static const FactoryPreset presets[kNumPresets] = {
            { "01: Classic 303 Saw",      0, 62.0f, 0.00f, 0, 0.36f, 0.68f, 0.64f, 240.0f, 110.0f, 0.72f, 0.00f, 0.00f, 0.12f, 0.55f, 0.75f, 3, 0.00f, -12.0f, 0.0f, 0.00f },
            { "02: Devil Fish Squelch",   0, 75.0f, 0.35f, 0, 0.28f, 0.88f, 0.82f, 320.0f, 95.0f,  0.92f, 0.18f, 0.25f, 0.38f, 0.62f, 0.72f, 3, 0.00f, -12.0f, 0.0f, 0.00f },
            { "03: Hollow Square Acid",   1, 55.0f, 0.25f, 0, 0.42f, 0.74f, 0.68f, 210.0f, 120.0f, 0.80f, 0.05f, 0.15f, 0.22f, 0.50f, 0.75f, 3, 0.00f, -12.0f, 0.0f, 0.00f },
            { "04: Sub Monster -2 Oct",   0, 48.0f, 0.85f, 1, 0.24f, 0.52f, 0.48f, 280.0f, 140.0f, 0.65f, 0.00f, 0.45f, 0.30f, 0.35f, 0.78f, 3, 0.00f, -12.0f, 0.0f, 0.00f },
            { "05: Hard Rave Distortion", 0, 82.0f, 0.45f, 0, 0.32f, 0.84f, 0.78f, 190.0f, 85.0f,  0.95f, 0.28f, 0.35f, 0.78f, 0.72f, 0.68f, 3, 0.00f, -12.0f, 0.0f, 0.00f },
            { "06: Rubber Liquid FM",     1, 90.0f, 0.20f, 0, 0.38f, 0.92f, 0.75f, 360.0f, 130.0f, 0.88f, 0.48f, 0.20f, 0.18f, 0.58f, 0.72f, 3, 0.00f, -12.0f, 0.0f, 0.00f },
            { "07: Muffled Deep Bass",    1, 40.0f, 0.60f, 1, 0.22f, 0.40f, 0.38f, 220.0f, 115.0f, 0.55f, 0.00f, 0.75f, 0.15f, 0.30f, 0.80f, 3, 0.00f, -12.0f, 0.0f, 0.00f },
            { "08: Screaming 303 Lead",   0, 68.0f, 0.15f, 0, 0.52f, 0.95f, 0.90f, 420.0f, 105.0f, 1.00f, 0.22f, 0.10f, 0.55f, 0.80f, 0.65f, 3, 0.00f, -12.0f, 0.0f, 0.00f },
            { "09: DarkPsy FM Meat",      0, 88.0f, 0.40f, 0, 0.26f, 0.92f, 0.85f, 210.0f, 85.0f,  0.98f, 0.86f, 0.30f, 0.52f, 0.68f, 0.68f, 3, 0.00f, -12.0f, 0.0f, 0.00f },
            { "10: Forest Acid Squelch",  1, 95.0f, 0.30f, 0, 0.31f, 0.96f, 0.88f, 340.0f, 110.0f, 0.95f, 0.72f, 0.22f, 0.34f, 0.56f, 0.70f, 3, 0.00f, -12.0f, 0.0f, 0.00f },
            { "11: Rolling PsyBass 148",  0, 25.0f, 0.00f, 0, 0.19f, 0.42f, 0.76f, 135.0f, 95.0f,  0.85f, 0.04f, 0.20f, 0.28f, 0.45f, 0.82f, 3, 0.88f, -12.0f, 0.0f, 0.00f },
            { "12: DarkPsy Dual Ring",    0, 85.0f, 0.20f, 0, 0.28f, 0.90f, 0.84f, 220.0f, 90.0f,  0.96f, 0.65f, 0.25f, 0.48f, 0.66f, 0.70f, 1, 0.55f,   7.0f, 14.0f, 0.62f }
        };
        return presets[clampi(index, 0, kNumPresets - 1)];
    }

    void advanceSample(TD3MOSynth& synth, double hostBpm, bool hostPlaying, double hostBeatPos) {
        double bpm = hostSync_ ? hostBpm : static_cast<double>(internalBpm_);
        if (bpm < 20.0) bpm = 135.0;
        bool running = hostSync_ ? hostPlaying : seqRunning_;
        synth.setLfoHostBpm(bpm);

        const int patLen = clampi(patternLength_, 1, kMaxSteps);
        const double samplesPerStep = (sampleRate_ * 60.0) / (bpm * 4.0);

        if (running && !wasRunning_) {
            samplePhase_ = 0.0;
            prevSlide_ = false;
            if (hostSync_ && hostBeatPos >= 0.0) {
                samplePhase_ = std::fmod(hostBeatPos * 4.0, static_cast<double>(patLen)) * samplesPerStep;
            }
        } else if (!running && wasRunning_) {
            noteGateOpen_ = false;
            activeMidiNote_ = -1;
            prevSlide_ = false;
            currentStep_ = -1;
            gateActive_ = false;
            accentActive_ = false;
            synth.allNotesOff();
        }
        wasRunning_ = running;

        if (!running) return;

        const double totalLoopSamples = samplesPerStep * static_cast<double>(patLen);
        const int stepIdx = static_cast<int>(samplePhase_ / samplesPerStep) % patLen;
        const double posInStep = std::fmod(samplePhase_, samplesPerStep) / samplesPerStep;

        if (stepIdx != currentStep_) {
            currentStep_ = stepIdx;
            const SeqStep& st = steps_[stepIdx];
            const bool skipStep = (stepSkipMode_ == 0 && (stepIdx % 2) == 0) || (stepSkipMode_ == 2 && (stepIdx % 2) == 1);
            if (st.gate && !skipStep) {
                const int midiNote = clampi(rootNote_ + st.octave * 12 + st.note + transpose_, 0, 127);
                const float vel = st.accent ? 0.95f : 0.58f;
                const bool doSlide = prevSlide_ && noteGateOpen_;
                synth.noteOn(midiNote, vel, doSlide);
activeMidiNote_ = midiNote;
noteGateOpen_ = true;
prevSlide_ = st.slide;
gateActive_ = true;
accentActive_ = st.accent;
} else {
if (noteGateOpen_ && activeMidiNote_ >= 0) {
synth.noteOff(activeMidiNote_);
noteGateOpen_ = false;
activeMidiNote_ = -1;
}
prevSlide_ = false;
gateActive_ = false;
accentActive_ = false;
}
} else if (noteGateOpen_ && !prevSlide_ && posInStep >= static_cast<double>(gateLength_)) {
if (activeMidiNote_ >= 0) synth.noteOff(activeMidiNote_);
noteGateOpen_ = false;
activeMidiNote_ = -1;
gateActive_ = false;
accentActive_ = false;
}
samplePhase_ += 1.0;
if (samplePhase_ >= totalLoopSamples) samplePhase_ -= totalLoopSamples;
}
int nextInt(int maxExclusive) {
if (maxExclusive <= 1) return 0;
rngState_ = rngState_ * 1664525u + 1013904223u;
return static_cast<int>((rngState_ >> 8) % static_cast<unsigned int>(maxExclusive));
}
SeqStep steps_[kMaxSteps];
int patternLength_;
int scaleIndex_;
int stepSkipMode_;
int currentStep_;
bool seqRunning_;
bool hostSync_;
float internalBpm_;
int rootNote_;
float gateLength_;
int transpose_;
double sampleRate_;
double samplePhase_;
bool wasRunning_;
int activeMidiNote_;
bool noteGateOpen_;
bool prevSlide_;
bool gateActive_;
bool accentActive_;
unsigned int rngState_;
};
} // namespace td3mo_ppc
#endif
