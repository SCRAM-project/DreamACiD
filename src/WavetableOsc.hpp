#pragma once
#include <vector>
#include <string>
#include <fstream>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <atomic>

namespace td3mo {

class WavetableOscillator {
public:
    static constexpr int kFrameSize = 2048;
    static constexpr int kMaxFrames = 256;

    WavetableOscillator() { initDefaultTable(); }

    void setSampleRate(double sr) noexcept {
        sampleRate_ = (sr > 0.0) ? sr : 44100.0;
        setSlideTimeMs(slideTimeMs_);
    }

    void setSlideTimeMs(float ms) noexcept {
        slideTimeMs_ = std::max(1.0f, ms);
        slideAlpha_ = 1.0f - std::exp(-1.0f / ((slideTimeMs_ * 0.001f) * static_cast<float>(sampleRate_)));
    }

    void setSemitones(float semi) noexcept { semitones_ = std::clamp(semi, -24.0f, 24.0f); }
    void setFineCents(float cents) noexcept { fineCents_ = std::clamp(cents, -50.0f, 50.0f); }
    void setMorphPos(float pos) noexcept { morphPos_ = std::clamp(pos, 0.0f, 1.0f); }

    void noteOn(float baseFreqHz, bool slide) noexcept {
        targetBaseFreq_ = std::max(10.0f, baseFreqHz);
        if (!slide || !gate_) {
            currentBaseFreq_ = targetBaseFreq_;
            phase_ = 0.0f;
        }
        gate_ = true;
    }

    void noteOff() noexcept { gate_ = false; }

    int getNumFrames() const noexcept {
        return numFrames_[activeBank_.load(std::memory_order_acquire)];
    }

    float getLastMorphPos() const noexcept {
        return lastEffectiveMorph_.load(std::memory_order_relaxed);
    }

    void getFramePreview(float morphPos01, float* dst, int numPoints) const noexcept {
        if (!dst || numPoints <= 0) return;
        const int bank = activeBank_.load(std::memory_order_acquire);
        const int frames = numFrames_[bank];
        const std::vector<float>& tbl = banks_[bank];
        if (frames <= 0 || tbl.empty()) {
            for (int i = 0; i < numPoints; ++i) dst[i] = 0.0f;
            return;
        }
        const float mPos = std::clamp(morphPos01, 0.0f, 1.0f);
        const float fPos = mPos * static_cast<float>(frames - 1);
        const int f0 = static_cast<int>(fPos);
        const int f1 = std::min(f0 + 1, frames - 1);
        const float fracY = fPos - static_cast<float>(f0);
        const float* p0 = &tbl[f0 * kFrameSize];
        const float* p1 = &tbl[f1 * kFrameSize];

        for (int i = 0; i < numPoints; ++i) {
            const float phase = (static_cast<float>(i) / static_cast<float>(numPoints)) * static_cast<float>(kFrameSize);
            const int idx0 = static_cast<int>(phase) & (kFrameSize - 1);
            const int idx1 = (idx0 + 1) & (kFrameSize - 1);
            const float fracX = phase - static_cast<float>(static_cast<int>(phase));
            const float s0 = p0[idx0] + fracX * (p0[idx1] - p0[idx0]);
            const float s1 = p1[idx0] + fracX * (p1[idx1] - p1[idx0]);
            dst[i] = s0 + fracY * (s1 - s0);
        }
    }

    bool loadSerumWav(const std::string& filePath) {
        std::ifstream file(filePath.c_str(), std::ios::binary);
        if (!file.is_open()) return false;

        char riff[4], wave[4];
        file.read(riff, 4);
        if (std::strncmp(riff, "RIFF", 4) != 0) return false;
        file.seekg(4, std::ios::cur);
        file.read(wave, 4);
        if (std::strncmp(wave, "WAVE", 4) != 0) return false;

        uint16_t audioFormat = 0, numChannels = 0, bitsPerSample = 0;
        std::vector<uint8_t> rawData;

        while (file.good() && !file.eof()) {
            char chunkId[4];
            uint32_t chunkSize = 0;
            file.read(chunkId, 4);
            if (file.gcount() < 4) break;
            file.read(reinterpret_cast<char*>(&chunkSize), 4);
            chunkSize = swap32(chunkSize);

            if (std::strncmp(chunkId, "fmt ", 4) == 0) {
                uint16_t fmt = 0, ch = 0, blockAlign = 0, bps = 0;
                uint32_t sr = 0, byteRate = 0;
                file.read(reinterpret_cast<char*>(&fmt), 2);
                file.read(reinterpret_cast<char*>(&ch), 2);
                file.read(reinterpret_cast<char*>(&sr), 4);
                file.read(reinterpret_cast<char*>(&byteRate), 4);
                file.read(reinterpret_cast<char*>(&blockAlign), 2);
                file.read(reinterpret_cast<char*>(&bps), 2);
                audioFormat = swap16(fmt);
                numChannels = swap16(ch);
                bitsPerSample = swap16(bps);
                if (chunkSize > 16) file.seekg(chunkSize - 16, std::ios::cur);
            } else if (std::strncmp(chunkId, "data", 4) == 0) {
                rawData.resize(chunkSize);
                file.read(reinterpret_cast<char*>(rawData.data()), chunkSize);
                break;
            } else {
                file.seekg(chunkSize, std::ios::cur);
            }
        }

        if (rawData.empty() || numChannels == 0 || bitsPerSample == 0) return false;

        const int bytesPerSample = bitsPerSample / 8;
        const int totalSamples = static_cast<int>(rawData.size()) / (bytesPerSample * numChannels);
        int frames = std::min(totalSamples / kFrameSize, kMaxFrames);
        if (frames < 1) return false;

        const int nextBank = 1 - activeBank_.load(std::memory_order_acquire);
        std::vector<float>& dst = banks_[nextBank];
        dst.assign(frames * kFrameSize, 0.0f);

        const uint8_t* ptr = rawData.data();
        for (int i = 0; i < frames * kFrameSize; ++i) {
            float mono = 0.0f;
            for (int c = 0; c < numChannels; ++c) {
                float s = 0.0f;
                if (audioFormat == 3 && bitsPerSample == 32) {
                    uint32_t bits;
                    std::memcpy(&bits, ptr, 4);
                    bits = swap32(bits);
                    std::memcpy(&s, &bits, 4);
                } else if (audioFormat == 1 && bitsPerSample == 16) {
                    uint16_t u;
                    std::memcpy(&u, ptr, 2);
                    s = static_cast<float>(static_cast<int16_t>(swap16(u))) / 32768.0f;
                } else if (audioFormat == 1 && bitsPerSample == 24) {
                    int32_t v = (static_cast<int32_t>(ptr[0])) |
                                (static_cast<int32_t>(ptr[1]) << 8) |
                                (static_cast<int32_t>(static_cast<int8_t>(ptr[2])) << 16);
                    s = static_cast<float>(v) / 8388608.0f;
                }
                mono += s;
                ptr += bytesPerSample;
            }
            dst[i] = mono / static_cast<float>(numChannels);
        }

        numFrames_[nextBank] = frames;
        activeBank_.store(nextBank, std::memory_order_release);
        return true;
    }

    float process(float fmMod = 0.0f, float morphMod = 0.0f) noexcept {
        currentBaseFreq_ += (targetBaseFreq_ - currentBaseFreq_) * slideAlpha_;
        const float pitchRatio = std::pow(2.0f, (semitones_ + fineCents_ * 0.01f) / 12.0f);
        const float freq = std::clamp(currentBaseFreq_ * pitchRatio * (1.0f + fmMod), 10.0f, static_cast<float>(sampleRate_ * 0.45));

        const float dt = (freq * static_cast<float>(kFrameSize)) / static_cast<float>(sampleRate_);
        phase_ += dt;
        while (phase_ >= static_cast<float>(kFrameSize)) phase_ -= static_cast<float>(kFrameSize);
        while (phase_ < 0.0f) phase_ += static_cast<float>(kFrameSize);

        const int bank = activeBank_.load(std::memory_order_acquire);
        const int frames = numFrames_[bank];
        const std::vector<float>& tbl = banks_[bank];
        if (frames <= 0 || tbl.empty()) return 0.0f;

        const int idx0 = static_cast<int>(phase_) & (kFrameSize - 1);
        const int idx1 = (idx0 + 1) & (kFrameSize - 1);
        const float fracX = phase_ - static_cast<float>(static_cast<int>(phase_));

        const float mPos = std::clamp(morphPos_ + morphMod, 0.0f, 1.0f);
        lastEffectiveMorph_.store(mPos, std::memory_order_relaxed);
        const float fPos = mPos * static_cast<float>(frames - 1);
        const int f0 = static_cast<int>(fPos);
        const int f1 = std::min(f0 + 1, frames - 1);
        const float fracY = fPos - static_cast<float>(f0);

        const float* p0 = &tbl[f0 * kFrameSize];
        const float* p1 = &tbl[f1 * kFrameSize];

        const float s0 = p0[idx0] + fracX * (p0[idx1] - p0[idx0]);
        const float s1 = p1[idx0] + fracX * (p1[idx1] - p1[idx0]);
        const float out = s0 + fracY * (s1 - s0);
        return (std::abs(out) < 1e-20f) ? 0.0f : out;
    }

private:
    void initDefaultTable() {
        for (int b = 0; b < 2; ++b) {
            numFrames_[b] = 4;
            banks_[b].resize(4 * kFrameSize);
            for (int i = 0; i < kFrameSize; ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(kFrameSize);
                banks_[b][0 * kFrameSize + i] = std::sin(2.0f * static_cast<float>(M_PI) * t);
                banks_[b][1 * kFrameSize + i] = 4.0f * std::abs(t - 0.5f) - 1.0f;
                banks_[b][2 * kFrameSize + i] = 2.0f * t - 1.0f;
                banks_[b][3 * kFrameSize + i] = (t < 0.35f) ? 0.92f : -0.92f;
            }
        }
    }

    static inline uint16_t swap16(uint16_t v) noexcept {
#if defined(__BIG_ENDIAN__) || defined(__ppc__) || defined(__POWERPC__)
        return static_cast<uint16_t>((v << 8) | (v >> 8));
#else
        return v;
#endif
    }

    static inline uint32_t swap32(uint32_t v) noexcept {
#if defined(__BIG_ENDIAN__) || defined(__ppc__) || defined(__POWERPC__)
        return ((v << 24) & 0xFF000000u) | ((v << 8) & 0x00FF0000u) |
               ((v >> 8) & 0x0000FF00u) | ((v >> 24) & 0x000000FFu);
#else
        return v;
#endif
    }

    double sampleRate_ = 44100.0;
    float currentBaseFreq_ = 55.0f, targetBaseFreq_ = 55.0f;
    float slideTimeMs_ = 60.0f, slideAlpha_ = 0.001f;
    float phase_ = 0.0f, semitones_ = 0.0f, fineCents_ = 0.0f, morphPos_ = 0.0f;
    bool gate_ = false;
    std::vector<float> banks_[2];
    int numFrames_[2] = { 4, 4 };
    std::atomic<int> activeBank_{ 0 };
    mutable std::atomic<float> lastEffectiveMorph_{ 0.0f };
};

} // namespace td3mo
