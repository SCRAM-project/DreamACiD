#include "WavetableOsc.hpp"
#pragma once

#include <cmath>
#include <algorithm>
#include <array>
#include <vector>
#include <utility>
#include <cstdint>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace td3mo {

    inline float denormalize(float v) noexcept {
        return (std::abs(v) < 1e-24f) ? 0.0f : v;
    }

    inline float fastTanh(float x) noexcept {
        x = std::clamp(x, -4.0f, 4.0f);
        const float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    inline float asymTanh(float x, float bias = 0.08f) noexcept {
        return fastTanh(x + bias) - fastTanh(bias);
    }

    class OnePoleSmoother {
    public:
        void setSampleRate(double sr) noexcept {
            sampleRate_ = (sr > 0.0) ? sr : 44100.0;
            updateCoeff();
        }

        void setTimeMs(float ms) noexcept {
            timeMs_ = std::max(0.0f, ms);
            updateCoeff();
        }

        void setTarget(float t) noexcept { target_ = t; }
        void setImmediate(float v) noexcept { value_ = target_ = v; }

        float process() noexcept {
            value_ += (target_ - value_) * alpha_;
            return denormalize(value_);
        }

    private:
        void updateCoeff() noexcept {
            if (timeMs_ <= 0.001f) {
                alpha_ = 1.0f;
            } else {
                const float tau = timeMs_ * 0.001f;
                alpha_ = 1.0f - std::exp(-1.0f / (tau * static_cast<float>(sampleRate_)));
            }
        }

        double sampleRate_ = 44100.0;
        float timeMs_ = 5.0f;
        float alpha_ = 1.0f;
        float value_ = 0.0f;
        float target_ = 0.0f;
    };

    class Oscillator {
    public:
        enum class Waveform { Saw = 0, Square = 1 };

        void setSampleRate(double sr) noexcept {
            sampleRate_ = (sr > 0.0) ? sr : 44100.0;
            setSlideTimeMs(slideTimeMs_);
            dcAlpha_ = 1.0f - std::exp(-2.0f * static_cast<float>(M_PI) * 8.0f / static_cast<float>(sampleRate_));
        }

        void setSlideTimeMs(float ms) noexcept {
            slideTimeMs_ = std::max(1.0f, ms);
            slideAlpha_ = 1.0f - std::exp(-1.0f / ((slideTimeMs_ * 0.001f) * static_cast<float>(sampleRate_)));
        }

        void setWaveform(Waveform wf) noexcept { waveform_ = wf; }
        void setSubLevel(float lvl) noexcept { subLevel_ = std::clamp(lvl, 0.0f, 1.0f); }
        void setSubOctave(int oct) noexcept { subOctave_ = (oct == -2) ? -2 : -1; }

        void noteOn(float freqHz, bool slide) noexcept {
            targetFreq_ = std::max(10.0f, freqHz);
            if (!slide || !gate_) {
                currentFreq_ = targetFreq_;
                phase_ = 0.0f;
                subCounter_ = 0;
                subState_ = 1.0f;
            }
            gate_ = true;
        }

        void noteOff() noexcept { gate_ = false; }

        float process(float fmMod = 0.0f) noexcept {
            currentFreq_ += (targetFreq_ - currentFreq_) * slideAlpha_;
            const float freq = std::clamp(currentFreq_ * (1.0f + fmMod), 10.0f, static_cast<float>(sampleRate_ * 0.45));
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

            if (waveform_ == Waveform::Saw) {
                mainOut = sawBlep;
            } else {
                const float pw = std::clamp(0.455f - dt * 0.35f, 0.38f, 0.48f);
                float pulse = (phase_ < pw ? 1.0f : -1.0f)
                + polyBlep(phase_, dt)
                - polyBlep(std::fmod(phase_ + (1.0f - pw), 1.0f), dt);

                const float rawShaped = fastTanh((sawBlep + 0.14f) * 6.5f);
                mainOut = pulse * 0.68f + rawShaped * 0.32f;

                dcState_ += (mainOut - dcState_) * dcAlpha_;
                mainOut -= dcState_;
            }

            return denormalize(mainOut + subState_ * subLevel_ * 0.65f);
        }

    private:
        static float polyBlep(float t, float dt) noexcept {
            if (dt <= 0.0f) return 0.0f;
            if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
            if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
            return 0.0f;
        }

        double sampleRate_ = 44100.0;
        float currentFreq_ = 55.0f;
        float targetFreq_ = 55.0f;
        float slideTimeMs_ = 60.0f;
        float slideAlpha_ = 0.001f;
        float phase_ = 0.0f;
        float dcAlpha_ = 0.001f;
        float dcState_ = 0.0f;
        int subCounter_ = 0;
        float subState_ = 1.0f;
        int subOctave_ = -1;
        float subLevel_ = 0.0f;
        Waveform waveform_ = Waveform::Saw;
        bool gate_ = false;
    };
    class SecondaryOscillator {
    public:
        enum class Waveform { Saw = 0, Square = 1, Triangle = 2, Sine = 3 };

        void setSampleRate(double sr) noexcept {
            sampleRate_ = (sr > 0.0) ? sr : 44100.0;
            setSlideTimeMs(slideTimeMs_);
        }

        void setSlideTimeMs(float ms) noexcept {
            slideTimeMs_ = std::max(1.0f, ms);
            slideAlpha_ = 1.0f - std::exp(-1.0f / ((slideTimeMs_ * 0.001f) * static_cast<float>(sampleRate_)));
        }

        void setWaveform(int wf) noexcept {
            waveform_ = static_cast<Waveform>(std::clamp(wf, 0, 3));
        }

        void setSemitones(float semi) noexcept { semitones_ = std::clamp(semi, -24.0f, 24.0f); }
        void setFineCents(float cents) noexcept { fineCents_ = std::clamp(cents, -50.0f, 50.0f); }

        void noteOn(float baseFreqHz, bool slide) noexcept {
            targetBaseFreq_ = std::max(10.0f, baseFreqHz);
            if (!slide || !gate_) {
                currentBaseFreq_ = targetBaseFreq_;
                phase_ = 0.0f;
            }
            gate_ = true;
        }

        void noteOff() noexcept { gate_ = false; }

        float process(float fmMod = 0.0f) noexcept {
            currentBaseFreq_ += (targetBaseFreq_ - currentBaseFreq_) * slideAlpha_;
            const float pitchRatio = std::pow(2.0f, (semitones_ + fineCents_ * 0.01f) / 12.0f);
            const float freq = std::clamp(currentBaseFreq_ * pitchRatio * (1.0f + fmMod), 10.0f, static_cast<float>(sampleRate_ * 0.45));
            const float dt = freq / static_cast<float>(sampleRate_);

            phase_ += dt;
            if (phase_ >= 1.0f) phase_ -= 1.0f;

            float out = 0.0f;
            switch (waveform_) {
                case Waveform::Saw:
                    out = 2.0f * phase_ - 1.0f - polyBlep(phase_, dt);
                    break;
                case Waveform::Square: {
                    const float pw = 0.5f;
                    out = (phase_ < pw ? 1.0f : -1.0f)
                    + polyBlep(phase_, dt)
                    - polyBlep(std::fmod(phase_ + 0.5f, 1.0f), dt);
                    break;
                }
                case Waveform::Triangle:
                    out = 4.0f * std::abs(phase_ - 0.5f) - 1.0f;
                    break;
                case Waveform::Sine:
                    out = std::sin(2.0f * static_cast<float>(M_PI) * phase_);
                    break;
            }
            return denormalize(out);
        }

    private:
        static float polyBlep(float t, float dt) noexcept {
            if (dt <= 0.0f) return 0.0f;
            if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
            if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
            return 0.0f;
        }

        double sampleRate_ = 44100.0;
        float currentBaseFreq_ = 55.0f;
        float targetBaseFreq_ = 55.0f;
        float slideTimeMs_ = 60.0f;
        float slideAlpha_ = 0.001f;
        float phase_ = 0.0f;
        float semitones_ = -12.0f;
        float fineCents_ = 0.0f;
        Waveform waveform_ = Waveform::Sine;
        bool gate_ = false;
    };

    class LFOEngine {
    public:
        enum class Waveform { Sine = 0, Triangle = 1, SawDown = 2, SawUp = 3, Square = 4, SampleHold = 5 };

        void setSampleRate(double sr) noexcept {
            sampleRate_ = (sr > 0.0) ? sr : 44100.0;
        }

        void setWaveform(int wf) noexcept {
            waveform_ = static_cast<Waveform>(std::clamp(wf, 0, 5));
        }

        void setRateHz(float hz) noexcept { rateHz_ = std::clamp(hz, 0.05f, 45.0f); }
        void setSyncIndex(int idx) noexcept { syncIndex_ = std::clamp(idx, 0, 8); }
        void setHostBpm(double bpm) noexcept { hostBpm_ = std::clamp(bpm, 20.0, 300.0); }
        void setRetrig(bool r) noexcept { retrig_ = r; }

        void noteOn() noexcept {
            if (retrig_) {
                phase_ = 0.0f;
                shValue_ = nextRandom();
            }
        }

        float process() noexcept {
            float freq = rateHz_;
            if (syncIndex_ > 0) {
                static constexpr float mults[9] = { 1.0f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 3.0f, 6.0f };
                freq = static_cast<float>(hostBpm_ / 60.0) * mults[syncIndex_];
            }

            const float dt = std::clamp(freq / static_cast<float>(sampleRate_), 0.0f, 0.45f);
            phase_ += dt;
            if (phase_ >= 1.0f) {
                phase_ -= 1.0f;
                shValue_ = nextRandom();
            }

            float out = 0.0f;
            switch (waveform_) {
                case Waveform::Sine:
                    out = std::sin(2.0f * static_cast<float>(M_PI) * phase_);
                    break;
                case Waveform::Triangle:
                    out = 4.0f * std::abs(phase_ - 0.5f) - 1.0f;
                    break;
                case Waveform::SawDown:
                    out = 1.0f - 2.0f * phase_;
                    break;
                case Waveform::SawUp:
                    out = 2.0f * phase_ - 1.0f;
                    break;
                case Waveform::Square:
                    out = (phase_ < 0.5f) ? 1.0f : -1.0f;
                    break;
                case Waveform::SampleHold:
                    out = shValue_;
                    break;
            }
            lastOut_ = denormalize(out);
            return lastOut_;
        }

        float getLastOutput() const noexcept { return lastOut_; }

    private:
        float nextRandom() noexcept {
            rngState_ = rngState_ * 1664525u + 1013904223u;
            return (static_cast<float>(rngState_ >> 8) / 8388608.0f) - 1.0f;
        }

        double sampleRate_ = 44100.0;
        double hostBpm_ = 135.0;
        float rateHz_ = 2.5f;
        int syncIndex_ = 0;
        bool retrig_ = false;
        float phase_ = 0.0f;
        float shValue_ = 0.0f;
        float lastOut_ = 0.0f;
        uint32_t rngState_ = 0x12345678u;
        Waveform waveform_ = Waveform::Sine;
    };

    class DevilFishEnvelope {
    public:
        void setSampleRate(double sr) noexcept {
            sampleRate_ = (sr > 0.0) ? sr : 44100.0;
            updateCoeffs();
        }

        void setNormalDecayMs(float ms) noexcept { normalDecayMs_ = std::clamp(ms, 15.0f, 3000.0f); updateCoeffs(); }
        void setAccentDecayMs(float ms) noexcept { accentDecayMs_ = std::clamp(ms, 15.0f, 2000.0f); updateCoeffs(); }
        void setAccentAmount(float amt) noexcept { accentAmount_ = std::clamp(amt, 0.0f, 1.0f); }
        void setAccentResBoost(float boost) noexcept { accentResBoost_ = std::clamp(boost, 0.0f, 1.0f); }

        void trigger(bool accent, bool slide = false) noexcept {
            isAccent_ = accent;
            if (!slide) {
                env_ = 1.0f;
                attackSmooth_ = 0.0f;
            } else {
                env_ = std::max(env_, 0.85f);
            }
            if (accent) {
                const float boost = (0.65f + 0.55f * accentCap_) * accentAmount_;
                accentCap_ = std::min(1.6f, accentCap_ + 0.55f * accentAmount_);
                sweep_ = std::min(1.85f, sweep_ + boost);
            }
        }

        void release() noexcept {}

        struct Output {
            float filterEnv;
            float ampEnv;
            float sweep;
            float resBoost;
        };

        Output process(bool gate) noexcept {
            const float atkCoeff = isAccent_ ? accentAttackCoeff_ : normalAttackCoeff_;
            attackSmooth_ += (1.0f - attackSmooth_) * atkCoeff;

            const float baseDecay = isAccent_ ? accentCoeff_ : normalCoeff_;
            const float dynamicDecay = std::pow(baseDecay, 1.0f + sweep_ * 0.28f);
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
            const float resBoost = std::min(0.58f, baseResBoost + extraBoost);

            return {
                denormalize(shapedEnv),
                denormalize(std::min(1.65f, vca_)),
                denormalize(sweep_),
                denormalize(resBoost)
            };
        }

    private:
        void updateCoeffs() noexcept {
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

        double sampleRate_ = 44100.0;
        float normalDecayMs_ = 250.0f;
        float accentDecayMs_ = 120.0f;
        float accentAmount_ = 0.5f;
        float accentResBoost_ = 0.25f;

        float normalCoeff_ = 0.999f;
        float accentCoeff_ = 0.998f;
        float sweepCoeff_ = 0.999f;
        float capDischargeCoeff_ = 0.9995f;
        float normalAttackCoeff_ = 0.02f;
        float accentAttackCoeff_ = 0.05f;
        float vcaAttackCoeff_ = 0.03f;
        float releaseCoeff_ = 0.99f;

        float env_ = 0.0f;
        float attackSmooth_ = 0.0f;
        float vca_ = 0.0f;
        float sweep_ = 0.0f;
        float accentCap_ = 0.0f;
        bool isAccent_ = false;
    };

    class DiodeLadderFilter {
    public:
        void setSampleRate(double sr) noexcept {
            sampleRate_ = (sr > 0.0) ? sr : 44100.0;
            hpAlpha_ = 1.0f - std::exp(-2.0f * static_cast<float>(M_PI) * 24.0f / (static_cast<float>(sampleRate_) * 4.0f));
        }

        void setCutoffHz(float hz) noexcept { cutoffHz_ = std::clamp(hz, 20.0f, 18500.0f); }
        void setResonance(float r) noexcept { resonance_ = std::clamp(r, 0.0f, 1.18f); }
        void setFilterFM(float fm) noexcept { filterFM_ = std::clamp(fm, 0.0f, 1.0f); }
        void setMuffler(float m) noexcept { muffler_ = std::clamp(m, 0.0f, 1.0f); }

        float process(float input, float vcoRaw) noexcept {
            constexpr int kOS = 4;
            const float osRate = static_cast<float>(sampleRate_) * kOS;
            const float fmCurve = filterFM_ * filterFM_ * 8.5f + filterFM_ * 1.5f;
            const float fmWave = fastTanh(vcoRaw * (1.0f + filterFM_ * 3.2f));
            const float modCutoff = std::clamp(cutoffHz_ * std::max(0.05f, 1.0f + fmCurve * fmWave), 18.0f, osRate * 0.46f);
            const float g = std::tan(static_cast<float>(M_PI) * modCutoff / osRate);
            const float G = g / (1.0f + g);

            const float k = resonance_ * 3.92f;
            const float bassComp = 1.0f + resonance_ * 0.42f;

            float acc = 0.0f;
            for (int i = 0; i < kOS; ++i) {
                const float G2 = G * G;
                const float G3 = G2 * G;
                const float G4 = G2 * G2;

                const float S = G3 * s_[0] + G2 * s_[1] + G * s_[2] + s_[3];

                fbHpState_ += (S - fbHpState_) * hpAlpha_;
                const float S_hp = S - fbHpState_ * 0.65f;

                const float fbClipped = asymTanh(k * S_hp * 0.72f, 0.06f) * 1.38f;
                float u = (input * bassComp - fbClipped) / (1.0f + k * G4);

                if (muffler_ > 0.001f) {
                    const float drive = 1.0f + muffler_ * 3.4f;
                    u = asymTanh(u * drive, 0.07f) / (1.0f + muffler_ * 1.45f);
                }

                for (size_t st = 0; st < 4; ++st) {
                    const float stageSat = asymTanh(u * 1.08f, 0.04f) * 0.925f;
                    const float v = G * (stageSat - s_[st]);
                    const float y = v + s_[st];
                    s_[st] = denormalize(y + v);
                    u = y;
                }
                acc += u;
            }
            return denormalize(acc * 0.25f);
        }

    private:
        double sampleRate_ = 44100.0;
        float cutoffHz_ = 600.0f;
        float resonance_ = 0.2f;
        float filterFM_ = 0.0f;
        float muffler_ = 0.0f;
        float hpAlpha_ = 0.001f;
        float fbHpState_ = 0.0f;
        std::array<float, 4> s_{0.0f, 0.0f, 0.0f, 0.0f};
    };

    class OverdriveUnit {
    public:
        void setSampleRate(double sr) noexcept {
            sampleRate_ = (sr > 0.0) ? sr : 44100.0;
            toneAlpha_ = 1.0f - std::exp(-2.0f * static_cast<float>(M_PI) * 1200.0f / static_cast<float>(sampleRate_));
        }

        void setDrive(float d) noexcept { drive_ = std::clamp(d, 0.0f, 1.0f); }
        void setTone(float t) noexcept { tone_ = std::clamp(t, 0.0f, 1.0f); }

        float process(float x) noexcept {
            if (drive_ <= 0.001f) return x;
            const float gain = 1.0f + drive_ * 18.0f;
            const float clipped = asymTanh(x * gain, 0.09f);
            lpState_ += (clipped - lpState_) * toneAlpha_;
            const float hp = clipped - lpState_;
            const float out = lpState_ * (1.0f - tone_) + hp * tone_ * 1.4f;
            return denormalize(out * 0.85f);
        }

    private:
        double sampleRate_ = 44100.0;
        float drive_ = 0.0f;
        float tone_ = 0.5f;
        float toneAlpha_ = 0.15f;
        float lpState_ = 0.0f;
    };
    class StereoBBDChorus {
    public:
        void setSampleRate(double sr) noexcept {
            sampleRate_ = (sr > 0.0) ? sr : 44100.0;
            const size_t maxSamples = static_cast<size_t>(sampleRate_ * 0.06) + 8;
            bufL_.assign(maxSamples, 0.0f);
            bufR_.assign(maxSamples, 0.0f);
            writePos_ = 0;
            lpAlpha_ = 1.0f - std::exp(-2.0f * static_cast<float>(M_PI) * 5200.0f / static_cast<float>(sampleRate_));
        }

        void setMix(float m) noexcept { mix_ = std::clamp(m, 0.0f, 1.0f); }
        void setRate(float hz) noexcept { rateHz_ = std::clamp(hz, 0.1f, 6.0f); }

        std::pair<float, float> process(float inL, float inR) noexcept {
            if (mix_ <= 0.001f || bufL_.empty()) return { inL, inR };

            const float dt = rateHz_ / static_cast<float>(sampleRate_);
            phase_ += dt;
            if (phase_ >= 1.0f) phase_ -= 1.0f;

            const float lfoL = 0.5f + 0.5f * std::sin(2.0f * static_cast<float>(M_PI) * phase_);
            const float lfoR = 0.5f + 0.5f * std::sin(2.0f * static_cast<float>(M_PI) * phase_ + static_cast<float>(M_PI));

            const float baseDelay = 0.0085f * static_cast<float>(sampleRate_);
            const float modDepth  = 0.0065f * static_cast<float>(sampleRate_);

            const float dL = baseDelay + lfoL * modDepth;
            const float dR = baseDelay + lfoR * modDepth;

            const float wetL = readInterp(bufL_, dL);
            const float wetR = readInterp(bufR_, dR);

            lpL_ += (wetL - lpL_) * lpAlpha_;
            lpR_ += (wetR - lpR_) * lpAlpha_;

            bufL_[writePos_] = denormalize(inL + lpL_ * 0.18f);
            bufR_[writePos_] = denormalize(inR + lpR_ * 0.18f);
            writePos_ = (writePos_ + 1) % bufL_.size();

            const float outL = inL * (1.0f - mix_ * 0.35f) + lpL_ * mix_ * 0.85f;
            const float outR = inR * (1.0f - mix_ * 0.35f) + lpR_ * mix_ * 0.85f;
            return { denormalize(outL), denormalize(outR) };
        }

    private:
        float readInterp(const std::vector<float>& buf, float delaySamples) const noexcept {
            const size_t n = buf.size();
            float readPos = static_cast<float>(writePos_) - delaySamples;
            while (readPos < 0.0f) readPos += static_cast<float>(n);
            const size_t i0 = static_cast<size_t>(readPos) % n;
            const size_t i1 = (i0 + 1) % n;
            const float frac = readPos - std::floor(readPos);
            return buf[i0] + (buf[i1] - buf[i0]) * frac;
        }

        double sampleRate_ = 44100.0;
        std::vector<float> bufL_;
        std::vector<float> bufR_;
        size_t writePos_ = 0;
        float phase_ = 0.0f;
        float rateHz_ = 0.65f;
        float mix_ = 0.0f;
        float lpL_ = 0.0f;
        float lpR_ = 0.0f;
        float lpAlpha_ = 0.3f;
    };

    class StereoTapeDelay {
    public:
        void setSampleRate(double sr) noexcept {
            sampleRate_ = (sr > 0.0) ? sr : 44100.0;
            const size_t maxSamples = static_cast<size_t>(sampleRate_ * 2.5) + 8;
            bufL_.assign(maxSamples, 0.0f);
            bufR_.assign(maxSamples, 0.0f);
            writePos_ = 0;
            lpAlpha_ = 1.0f - std::exp(-2.0f * static_cast<float>(M_PI) * 2800.0f / static_cast<float>(sampleRate_));
            hpAlpha_ = 1.0f - std::exp(-2.0f * static_cast<float>(M_PI) * 140.0f / static_cast<float>(sampleRate_));
            delaySmooth_.setSampleRate(sampleRate_);
            delaySmooth_.setTimeMs(45.0f);
        }

        void setMix(float m) noexcept { mix_ = std::clamp(m, 0.0f, 1.0f); }
        void setTimeIndex(int idx) noexcept { timeIndex_ = std::clamp(idx, 0, 7); }
        void setFeedback(float fb) noexcept { feedback_ = std::clamp(fb, 0.0f, 0.90f); }
        void setHostBpm(double bpm) noexcept { hostBpm_ = std::clamp(bpm, 30.0, 300.0); }

        std::pair<float, float> process(float inL, float inR) noexcept {
            if (mix_ <= 0.001f || bufL_.empty()) return { inL, inR };

            static constexpr float beatMult[8] = { 0.125f, 0.25f, 0.375f, 0.50f, 0.75f, 1.0f, 1.5f, 2.0f };
            const float targetSamples = static_cast<float>((60.0 / hostBpm_) * beatMult[timeIndex_] * sampleRate_);
            delaySmooth_.setTarget(std::clamp(targetSamples, 64.0f, static_cast<float>(bufL_.size() - 4)));
            const float dL = delaySmooth_.process();
            const float dR = std::min(static_cast<float>(bufR_.size() - 4), dL * 1.045f);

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
            writePos_ = (writePos_ + 1) % bufL_.size();

            return {
                denormalize(inL + tapeL * mix_ * 0.85f),
                denormalize(inR + tapeR * mix_ * 0.85f)
            };
        }

    private:
        float readInterp(const std::vector<float>& buf, float delaySamples) const noexcept {
            const size_t n = buf.size();
            float readPos = static_cast<float>(writePos_) - delaySamples;
            while (readPos < 0.0f) readPos += static_cast<float>(n);
            const size_t i0 = static_cast<size_t>(readPos) % n;
            const size_t i1 = (i0 + 1) % n;
            const float frac = readPos - std::floor(readPos);
            return buf[i0] + (buf[i1] - buf[i0]) * frac;
        }

        double sampleRate_ = 44100.0;
        double hostBpm_ = 135.0;
        std::vector<float> bufL_;
        std::vector<float> bufR_;
        size_t writePos_ = 0;
        int timeIndex_ = 4;
        float mix_ = 0.0f;
        float feedback_ = 0.42f;
        float lpL_ = 0.0f, lpR_ = 0.0f;
        float hpL_ = 0.0f, hpR_ = 0.0f;
        float lpAlpha_ = 0.2f;
        float hpAlpha_ = 0.02f;
        OnePoleSmoother delaySmooth_;
    };
    class AcidFDNReverb {
    public:
        static constexpr int kNumLines = 8;
        static constexpr int kMaxDelay = 8192;

        void setSampleRate(double sr) noexcept {
            sr_ = (sr > 0.0) ? sr : 44100.0;
            const float scale = static_cast<float>(sr_ / 44100.0);
            const int baseAp[4] = { 142, 107, 379, 277 };
            for (int i = 0; i < 4; ++i)
                apLen_[i] = std::min(511, std::max(8, static_cast<int>(baseAp[i] * scale)));
            const int baseDel[kNumLines] = { 1493, 1789, 2081, 2411, 2753, 3119, 3499, 3911 };
            for (int i = 0; i < kNumLines; ++i)
                delLen_[i] = std::min(kMaxDelay - 16, std::max(32, static_cast<int>(baseDel[i] * scale)));
            reset();
        }

        void reset() noexcept {
            std::memset(apBuf_, 0, sizeof(apBuf_));
            std::memset(apPos_, 0, sizeof(apPos_));
            std::memset(delBuf_, 0, sizeof(delBuf_));
            std::memset(delPos_, 0, sizeof(delPos_));
            std::memset(lpState_, 0, sizeof(lpState_));
            lfoPhase_ = 0.0f;
        }

        void setMix(float m) noexcept { mix_ = std::clamp(m, 0.0f, 1.0f); }
        void setSize(float s) noexcept {
            size_ = std::clamp(s, 0.0f, 1.0f);
            feedback_ = 0.76f + size_ * 0.215f;
            damp_ = 0.25f + (1.0f - size_) * 0.35f;
        }

        inline std::pair<float, float> process(float inL, float inR) noexcept {
            if (mix_ <= 0.0005f) return { inL, inR };
            float mono = 0.5f * (inL + inR);
            for (int a = 0; a < 4; ++a) {
                int p = apPos_[a];
                float delayed = apBuf_[a][p];
                float v = mono - 0.62f * delayed;
                apBuf_[a][p] = v;
                mono = delayed + 0.62f * v;
                if (++p >= apLen_[a]) p = 0;
                apPos_[a] = p;
            }
            lfoPhase_ += 0.95f / static_cast<float>(sr_);
            if (lfoPhase_ >= 1.0f) lfoPhase_ -= 1.0f;
            const float mod = std::sin(lfoPhase_ * 6.2831853f) * 3.5f;

            float taps[kNumLines];
            for (int i = 0; i < kNumLines; ++i) {
                float offset = static_cast<float>(delLen_[i]) + ((i & 1) ? mod : -mod);
                float readIdx = static_cast<float>(delPos_[i]) - offset;
                while (readIdx < 0.0f) readIdx += static_cast<float>(kMaxDelay);
                int i0 = static_cast<int>(readIdx) & (kMaxDelay - 1);
                int i1 = (i0 + 1) & (kMaxDelay - 1);
                float frac = readIdx - std::floor(readIdx);
                taps[i] = delBuf_[i][i0] + frac * (delBuf_[i][i1] - delBuf_[i][i0]);
            }
            float h[kNumLines], h2[kNumLines];
            for (int i = 0; i < 8; i += 2) { h[i] = taps[i] + taps[i + 1]; h[i + 1] = taps[i] - taps[i + 1]; }
            for (int i = 0; i < 8; i += 4) {
                h2[i] = h[i] + h[i + 2]; h2[i + 1] = h[i + 1] + h[i + 3];
                h2[i + 2] = h[i] - h[i + 2]; h2[i + 3] = h[i + 1] - h[i + 3];
            }
            constexpr float invSqrt8 = 0.35355339f;
            for (int i = 0; i < 4; ++i) {
                taps[i]     = (h2[i] + h2[i + 4]) * invSqrt8;
                taps[i + 4] = (h2[i] - h2[i + 4]) * invSqrt8;
            }
            for (int i = 0; i < kNumLines; ++i) {
                float sig = taps[i] * feedback_ + ((i < 4) ? mono * 0.68f : -mono * 0.68f);
                lpState_[i] += damp_ * (sig - lpState_[i]);
                delBuf_[i][delPos_[i]] = denormalize(lpState_[i]);
                delPos_[i] = (delPos_[i] + 1) & (kMaxDelay - 1);
            }
            const float wetL = (taps[0] + taps[2] - taps[4] + taps[6]) * 0.88f;
            const float wetR = (taps[1] - taps[3] + taps[5] + taps[7]) * 0.88f;
            return {
                denormalize(inL * (1.0f - mix_ * 0.5f) + wetL * mix_),
                denormalize(inR * (1.0f - mix_ * 0.5f) + wetR * mix_)
            };
        }

    private:
        double sr_ = 44100.0;
        float mix_ = 0.0f, size_ = 0.65f, feedback_ = 0.88f, damp_ = 0.35f, lfoPhase_ = 0.0f;
        int apLen_[4]{}, apPos_[4]{};
        float apBuf_[4][512]{};
        int delLen_[kNumLines]{}, delPos_[kNumLines]{};
        float delBuf_[kNumLines][kMaxDelay]{}, lpState_[kNumLines]{};
    };

    class TD3MOSynth {
    public:
        void setSampleRate(double sr) noexcept {
            sampleRate_ = (sr > 0.0) ? sr : 44100.0;
            osc_.setSampleRate(sampleRate_);
            osc2_.setSampleRate(sampleRate_);
            osc3_.setSampleRate(sampleRate_);
            osc4_.setSampleRate(sampleRate_);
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

        void noteOn(int midiNote, float velocity, bool slide = false) noexcept {
            const float freq = 440.0f * std::pow(2.0f, (midiNote - 69) / 12.0f);
            const bool accent = (velocity >= 0.78f);
            osc_.noteOn(freq, slide);
            osc2_.noteOn(freq, slide);
            osc3_.noteOn(freq, slide);
            osc4_.noteOn(freq, slide);
            if (!slide || !gate_) lfo_.noteOn();
            if (!slide || !gate_) {
                env_.trigger(accent, false);
            } else if (accent) {
                env_.trigger(true, true);
            }
            activeNote_ = midiNote;
            gate_ = true;
        }

        void noteOff(int midiNote) noexcept {
            if (midiNote == activeNote_) {
                gate_ = false;
                osc_.noteOff();
                osc2_.noteOff();
            osc3_.noteOff();
            osc4_.noteOff();
                env_.release();
            }
        }

        void allNotesOff() noexcept {
            gate_ = false;
            activeNote_ = -1;
            osc_.noteOff();
            osc2_.noteOff();
            osc3_.noteOff();
            osc4_.noteOff();
            env_.release();
        }

        void setWaveform(int wf) noexcept {
            osc_.setWaveform(wf == 1 ? Oscillator::Waveform::Square : Oscillator::Waveform::Saw);
        }
        void setSlideTimeMs(float ms) noexcept { osc_.setSlideTimeMs(ms); osc2_.setSlideTimeMs(ms); osc3_.setSlideTimeMs(ms); osc4_.setSlideTimeMs(ms); }
        void setLfoWaveform(int wf) noexcept { lfo_.setWaveform(wf); }
        void setLfoRateHz(float hz) noexcept { lfo_.setRateHz(hz); }
        void setLfoSyncIndex(int idx) noexcept { lfo_.setSyncIndex(idx); }
        void setLfoHostBpm(double bpm) noexcept { lfo_.setHostBpm(bpm); delay_.setHostBpm(bpm); }
        void setLfoRetrig(bool r) noexcept { lfo_.setRetrig(r); }

        void setModSlot(int slot, int dest, float amount) noexcept {
            if (slot >= 0 && slot < 3) {
                modDest_[slot] = std::clamp(dest, 0, 16);
                modAmt_[slot] = std::clamp(amount, -1.0f, 1.0f);
            }
        }
        float getLfoOutput() const noexcept { return lfo_.getLastOutput(); }

        void setOsc2Waveform(int wf) noexcept { osc2_.setWaveform(wf); }
        void setOsc2Level(float v) noexcept { osc2LevelSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setOsc2Semitones(float s) noexcept { osc2_.setSemitones(s); }
        void setOsc2FineCents(float c) noexcept { osc2_.setFineCents(c); }
        void setOsc2Ring(float r) noexcept { osc2RingSmooth_.setTarget(std::clamp(r, 0.0f, 1.0f)); }
        bool loadOsc3Wavetable(const std::string& p) { return osc3_.loadSerumWav(p); }
        int getOsc3NumFrames() const noexcept { return osc3_.getNumFrames(); }
        float getOsc3MorphPos() const noexcept { return osc3_.getLastMorphPos(); }
        void getOsc3FramePreview(float mPos, float* dst, int n) const noexcept { osc3_.getFramePreview(mPos, dst, n); }
        void setOsc3Level(float v) noexcept { osc3LevelSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setOsc3MorphPos(float p) noexcept { osc3MorphSmooth_.setTarget(std::clamp(p, 0.0f, 1.0f)); }
        void setOsc3Semitones(float s) noexcept { osc3_.setSemitones(s); }
                void setOsc3FineCents(float c) noexcept { osc3_.setFineCents(c); }

        // --- OSC 4: Second Serum Wavetable Oscillator ---
        bool loadOsc4Wavetable(const std::string& p) { return osc4_.loadSerumWav(p); }
        int getOsc4NumFrames() const noexcept { return osc4_.getNumFrames(); }
        float getOsc4MorphPos() const noexcept { return osc4_.getLastMorphPos(); }
        void getOsc4FramePreview(float mPos, float* dst, int n) const noexcept { osc4_.getFramePreview(mPos, dst, n); }
        void setOsc4Level(float v) noexcept { osc4LevelSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setOsc4MorphPos(float p) noexcept { osc4MorphSmooth_.setTarget(std::clamp(p, 0.0f, 1.0f)); }
        void setOsc4Semitones(float s) noexcept { osc4_.setSemitones(s); }
        void setOsc4FineCents(float c) noexcept { osc4_.setFineCents(c); }

        void setSubLevel(float v) noexcept { subLevelSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setSubOctave(int oct) noexcept { osc_.setSubOctave(oct); }
        void setCutoffNorm(float v) noexcept { cutoffSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setResonance(float v) noexcept { resSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setEnvMod(float v) noexcept { envModSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setNormalDecayMs(float ms) noexcept { env_.setNormalDecayMs(ms); }
        void setAccentDecayMs(float ms) noexcept { env_.setAccentDecayMs(ms); }
        void setAccentAmount(float v) noexcept { accentAmtSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setAccentResBoost(float v) noexcept { accResBoostSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setFilterFM(float v) noexcept { filterFMSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setFmEnvMode(bool en) noexcept { fmEnvMode_ = en; }
        void setMuffler(float v) noexcept { mufflerSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setDrive(float v) noexcept { driveSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setTone(float v) noexcept { toneSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setMasterVolume(float v) noexcept { masterVolSmooth_.setTarget(std::clamp(v, 0.0f, 1.5f)); }
        void setTransposeSemitones(float st) noexcept { transposeSemitones_ = std::clamp(st, -24.0f, 24.0f); }
        void setMPEValues(float pitchSemis, float pressure, float slideCC74) noexcept {
            mpePitchSmooth_.setTarget(std::clamp(pitchSemis, -48.0f, 48.0f));
            mpePressureSmooth_.setTarget(std::clamp(pressure, 0.0f, 1.0f));
            mpeSlideSmooth_.setTarget(std::clamp(slideCC74, 0.0f, 1.0f));
        }

        void setChorusMix(float v) noexcept { chorusMixSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setChorusRate(float hz) noexcept { chorus_.setRate(hz); }
        void setDelayMix(float v) noexcept { delayMixSmooth_.setTarget(std::clamp(v, 0.0f, 1.0f)); }
        void setDelayTimeIndex(int idx) noexcept { delay_.setTimeIndex(idx); }
        void setDelayFeedback(float v) noexcept { delayFbSmooth_.setTarget(std::clamp(v, 0.0f, 0.90f)); }
        void setReverbMix(float m) noexcept { reverbMixSmooth_.setTarget(std::clamp(m, 0.0f, 1.0f)); }
        void setReverbSize(float s) noexcept { reverb_.setSize(s); }

        std::pair<float, float> processStereoSample() noexcept {
            const float lfoVal = lfo_.process();
            const float mpePitch = mpePitchSmooth_.process();
            const float mpePress = mpePressureSmooth_.process();
            const float mpeSlide = mpeSlideSmooth_.process();

            float mCut = mpePress * 0.45f;
            float mRes = mpeSlide * 0.32f;
            float mFm  = mpeSlide * 0.55f;
            float mEnv = 0.0f;
            const float totalSemis = transposeSemitones_ + mpePitch;
            float mPitch1 = std::exp2f(totalSemis / 12.0f) - 1.0f;
            float mPitch2 = std::exp2f(totalSemis / 12.0f) - 1.0f;
            float mPitch3 = std::exp2f(totalSemis / 12.0f) - 1.0f;
            float mOsc2Mix = 0.0f, mRing = 0.0f;
            float mPitch4 = std::exp2f(totalSemis / 12.0f) - 1.0f;
            float mWtPos = mpeSlide * 0.45f, mWtMix = 0.0f;
            float mWt4Pos = mpeSlide * 0.45f, mWt4Mix = 0.0f;
            float mDrv = mpePress * 0.55f;
            float mVol = 0.0f;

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
                    case 11: mWtPos  += v * 0.75f; break;
                    case 12: mPitch3 += v * 0.50f; break;
                    case 13: mWtMix  += v * 0.65f; break;
                    case 14: mWt4Pos += v * 0.75f; break;
                    case 15: mPitch4 += v * 0.50f; break;
                    case 16: mWt4Mix += v * 0.65f; break;
                    default: break;
                }
            }

            const float cutNorm   = std::clamp(cutoffSmooth_.process() + mCut, 0.0f, 1.0f);
            const float res       = std::clamp(resSmooth_.process() + mRes, 0.0f, 1.0f);
            const float envMod    = std::clamp(envModSmooth_.process() + mEnv, 0.0f, 1.0f);
            const float drv       = std::clamp(driveSmooth_.process() + mDrv, 0.0f, 1.0f);
            const float subLvl    = subLevelSmooth_.process();
            float fmAmt           = std::clamp(filterFMSmooth_.process() + mFm, 0.0f, 1.0f);
            const float muffAmt   = mufflerSmooth_.process();
            const float toneAmt   = toneSmooth_.process();
            const float accAmt    = accentAmtSmooth_.process();
            const float accBoost  = accResBoostSmooth_.process();
            const float masterVol = std::clamp(masterVolSmooth_.process() + mVol, 0.0f, 1.5f);

            osc_.setSubLevel(subLvl);
            env_.setAccentAmount(accAmt);
            env_.setAccentResBoost(accBoost);

            const auto e = env_.process(gate_);
            if (fmEnvMode_) {
                fmAmt *= std::clamp(e.filterEnv * 0.85f + e.sweep * 0.75f, 0.0f, 1.45f);
            }
            const float osc2Lvl = std::clamp(osc2LevelSmooth_.process() + mOsc2Mix, 0.0f, 1.0f);
            const float osc2Rng = std::clamp(osc2RingSmooth_.process() + mRing, 0.0f, 1.0f);
            const float vco1 = osc_.process(mPitch1);
            const float vco2 = osc2_.process(mPitch2);
            const float ringSignal = vco1 * vco2 * 1.45f;
            const float osc3Lvl = std::clamp(osc3LevelSmooth_.process() + mWtMix, 0.0f, 1.0f);
            osc3_.setMorphPos(osc3MorphSmooth_.process());
            const float vco3 = (osc3Lvl > 0.0001f) ? osc3_.process(mPitch3, mWtPos) : 0.0f;
            const float osc4Lvl = std::clamp(osc4LevelSmooth_.process() + mWt4Mix, 0.0f, 1.0f);
            osc4_.setMorphPos(osc4MorphSmooth_.process());
            const float vco4 = (osc4Lvl > 0.0001f) ? osc4_.process(mPitch4, mWt4Pos) : 0.0f;
            const float vco = denormalize(vco1 + vco2 * osc2Lvl * 0.85f + vco3 * osc3Lvl * 0.85f + vco4 * osc4Lvl * 0.85f + ringSignal * osc2Rng);

            const float baseHz = 30.0f * std::exp2f(cutNorm * 7.965784f);
            const float modOctaves = (envMod * 4.6f * e.filterEnv) + (e.sweep * 1.95f);
            const float finalCutoffHz = baseHz * std::exp2f(modOctaves);

            filter_.setCutoffHz(finalCutoffHz);
            filter_.setResonance(std::min(1.18f, res + e.resBoost));
            filter_.setFilterFM(fmAmt);
            filter_.setMuffler(muffAmt);

            const float filtered = filter_.process(vco, vco);
            const float cleanGate = (e.ampEnv > 0.0005f) ? e.ampEnv : 0.0f;
            const float ampOut = filtered * cleanGate;

            drive_.setDrive(drv);
            drive_.setTone(toneAmt);
            const float mono = denormalize(drive_.process(ampOut) * masterVol);

            chorus_.setMix(chorusMixSmooth_.process());
            auto [chL, chR] = chorus_.process(mono, mono);

            delay_.setMix(delayMixSmooth_.process());
            delay_.setFeedback(delayFbSmooth_.process());
            auto [dlL, dlR] = delay_.process(chL, chR);
            reverb_.setMix(reverbMixSmooth_.process());
            return reverb_.process(dlL, dlR);
        }

    private:
        double sampleRate_ = 44100.0;
        Oscillator osc_;
        SecondaryOscillator osc2_;
        WavetableOscillator osc3_, osc4_;
        OnePoleSmoother osc3LevelSmooth_, osc3MorphSmooth_, osc4LevelSmooth_, osc4MorphSmooth_;
        LFOEngine lfo_;
        DevilFishEnvelope env_;
        DiodeLadderFilter filter_;
        OverdriveUnit drive_;
        StereoBBDChorus chorus_;
        StereoTapeDelay delay_;
        AcidFDNReverb reverb_;

        OnePoleSmoother cutoffSmooth_;
        OnePoleSmoother resSmooth_;
        OnePoleSmoother envModSmooth_;
        OnePoleSmoother driveSmooth_;
        OnePoleSmoother subLevelSmooth_;
        OnePoleSmoother filterFMSmooth_;
        OnePoleSmoother mufflerSmooth_;
        OnePoleSmoother toneSmooth_;
        OnePoleSmoother accentAmtSmooth_;
        OnePoleSmoother accResBoostSmooth_;
        OnePoleSmoother masterVolSmooth_;
        OnePoleSmoother osc2LevelSmooth_;
        OnePoleSmoother osc2RingSmooth_;
        OnePoleSmoother chorusMixSmooth_;
        OnePoleSmoother delayMixSmooth_;
        OnePoleSmoother delayFbSmooth_;
        OnePoleSmoother reverbMixSmooth_;
        OnePoleSmoother mpePitchSmooth_;
        OnePoleSmoother mpePressureSmooth_;
        OnePoleSmoother mpeSlideSmooth_;

        int activeNote_ = -1;
        float transposeSemitones_ = 0.0f;
        bool gate_ = false;
        bool fmEnvMode_ = false;
        int modDest_[3] = { 0, 0, 0 };
        float modAmt_[3] = { 0.0f, 0.0f, 0.0f };
    };
} // namespace td3mo
