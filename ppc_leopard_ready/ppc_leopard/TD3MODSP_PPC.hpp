#ifndef TD3MODSP_PPC_HPP
#define TD3MODSP_PPC_HPP

#include <cmath>
#include <cstring>
#include <cstdlib>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace td3mo_ppc {

inline float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

inline int clampi(int v, int lo, int hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

inline float denormalize(float v) {
    return (std::fabs(v) < 1e-20f) ? 0.0f : v;
}

inline float fastTanh(float x) {
    x = clampf(x, -4.0f, 4.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

inline float asymTanh(float x, float bias) {
    return fastTanh(x + bias) - fastTanh(bias);
}

// Fast Pade approximation of tan(x) for x in [0, 1.45] - avoids costly libm tan() on PowerPC G4
inline float fastTan(float x) {
    x = clampf(x, 0.0f, 1.45f);
    const float x2 = x * x;
    return x * (15.0f - x2) / (15.0f - 6.0f * x2);
}

// Fast 2^x approximation for PowerPC G4 FPU (replaces costly libm powf in audio loop)
inline float fastExp2(float x) {
    x = clampf(x, -16.0f, 16.0f);
    const float xi = std::floor(x);
    const float xf = x - xi;
    const float frac = 1.0f + xf * (0.6931472f + xf * (0.2402265f + xf * 0.0555041f));
    union { float f; int i; } u;
    u.i = (static_cast<int>(xi) + 127) << 23;
    return u.f * frac;
}

class OnePoleSmoother {
public:
    OnePoleSmoother() : sampleRate_(44100.0), timeMs_(5.0f), alpha_(1.0f), value_(0.0f), target_(0.0f) {}

    void setSampleRate(double sr) {
        sampleRate_ = (sr > 0.0) ? sr : 44100.0;
        updateCoeff();
    }

    void setTimeMs(float ms) {
        timeMs_ = (ms < 0.0f) ? 0.0f : ms;
        updateCoeff();
    }

    void setTarget(float t) { target_ = t; }
    void setImmediate(float v) { value_ = target_ = v; }

    float process() {
        value_ += (target_ - value_) * alpha_;
        return denormalize(value_);
    }

private:
    void updateCoeff() {
        if (timeMs_ <= 0.001f) {
            alpha_ = 1.0f;
        } else {
            const float tau = timeMs_ * 0.001f;
            alpha_ = 1.0f - std::exp(-1.0f / (tau * static_cast<float>(sampleRate_)));
        }
    }

    double sampleRate_;
    float timeMs_;
    float alpha_;
    float value_;
    float target_;
};

class Oscillator {
public:
    enum Waveform { Saw = 0, Square = 1 };

    Oscillator()
        : sampleRate_(44100.0), currentFreq_(55.0f), targetFreq_(55.0f),
          slideTimeMs_(60.0f), slideAlpha_(0.001f), phase_(0.0f),
          dcAlpha_(0.001f), dcState_(0.0f), subCounter_(0), subState_(1.0f),
          subOctave_(-1), subLevel_(0.0f), waveform_(Saw), gate_(false) {}

    void setSampleRate(double sr) {
        sampleRate_ = (sr > 0.0) ? sr : 44100.0;
        setSlideTimeMs(slideTimeMs_);
        dcAlpha_ = 1.0f - std::exp(-2.0f * static_cast<float>(M_PI) * 8.0f / static_cast<float>(sampleRate_));
    }

    void setSlideTimeMs(float ms) {
        slideTimeMs_ = (ms < 1.0f) ? 1.0f : ms;
        slideAlpha_ = 1.0f - std::exp(-1.0f / ((slideTimeMs_ * 0.001f) * static_cast<float>(sampleRate_)));
    }

    void setWaveform(Waveform wf) { waveform_ = wf; }
    void setSubLevel(float lvl) { subLevel_ = clampf(lvl, 0.0f, 1.0f); }
    void setSubOctave(int oct) { subOctave_ = (oct == -2) ? -2 : -1; }

    void noteOn(float freqHz, bool slide) {
        targetFreq_ = (freqHz < 10.0f) ? 10.0f : freqHz;
        if (!slide || !gate_) {
            currentFreq_ = targetFreq_;
            phase_ = 0.0f;
            subCounter_ = 0;
            subState_ = 1.0f;
        }
        gate_ = true;
    }

    void noteOff() { gate_ = false; }

    float process(float fmMod) {
        currentFreq_ += (targetFreq_ - currentFreq_) * slideAlpha_;
        const float freq = clampf(currentFreq_ * (1.0f + fmMod), 10.0f, static_cast<float>(sampleRate_ * 0.45));
        const float dt = freq / static_cast<float>(sampleRate_);

        phase_ += dt;
        if (phase_ >= 1.0f) {
            phase_ -= 1.0f;
            const int div = (subOctave_ == -2) ? 2 : 1;
            if (++subCounter_ >= div) {
                subCounter_ = 0;
                subState_ = -subState_;
            }
        }

        const float sawBlep = 2.0f * phase_ - 1.0f - polyBlep(phase_, dt);
        float mainOut = 0.0f;

        if (waveform_ == Saw) {
            mainOut = sawBlep;
        } else {
            const float pw = clampf(0.455f - dt * 0.35f, 0.38f, 0.48f);
            float p2 = phase_ + (1.0f - pw);
            if (p2 >= 1.0f) p2 -= 1.0f;
            float pulse = (phase_ < pw ? 1.0f : -1.0f)
                        + polyBlep(phase_, dt)
                        - polyBlep(p2, dt);

            const float rawShaped = fastTanh((sawBlep + 0.14f) * 6.5f);
            mainOut = pulse * 0.68f + rawShaped * 0.32f;

            dcState_ += (mainOut - dcState_) * dcAlpha_;
            mainOut -= dcState_;
        }

        return denormalize(mainOut + subState_ * subLevel_ * 0.65f);
    }

private:
    static float polyBlep(float t, float dt) {
        if (dt <= 0.0f) return 0.0f;
        if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }

    double sampleRate_;
    float currentFreq_;
    float targetFreq_;
    float slideTimeMs_;
    float slideAlpha_;
    float phase_;
    float dcAlpha_;
    float dcState_;
    int subCounter_;
    float subState_;
    int subOctave_;
    float subLevel_;
    Waveform waveform_;
    bool gate_;
};

class SecondaryOscillator {
public:
    enum Waveform { Saw = 0, Square = 1, Triangle = 2, Sine = 3 };

    SecondaryOscillator()
        : sampleRate_(44100.0), currentBaseFreq_(55.0f), targetBaseFreq_(55.0f),
          slideTimeMs_(60.0f), slideAlpha_(0.001f), phase_(0.0f),
          semitones_(-12.0f), fineCents_(0.0f), waveform_(Sine), gate_(false) {}

    void setSampleRate(double sr) {
        sampleRate_ = (sr > 0.0) ? sr : 44100.0;
        setSlideTimeMs(slideTimeMs_);
    }

    void setSlideTimeMs(float ms) {
        slideTimeMs_ = (ms < 1.0f) ? 1.0f : ms;
        slideAlpha_ = 1.0f - std::exp(-1.0f / ((slideTimeMs_ * 0.001f) * static_cast<float>(sampleRate_)));
    }

    void setWaveform(int wf) { waveform_ = static_cast<Waveform>(clampi(wf, 0, 3)); }
    void setSemitones(float semi) { semitones_ = clampf(semi, -24.0f, 24.0f); }
    void setFineCents(float cents) { fineCents_ = clampf(cents, -50.0f, 50.0f); }

    void noteOn(float baseFreqHz, bool slide) {
        targetBaseFreq_ = (baseFreqHz < 10.0f) ? 10.0f : baseFreqHz;
        if (!slide || !gate_) {
            currentBaseFreq_ = targetBaseFreq_;
            phase_ = 0.0f;
        }
        gate_ = true;
    }

    void noteOff() { gate_ = false; }

    float process(float fmMod) {
        currentBaseFreq_ += (targetBaseFreq_ - currentBaseFreq_) * slideAlpha_;
        const float pitchRatio = fastExp2((semitones_ + fineCents_ * 0.01f) * 0.08333333f);
        const float freq = clampf(currentBaseFreq_ * pitchRatio * (1.0f + fmMod), 10.0f, static_cast<float>(sampleRate_ * 0.45));
        const float dt = freq / static_cast<float>(sampleRate_);

        phase_ += dt;
        if (phase_ >= 1.0f) phase_ -= 1.0f;

        float out = 0.0f;
        switch (waveform_) {
            case Saw:
                out = 2.0f * phase_ - 1.0f - polyBlep(phase_, dt);
                break;
            case Square: {
                float p2 = phase_ + 0.5f;
                if (p2 >= 1.0f) p2 -= 1.0f;
                out = (phase_ < 0.5f ? 1.0f : -1.0f) + polyBlep(phase_, dt) - polyBlep(p2, dt);
                break;
            }
            case Triangle:
                out = 4.0f * std::fabs(phase_ - 0.5f) - 1.0f;
                break;
            case Sine:
                out = std::sin(2.0f * static_cast<float>(M_PI) * phase_);
                break;
        }
        return denormalize(out);
    }

private:
    static float polyBlep(float t, float dt) {
        if (dt <= 0.0f) return 0.0f;
        if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }

    double sampleRate_;
    float currentBaseFreq_;
    float targetBaseFreq_;
    float slideTimeMs_;
    float slideAlpha_;
    float phase_;
    float semitones_;
    float fineCents_;
    Waveform waveform_;
    bool gate_;
};

class LFOEngine {
public:
    enum Waveform { Sine = 0, Triangle = 1, SawDown = 2, SawUp = 3, Square = 4, SampleHold = 5 };

    LFOEngine()
        : sampleRate_(44100.0), hostBpm_(135.0), rateHz_(2.5f), syncIndex_(0),
          retrig_(false), phase_(0.0f), shValue_(0.0f), lastOut_(0.0f),
          rngState_(0x12345678u), waveform_(Sine) {}

    void setSampleRate(double sr) { sampleRate_ = (sr > 0.0) ? sr : 44100.0; }
    void setWaveform(int wf) { waveform_ = static_cast<Waveform>(clampi(wf, 0, 5)); }
    void setRateHz(float hz) { rateHz_ = clampf(hz, 0.05f, 45.0f); }
    void setSyncIndex(int idx) { syncIndex_ = clampi(idx, 0, 8); }
    void setHostBpm(double bpm) { hostBpm_ = (bpm < 20.0) ? 20.0 : ((bpm > 300.0) ? 300.0 : bpm); }
    void setRetrig(bool r) { retrig_ = r; }

    void noteOn() {
        if (retrig_) {
            phase_ = 0.0f;
            shValue_ = nextRandom();
        }
    }

    float process() {
        float freq = rateHz_;
        if (syncIndex_ > 0) {
            static const float mults[9] = { 1.0f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 3.0f, 6.0f };
            freq = static_cast<float>(hostBpm_ / 60.0) * mults[syncIndex_];
        }

        const float dt = clampf(freq / static_cast<float>(sampleRate_), 0.0f, 0.45f);
        phase_ += dt;
        if (phase_ >= 1.0f) {
            phase_ -= 1.0f;
            shValue_ = nextRandom();
        }

        float out = 0.0f;
        switch (waveform_) {
            case Sine:       out = std::sin(2.0f * static_cast<float>(M_PI) * phase_); break;
            case Triangle:   out = 4.0f * std::fabs(phase_ - 0.5f) - 1.0f; break;
            case SawDown:    out = 1.0f - 2.0f * phase_; break;
            case SawUp:      out = 2.0f * phase_ - 1.0f; break;
case Square:     out = (phase_ < 0.5f) ? 1.0f : -1.0f; break;
case SampleHold: out = shValue_; break;
}
lastOut_ = denormalize(out);
return lastOut_;
}
float getLastOutput() const { return lastOut_; }
private:
float nextRandom() {
rngState_ = rngState_ * 1664525u + 1013904223u;
return (static_cast<float>(rngState_ >> 8) / 8388608.0f) - 1.0f;
}
double sampleRate_;
double hostBpm_;
float rateHz_;
int syncIndex_;
bool retrig_;
float phase_;
float shValue_;
float lastOut_;
unsigned int rngState_;
Waveform waveform_;
};
class DevilFishEnvelope {
public:
DevilFishEnvelope()
: sampleRate_(44100.0), normalDecayMs_(250.0f), accentDecayMs_(120.0f),
accentAmount_(0.5f), accentResBoost_(0.25f), env_(0.0f),
attackSmooth_(0.0f), vca_(0.0f), sweep_(0.0f), accentCap_(0.0f), isAccent_(false) {
updateCoeffs();
}
void setSampleRate(double sr) { sampleRate_ = (sr > 0.0) ? sr : 44100.0; updateCoeffs(); }
void setNormalDecayMs(float ms) { normalDecayMs_ = clampf(ms, 15.0f, 3000.0f); updateCoeffs(); }
void setAccentDecayMs(float ms) { accentDecayMs_ = clampf(ms, 15.0f, 2000.0f); updateCoeffs(); }
void setAccentAmount(float amt) { accentAmount_ = clampf(amt, 0.0f, 1.0f); }
void setAccentResBoost(float b) { accentResBoost_ = clampf(b, 0.0f, 1.0f); }
void trigger(bool accent, bool slide) {
isAccent_ = accent;
if (!slide) {
env_ = 1.0f;
attackSmooth_ = 0.0f;
}
if (accent) {
const float boost = (0.65f + 0.55f * accentCap_) * accentAmount_;
accentCap_ = (accentCap_ + 0.55f * accentAmount_ > 1.6f) ? 1.6f : (accentCap_ + 0.55f * accentAmount_);
sweep_ = (sweep_ + boost > 1.85f) ? 1.85f : (sweep_ + boost);
}
}
struct Output {
float filterEnv;
float ampEnv;
float sweep;
float resBoost;
};
Output process(bool gate) {
const float atkCoeff = isAccent_ ? accentAttackCoeff_ : normalAttackCoeff_;
attackSmooth_ += (1.0f - attackSmooth_) * atkCoeff;
const float baseDecay = isAccent_ ? accentCoeff_ : normalCoeff_;
const float dynamicDecay = baseDecay * (1.0f - sweep_ * 0.00018f);
env_ *= dynamicDecay;
sweep_ *= sweepCoeff_;
accentCap_ *= capDischargeCoeff_;
const float shapedEnv = env_ * attackSmooth_;
if (gate) {
const float targetVca = 0.34f + 0.66f * shapedEnv
+ (isAccent_ ? (0.42f * accentAmount_ * shapedEnv + 0.18f * sweep_) : 0.0f);
vca_ += (targetVca - vca_) * vcaAttackCoeff_;
} else {
vca_ *= releaseCoeff_;
}
const float baseResBoost = sweep_ * 0.22f + (isAccent_ ? accentAmount_ * 0.08f : 0.0f);
const float extraBoost = accentResBoost_ * (sweep_ * 0.32f + (isAccent_ ? accentAmount_ * 0.14f : 0.0f));
float resBoost = baseResBoost + extraBoost;
if (resBoost > 0.58f) resBoost = 0.58f;
Output out;
out.filterEnv = denormalize(shapedEnv);
out.ampEnv    = denormalize((vca_ > 1.65f) ? 1.65f : vca_);
out.sweep     = denormalize(sweep_);
out.resBoost  = denormalize(resBoost);
return out;
}
private:
void updateCoeffs() {
const float sr = static_cast<float>(sampleRate_);
normalCoeff_       = std::exp(-1.0f / ((normalDecayMs_ * 0.001f) * sr));
accentCoeff_       = std::exp(-1.0f / ((accentDecayMs_ * 0.001f) * sr));
sweepCoeff_        = std::exp(-1.0f / (0.068f * sr));
capDischargeCoeff_ = std::exp(-1.0f / (0.320f * sr));
normalAttackCoeff_ = 1.0f - std::exp(-1.0f / (0.0018f * sr));
accentAttackCoeff_ = 1.0f - std::exp(-1.0f / (0.0007f * sr));
vcaAttackCoeff_    = 1.0f - std::exp(-1.0f / (0.0012f * sr));
releaseCoeff_      = std::exp(-1.0f / (0.0075f * sr));
}
double sampleRate_;
float normalDecayMs_;
float accentDecayMs_;
float accentAmount_;
float accentResBoost_;
float normalCoeff_, accentCoeff_, sweepCoeff_, capDischargeCoeff_;
float normalAttackCoeff_, accentAttackCoeff_, vcaAttackCoeff_, releaseCoeff_;
float env_, attackSmooth_, vca_, sweep_, accentCap_;
bool isAccent_;
};
// 2x Oversampled Diode Ladder Filter tuned for PowerPC G4 1.33 GHz
class DiodeLadderFilter {
public:
DiodeLadderFilter()
: sampleRate_(44100.0), cutoffHz_(600.0f), resonance_(0.2f),
filterFM_(0.0f), muffler_(0.0f), hpAlpha_(0.001f), fbHpState_(0.0f), prevIn_(0.0f) {
s_[0] = s_[1] = s_[2] = s_[3] = 0.0f;
}
void setSampleRate(double sr) {
sampleRate_ = (sr > 0.0) ? sr : 44100.0;
hpAlpha_ = 1.0f - std::exp(-2.0f * static_cast<float>(M_PI) * 24.0f / (static_cast<float>(sampleRate_) * 2.0f));
}
void setCutoffHz(float hz) { cutoffHz_ = clampf(hz, 20.0f, 18500.0f); }
void setResonance(float r) { resonance_ = clampf(r, 0.0f, 1.18f); }
void setFilterFM(float fm) { filterFM_ = clampf(fm, 0.0f, 1.0f); }
void setMuffler(float m) { muffler_ = clampf(m, 0.0f, 1.0f); }
float process(float input, float vcoRaw) {
const float osRate = static_cast<float>(sampleRate_) * 2.0f;
const float fmCurve = filterFM_ * filterFM_ * 8.5f + filterFM_ * 1.5f;
const float fmWave = fastTanh(vcoRaw * (1.0f + filterFM_ * 3.2f));
const float modFactor = (1.0f + fmCurve * fmWave < 0.05f) ? 0.05f : (1.0f + fmCurve * fmWave);
const float modCutoff = clampf(cutoffHz_ * modFactor, 18.0f, osRate * 0.45f);
const float g = fastTan(static_cast<float>(M_PI) * modCutoff / osRate);
const float G = g / (1.0f + g);
const float k = resonance_ * 3.92f;
const float bassComp = 1.0f + resonance_ * 0.42f;
const float inInterp[2] = { 0.5f * (prevIn_ + input), input };
prevIn_ = input;
const float G2 = G * G;
const float G3 = G2 * G;
const float G4 = G2 * G2;
const float invDenom = 1.0f / (1.0f + k * G4);
float acc = 0.0f;
for (int i = 0; i < 2; ++i) {
const float S = G3 * s_[0] + G2 * s_[1] + G * s_[2] + s_[3];
fbHpState_ += (S - fbHpState_) * hpAlpha_;
const float S_hp = S - fbHpState_ * 0.65f;
const float fbClipped = asymTanh(k * S_hp * 0.72f, 0.06f) * 1.38f;
float u = (inInterp[i] * bassComp - fbClipped) * invDenom;
if (muffler_ > 0.001f) {
const float drive = 1.0f + muffler_ * 3.4f;
u = asymTanh(u * drive, 0.07f) / (1.0f + muffler_ * 1.45f);
}
for (int st = 0; st < 4; ++st) {
const float stageSat = asymTanh(u * 1.08f, 0.04f) * 0.925f;
const float v = G * (stageSat - s_[st]);
const float y = v + s_[st];
s_[st] = denormalize(y + v);
u = y;
}
acc += u;
}
return denormalize(acc * 0.5f);
}
private:
double sampleRate_;
float cutoffHz_;
float resonance_;
float filterFM_;
float muffler_;
float hpAlpha_;
float fbHpState_;
float prevIn_;
float s_[4];
};
class OverdriveUnit {
public:
OverdriveUnit() : sampleRate_(44100.0), drive_(0.0f), tone_(0.5f), toneAlpha_(0.15f), lpState_(0.0f), prevX_(0.0f) {}
void setSampleRate(double sr) {
sampleRate_ = (sr > 0.0) ? sr : 44100.0;
toneAlpha_ = 1.0f - std::exp(-2.0f * static_cast<float>(M_PI) * 1200.0f / (static_cast<float>(sampleRate_) * 2.0f));
}
void setDrive(float d) { drive_ = clampf(d, 0.0f, 1.0f); }
void setTone(float t) { tone_ = clampf(t, 0.0f, 1.0f); }
float process(float x) {
if (drive_ <= 0.001f) { prevX_ = x; return x; }
const float gain = 1.0f + drive_ * 18.0f;
const float s0 = asymTanh(0.5f * (prevX_ + x) * gain, 0.09f);
const float s1 = asymTanh(x * gain, 0.09f);
prevX_ = x;
lpState_ += (s0 - lpState_) * toneAlpha_;
lpState_ += (s1 - lpState_) * toneAlpha_;
const float clipped = 0.5f * (s0 + s1);
const float hp = clipped - lpState_;
const float out = lpState_ * (1.0f - tone_) + hp * tone_ * 1.4f;
return denormalize(out * 0.85f);
}
private:
double sampleRate_;
float drive_, tone_, toneAlpha_, lpState_, prevX_;
};
// Fixed-buffer Stereo BBD Chorus (no dynamic reallocations)
class StereoBBDChorus {
public:
enum { kMaxBuf = 4096 };
StereoBBDChorus()
: sampleRate_(44100.0), writePos_(0), phase_(0.0f),
rateHz_(0.65f), mix_(0.0f), lpL_(0.0f), lpR_(0.0f), lpAlpha_(0.3f) {
std::memset(bufL_, 0, sizeof(bufL_));
std::memset(bufR_, 0, sizeof(bufR_));
}
void setSampleRate(double sr) {
sampleRate_ = (sr > 0.0) ? sr : 44100.0;
std::memset(bufL_, 0, sizeof(bufL_));
std::memset(bufR_, 0, sizeof(bufR_));
writePos_ = 0;
lpAlpha_ = 1.0f - std::exp(-2.0f * static_cast<float>(M_PI) * 5200.0f / static_cast<float>(sampleRate_));
}
void setMix(float m) { mix_ = clampf(m, 0.0f, 1.0f); }
void setRate(float hz) { rateHz_ = clampf(hz, 0.1f, 6.0f); }
void process(float inL, float inR, float& outL, float& outR) {
if (mix_ <= 0.001f) { outL = inL; outR = inR; return; }
phase_ += rateHz_ / static_cast<float>(sampleRate_);
if (phase_ >= 1.0f) phase_ -= 1.0f;
const float lfoL = 0.5f + 0.5f * std::sin(2.0f * static_cast<float>(M_PI) * phase_);
const float lfoR = 0.5f + 0.5f * std::sin(2.0f * static_cast<float>(M_PI) * phase_ + static_cast<float>(M_PI));
const float baseDelay = 0.0085f * static_cast<float>(sampleRate_);
const float modDepth  = 0.0065f * static_cast<float>(sampleRate_);
const float wetL = readInterp(bufL_, baseDelay + lfoL * modDepth);
const float wetR = readInterp(bufR_, baseDelay + lfoR * modDepth);
lpL_ += (wetL - lpL_) * lpAlpha_;
lpR_ += (wetR - lpR_) * lpAlpha_;
bufL_[writePos_] = denormalize(inL + lpL_ * 0.18f);
bufR_[writePos_] = denormalize(inR + lpR_ * 0.18f);
writePos_ = (writePos_ + 1) & (kMaxBuf - 1);
outL = denormalize(inL * (1.0f - mix_ * 0.35f) + lpL_ * mix_ * 0.85f);
outR = denormalize(inR * (1.0f - mix_ * 0.35f) + lpR_ * mix_ * 0.85f);
}
private:
float readInterp(const float* buf, float delaySamples) const {
float readPos = static_cast<float>(writePos_) - delaySamples;
while (readPos < 0.0f) readPos += static_cast<float>(kMaxBuf);
const int i0 = static_cast<int>(readPos) & (kMaxBuf - 1);
const int i1 = (i0 + 1) & (kMaxBuf - 1);
const float frac = readPos - std::floor(readPos);
return buf[i0] + (buf[i1] - buf[i0]) * frac;
}
double sampleRate_;
float bufL_[kMaxBuf];
float bufR_[kMaxBuf];
int writePos_;
float phase_, rateHz_, mix_, lpL_, lpR_, lpAlpha_;
};
// Fixed-buffer 8-Mode Stereo Tape Delay (fits inside iBook G4 L2 cache cleanly)
class StereoTapeDelay {
public:
enum { kMaxBuf = 131072 }; // ~2.97s at 44.1kHz
StereoTapeDelay()
: sampleRate_(44100.0), hostBpm_(135.0), writePos_(0), timeIndex_(4),
mix_(0.0f), feedback_(0.42f), lpL_(0.0f), lpR_(0.0f), hpL_(0.0f), hpR_(0.0f),
lpAlpha_(0.2f), hpAlpha_(0.02f) {
std::memset(bufL_, 0, sizeof(bufL_));
std::memset(bufR_, 0, sizeof(bufR_));
}
void setSampleRate(double sr) {
sampleRate_ = (sr > 0.0) ? sr : 44100.0;
std::memset(bufL_, 0, sizeof(bufL_));
std::memset(bufR_, 0, sizeof(bufR_));
writePos_ = 0;
lpAlpha_ = 1.0f - std::exp(-2.0f * static_cast<float>(M_PI) * 2800.0f / static_cast<float>(sampleRate_));
hpAlpha_ = 1.0f - std::exp(-2.0f * static_cast<float>(M_PI) * 140.0f / static_cast<float>(sampleRate_));
delaySmooth_.setSampleRate(sampleRate_);
delaySmooth_.setTimeMs(45.0f);
}
void setMix(float m) { mix_ = clampf(m, 0.0f, 1.0f); }
void setTimeIndex(int idx) { timeIndex_ = clampi(idx, 0, 7); }
void setFeedback(float fb) { feedback_ = clampf(fb, 0.0f, 0.90f); }
void setHostBpm(double bpm) { hostBpm_ = (bpm < 30.0) ? 30.0 : ((bpm > 300.0) ? 300.0 : bpm); }
void process(float inL, float inR, float& outL, float& outR) {
if (mix_ <= 0.001f) { outL = inL; outR = inR; return; }
static const float beatMult[8] = { 0.125f, 0.25f, 0.375f, 0.50f, 0.75f, 1.0f, 1.5f, 2.0f };
const float targetSamples = static_cast<float>((60.0 / hostBpm_) * beatMult[timeIndex_] * sampleRate_);
delaySmooth_.setTarget(clampf(targetSamples, 64.0f, static_cast<float>(kMaxBuf - 8)));
const float dL = delaySmooth_.process();
const float dR = (dL * 1.045f > static_cast<float>(kMaxBuf - 8)) ? static_cast<float>(kMaxBuf - 8) : (dL * 1.045f);
const float tapL = readInterp(bufL_, dL);
const float tapR = readInterp(bufR_, dR);
lpL_ += (tapL - lpL_) * lpAlpha_;
lpR_ += (tapR - lpR_) * lpAlpha_;
hpL_ += (lpL_ - hpL_) * hpAlpha_;
hpR_ += (lpR_ - hpR_) * hpAlpha_;
const float tapeL = fastTanh((lpL_ - hpL_) * 1.25f);
const float tapeR = fastTanh((lpR_ - hpR_) * 1.25f);
bufL_[writePos_] = denormalize(inL + (tapeL * 0.65f + tapeR * 0.35f) * feedback_);
bufR_[writePos_] = denormalize(inR + (tapeR * 0.65f + tapeL * 0.35f) * feedback_);
writePos_ = (writePos_ + 1) & (kMaxBuf - 1);
outL = denormalize(inL + tapeL * mix_ * 0.85f);
outR = denormalize(inR + tapeR * mix_ * 0.85f);
}
private:
float readInterp(const float* buf, float delaySamples) const {
float readPos = static_cast<float>(writePos_) - delaySamples;
while (readPos < 0.0f) readPos += static_cast<float>(kMaxBuf);
const int i0 = static_cast<int>(readPos) & (kMaxBuf - 1);
const int i1 = (i0 + 1) & (kMaxBuf - 1);
const float frac = readPos - std::floor(readPos);
return buf[i0] + (buf[i1] - buf[i0]) * frac;
}
double sampleRate_, hostBpm_;
float bufL_[kMaxBuf];
float bufR_[kMaxBuf];
int writePos_, timeIndex_;
float mix_, feedback_, lpL_, lpR_, hpL_, hpR_, lpAlpha_, hpAlpha_;
OnePoleSmoother delaySmooth_;
};
class AcidFDNReverbPPC {
public:
    enum { kNumLines = 4, kMaxDelay = 4096 };
    void setSampleRate(double sr) {
        sr_ = (sr > 0.0) ? sr : 44100.0;
        const float sc = static_cast<float>(sr_ / 44100.0);
        const int bAp[2] = { 142, 277 };
        for (int i = 0; i < 2; ++i) apLen_[i] = clampi(static_cast<int>(bAp[i] * sc), 8, 511);
        const int bDel[4] = { 1493, 2081, 2753, 3499 };
        for (int i = 0; i < 4; ++i) delLen_[i] = clampi(static_cast<int>(bDel[i] * sc), 32, kMaxDelay - 16);
        reset();
    }
    void reset() {
        std::memset(apBuf_, 0, sizeof(apBuf_)); std::memset(apPos_, 0, sizeof(apPos_));
        std::memset(delBuf_, 0, sizeof(delBuf_)); std::memset(delPos_, 0, sizeof(delPos_));
        std::memset(lp_, 0, sizeof(lp_)); lfoPhase_ = 0.0f;
    }
    void setMix(float m) { mix_ = clampf(m, 0.0f, 1.0f); }
    void setSize(float s) {
        size_ = clampf(s, 0.0f, 1.0f);
        fb_ = 0.72f + size_ * 0.245f;
        damp_ = 0.25f + (1.0f - size_) * 0.35f;
    }
    void process(float inL, float inR, float& outL, float& outR) {
        if (mix_ <= 0.0005f) { outL = inL; outR = inR; return; }
        float mono = 0.5f * (inL + inR);
        for (int a = 0; a < 2; ++a) {
            int p = apPos_[a];
            float d = apBuf_[a][p];
            float v = mono - 0.62f * d;
            apBuf_[a][p] = v;
            mono = d + 0.62f * v;
            if (++p >= apLen_[a]) p = 0;
            apPos_[a] = p;
        }
        lfoPhase_ += 0.95f / static_cast<float>(sr_);
        if (lfoPhase_ >= 1.0f) lfoPhase_ -= 1.0f;
        const float mod = std::sin(lfoPhase_ * 6.2831853f) * 3.0f;
        float t[4];
        for (int i = 0; i < 4; ++i) {
            float off = static_cast<float>(delLen_[i]) + ((i & 1) ? mod : -mod);
            float rIdx = static_cast<float>(delPos_[i]) - off;
            while (rIdx < 0.0f) rIdx += static_cast<float>(kMaxDelay);
            int i0 = static_cast<int>(rIdx) & (kMaxDelay - 1);
            int i1 = (i0 + 1) & (kMaxDelay - 1);
            float fr = rIdx - std::floor(rIdx);
            t[i] = delBuf_[i][i0] + fr * (delBuf_[i][i1] - delBuf_[i][i0]);
        }
        const float h0 = 0.5f * (t[0] + t[1] + t[2] + t[3]);
        const float h1 = 0.5f * (t[0] - t[1] + t[2] - t[3]);
        const float h2 = 0.5f * (t[0] + t[1] - t[2] - t[3]);
        const float h3 = 0.5f * (t[0] - t[1] - t[2] + t[3]);
        const float h[4] = { h0, h1, h2, h3 };
        for (int i = 0; i < 4; ++i) {
            float sig = h[i] * fb_ + ((i < 2) ? mono * 0.42f : -mono * 0.42f);
            lp_[i] += damp_ * (sig - lp_[i]);
            delBuf_[i][delPos_[i]] = denormalize(lp_[i]);
            delPos_[i] = (delPos_[i] + 1) & (kMaxDelay - 1);
        }
        const float wL = (h0 + h2) * 0.55f;
        const float wR = (h1 - h3) * 0.55f;
        outL = denormalize(inL * (1.0f - mix_ * 0.5f) + wL * mix_);
        outR = denormalize(inR * (1.0f - mix_ * 0.5f) + wR * mix_);
    }
private:
    double sr_;
    float mix_, size_, fb_, damp_, lfoPhase_;
    int apLen_[2], apPos_[2];
    float apBuf_[2][512];
    int delLen_[4], delPos_[4];
    float delBuf_[4][kMaxDelay], lp_[4];
};
class TD3MOSynth {
public:
TD3MOSynth() : sampleRate_(44100.0), activeNote_(-1), transposeSemitones_(0.0f), gate_(false), fmEnvMode_(false) {
for (int i = 0; i < 3; ++i) { modDest_[i] = 0; modAmt_[i] = 0.0f; }
}
void setSampleRate(double sr) {
sampleRate_ = (sr > 0.0) ? sr : 44100.0;
osc_.setSampleRate(sampleRate_);
osc2_.setSampleRate(sampleRate_);
lfo_.setSampleRate(sampleRate_);
env_.setSampleRate(sampleRate_);
filter_.setSampleRate(sampleRate_);
drive_.setSampleRate(sampleRate_);
chorus_.setSampleRate(sampleRate_);
delay_.setSampleRate(sampleRate_);
reverb_.setSampleRate(sampleRate_);
cutoffSmooth_.setSampleRate(sampleRate_);
resSmooth_.setSampleRate(sampleRate_);
envModSmooth_.setSampleRate(sampleRate_);
driveSmooth_.setSampleRate(sampleRate_);
subLevelSmooth_.setSampleRate(sampleRate_);
filterFMSmooth_.setSampleRate(sampleRate_);
mufflerSmooth_.setSampleRate(sampleRate_);
toneSmooth_.setSampleRate(sampleRate_);
accentAmtSmooth_.setSampleRate(sampleRate_);
accResBoostSmooth_.setSampleRate(sampleRate_);
masterVolSmooth_.setSampleRate(sampleRate_);
osc2LevelSmooth_.setSampleRate(sampleRate_);
osc2RingSmooth_.setSampleRate(sampleRate_);
chorusMixSmooth_.setSampleRate(sampleRate_);
delayMixSmooth_.setSampleRate(sampleRate_);
delayFbSmooth_.setSampleRate(sampleRate_);
reverbMixSmooth_.setSampleRate(sampleRate_);
mpePitchSmooth_.setSampleRate(sampleRate_);
mpePressureSmooth_.setSampleRate(sampleRate_);
mpeSlideSmooth_.setSampleRate(sampleRate_);
masterVolSmooth_.setImmediate(0.7f);
toneSmooth_.setImmediate(0.5f);
accResBoostSmooth_.setImmediate(0.25f);
}
void noteOn(int midiNote, float velocity, bool slide) {
const float freq = 440.0f * std::pow(2.0f, (midiNote - 69) / 12.0f);
const bool accent = (velocity >= 0.78f);
osc_.noteOn(freq, slide);
osc2_.noteOn(freq, slide);
if (!slide || !gate_) lfo_.noteOn();
if (!slide || !gate_) env_.trigger(accent, false);
else if (accent) env_.trigger(true, true);
activeNote_ = midiNote;
gate_ = true;
}
void noteOff(int midiNote) {
if (midiNote == activeNote_) {
gate_ = false;
osc_.noteOff();
osc2_.noteOff();
}
}
void allNotesOff() {
gate_ = false;
activeNote_ = -1;
osc_.noteOff();
osc2_.noteOff();
}
void setWaveform(int wf) { osc_.setWaveform(wf == 1 ? Oscillator::Square : Oscillator::Saw); }
void setSlideTimeMs(float ms) { osc_.setSlideTimeMs(ms); osc2_.setSlideTimeMs(ms); }
void setLfoWaveform(int wf) { lfo_.setWaveform(wf); }
void setLfoRateHz(float hz) { lfo_.setRateHz(hz); }
void setLfoSyncIndex(int idx) { lfo_.setSyncIndex(idx); }
void setLfoHostBpm(double bpm) { lfo_.setHostBpm(bpm); delay_.setHostBpm(bpm); }
void setLfoRetrig(bool r) { lfo_.setRetrig(r); }
void setModSlot(int slot, int dest, float amount) {
if (slot >= 0 && slot < 3) {
modDest_[slot] = clampi(dest, 0, 10);
modAmt_[slot] = clampf(amount, -1.0f, 1.0f);
}
}
float getLfoOutput() const { return lfo_.getLastOutput(); }
void setOsc2Waveform(int wf) { osc2_.setWaveform(wf); }
void setOsc2Level(float v) { osc2LevelSmooth_.setTarget(clampf(v, 0.0f, 1.0f)); }
void setOsc2Semitones(float s) { osc2_.setSemitones(s); }
void setOsc2FineCents(float c) { osc2_.setFineCents(c); }
void setOsc2Ring(float r) { osc2RingSmooth_.setTarget(clampf(r, 0.0f, 1.0f)); }
void setSubLevel(float v) { subLevelSmooth_.setTarget(clampf(v, 0.0f, 1.0f)); }
void setSubOctave(int oct) { osc_.setSubOctave(oct); }
void setCutoffNorm(float v) { cutoffSmooth_.setTarget(clampf(v, 0.0f, 1.0f)); }
void setResonance(float v) { resSmooth_.setTarget(clampf(v, 0.0f, 1.0f)); }
void setEnvMod(float v) { envModSmooth_.setTarget(clampf(v, 0.0f, 1.0f)); }
void setNormalDecayMs(float ms) { env_.setNormalDecayMs(ms); }
void setAccentDecayMs(float ms) { env_.setAccentDecayMs(ms); }
void setAccentAmount(float v) { accentAmtSmooth_.setTarget(clampf(v, 0.0f, 1.0f)); }
void setAccentResBoost(float v) { accResBoostSmooth_.setTarget(clampf(v, 0.0f, 1.0f)); }
void setFilterFM(float v) { filterFMSmooth_.setTarget(clampf(v, 0.0f, 1.0f)); }
void setFmEnvMode(bool en) { fmEnvMode_ = en; }
void setMuffler(float v) { mufflerSmooth_.setTarget(clampf(v, 0.0f, 1.0f)); }
void setDrive(float v) { driveSmooth_.setTarget(clampf(v, 0.0f, 1.0f)); }
void setTone(float v) { toneSmooth_.setTarget(clampf(v, 0.0f, 1.0f)); }
void setMasterVolume(float v) { masterVolSmooth_.setTarget(clampf(v, 0.0f, 1.5f)); }
void setTransposeSemitones(float st) { transposeSemitones_ = clampf(st, -24.0f, 24.0f); }
void setMPEValues(float p, float pr, float s) { mpePitchSmooth_.setTarget(clampf(p, -48.0f, 48.0f)); mpePressureSmooth_.setTarget(clampf(pr, 0.0f, 1.0f)); mpeSlideSmooth_.setTarget(clampf(s, 0.0f, 1.0f)); }
void setChorusMix(float v) { chorusMixSmooth_.setTarget(clampf(v, 0.0f, 1.0f)); }
void setChorusRate(float hz) { chorus_.setRate(hz); }
void setDelayMix(float v) { delayMixSmooth_.setTarget(clampf(v, 0.0f, 1.0f)); }
void setDelayTimeIndex(int idx) { delay_.setTimeIndex(idx); }
void setDelayFeedback(float v) { delayFbSmooth_.setTarget(clampf(v, 0.0f, 0.90f)); }
void setReverbMix(float m) { reverbMixSmooth_.setTarget(clampf(m, 0.0f, 1.0f)); }
void setReverbSize(float s) { reverb_.setSize(s); }
void processStereoSample(float& outL, float& outR) {
const float lfoVal = lfo_.process();
const float mpePitch = mpePitchSmooth_.process();
const float mpePress = mpePressureSmooth_.process();
const float mpeSlide = mpeSlideSmooth_.process();
float mCut = mpePress * 0.45f, mRes = mpeSlide * 0.32f, mFm = mpeSlide * 0.55f, mEnv = 0.0f;
const float totSt = transposeSemitones_ + mpePitch;
float mPitch1 = fastExp2(totSt * 0.08333333f) - 1.0f;
float mPitch2 = fastExp2(totSt * 0.08333333f) - 1.0f;
float mOsc2Mix = 0.0f, mRing = 0.0f, mDrv = mpePress * 0.55f, mVol = 0.0f;
for (int s = 0; s < 3; ++s) {
const float v = lfoVal * modAmt_[s];
switch (modDest_[s]) {
case 1: mCut     += v * 0.55f; break;
case 2: mRes     += v * 0.50f; break;
case 3: mFm      += v * 0.65f; break;
case 4: mEnv     += v * 0.60f; break;
case 5: mPitch1  += v * 0.25f; break;
case 6: mPitch2  += v * 0.50f; break;
case 7: mOsc2Mix += v * 0.65f; break;
case 8: mRing    += v * 0.65f; break;
case 9: mDrv     += v * 0.55f; break;
case 10: mVol    += v * 0.50f; break;
default: break;
}
}
const float cutNorm   = clampf(cutoffSmooth_.process() + mCut, 0.0f, 1.0f);
const float res       = clampf(resSmooth_.process() + mRes, 0.0f, 1.0f);
const float envMod    = clampf(envModSmooth_.process() + mEnv, 0.0f, 1.0f);
const float drv       = clampf(driveSmooth_.process() + mDrv, 0.0f, 1.0f);
const float subLvl    = subLevelSmooth_.process();
float fmAmt           = clampf(filterFMSmooth_.process() + mFm, 0.0f, 1.0f);
const float muffAmt   = mufflerSmooth_.process();
const float toneAmt   = toneSmooth_.process();
const float accAmt    = accentAmtSmooth_.process();
const float accBoost  = accResBoostSmooth_.process();
const float masterVol = clampf(masterVolSmooth_.process() + mVol, 0.0f, 1.5f);
osc_.setSubLevel(subLvl);
env_.setAccentAmount(accAmt);
env_.setAccentResBoost(accBoost);
const DevilFishEnvelope::Output e = env_.process(gate_);
if (fmEnvMode_) {
fmAmt *= clampf(e.filterEnv * 0.85f + e.sweep * 0.75f, 0.0f, 1.45f);
}
const float osc2Lvl = clampf(osc2LevelSmooth_.process() + mOsc2Mix, 0.0f, 1.0f);
const float osc2Rng = clampf(osc2RingSmooth_.process() + mRing, 0.0f, 1.0f);
const float vco1 = osc_.process(mPitch1);
const float vco2 = osc2_.process(mPitch2);
const float ringSignal = vco1 * vco2 * 1.45f;
const float vco = denormalize(vco1 + vco2 * osc2Lvl * 0.85f + ringSignal * osc2Rng);
const float baseHz = 30.0f * fastExp2(cutNorm * 7.965784f);
const float modOctaves = (envMod * 4.6f * e.filterEnv) + (e.sweep * 1.95f);
const float finalCutoffHz = baseHz * fastExp2(modOctaves);
filter_.setCutoffHz(finalCutoffHz);
filter_.setResonance(clampf(res + e.resBoost, 0.0f, 1.18f));
filter_.setFilterFM(fmAmt);
filter_.setMuffler(muffAmt);
const float filtered = filter_.process(vco, vco);
const float ampOut = filtered * e.ampEnv;
drive_.setDrive(drv);
drive_.setTone(toneAmt);
const float mono = denormalize(drive_.process(ampOut) * masterVol);
chorus_.setMix(chorusMixSmooth_.process());
float chL = mono, chR = mono;
chorus_.process(mono, mono, chL, chR);
delay_.setMix(delayMixSmooth_.process());
delay_.setFeedback(delayFbSmooth_.process());
float dlL = chL, dlR = chR;
delay_.process(chL, chR, dlL, dlR);
reverb_.setMix(reverbMixSmooth_.process());
reverb_.process(dlL, dlR, outL, outR);
}
private:
double sampleRate_;
Oscillator osc_;
SecondaryOscillator osc2_;
LFOEngine lfo_;
DevilFishEnvelope env_;
DiodeLadderFilter filter_;
OverdriveUnit drive_;
StereoBBDChorus chorus_;
StereoTapeDelay delay_;
AcidFDNReverbPPC reverb_;
OnePoleSmoother cutoffSmooth_, resSmooth_, envModSmooth_, driveSmooth_;
OnePoleSmoother subLevelSmooth_, filterFMSmooth_, mufflerSmooth_, toneSmooth_;
OnePoleSmoother accentAmtSmooth_, accResBoostSmooth_, masterVolSmooth_;
OnePoleSmoother osc2LevelSmooth_, osc2RingSmooth_;
OnePoleSmoother chorusMixSmooth_, delayMixSmooth_, delayFbSmooth_, reverbMixSmooth_;
OnePoleSmoother mpePitchSmooth_, mpePressureSmooth_, mpeSlideSmooth_;
int activeNote_;
float transposeSemitones_;
bool gate_;
bool fmEnvMode_;
int modDest_[3];
float modAmt_[3];
};
} // namespace td3mo_ppc
#endif
