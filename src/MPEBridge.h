#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <cmath>

namespace td3mo {

struct MPEControllerState {
    int activeChannel = -1;
    int activeNote = -1;

    float pitchSemis = 0.0f;   // +/- 48 st (Arturia MicroFreak MPE)
    float pressure = 0.0f;     // 0..1 -> Cutoff + Overdrive
    float slideCC74 = 0.0f;    // 0..1 -> Resonance + Filter FM

    void reset() noexcept {
        activeChannel = -1;
        activeNote = -1;
        pitchSemis = 0.0f;
        pressure = 0.0f;
        slideCC74 = 0.0f;
    }

    void onNoteOn(int channel, int noteNumber) noexcept {
        activeChannel = channel;
        activeNote = noteNumber;
    }

    void onNoteOff(int channel, int noteNumber, int fallbackChannel, int fallbackNote) noexcept {
        if (channel == activeChannel && noteNumber == activeNote) {
            if (fallbackNote >= 0) {
                activeChannel = fallbackChannel;
                activeNote = fallbackNote;
            } else {
                activeChannel = -1;
                activeNote = -1;
                pressure = 0.0f;
            }
        }
    }

    void processMessage(const juce::MidiMessage& msg) noexcept {
        const int ch = msg.getChannel(); // 1..16 (MPE lower zone: ch 1 = master, ch 2..16 = member)
        const bool isRelevantChannel = (ch == activeChannel || ch == 1 || activeChannel == -1);

        if (msg.isPitchWheel()) {
            if (isRelevantChannel) {
                const float norm = (static_cast<float>(msg.getPitchWheelValue()) - 8192.0f) / 8192.0f;
                pitchSemis = std::clamp(norm * 48.0f, -48.0f, 48.0f);
            }
        } else if (msg.isChannelPressure()) {
            if (isRelevantChannel) {
                pressure = std::clamp(static_cast<float>(msg.getChannelPressureValue()) / 127.0f, 0.0f, 1.0f);
            }
        } else if (msg.isAftertouch()) {
            if (msg.getNoteNumber() == activeNote || activeNote == -1) {
                pressure = std::clamp(static_cast<float>(msg.getAfterTouchValue()) / 127.0f, 0.0f, 1.0f);
            }
        } else if (msg.isController() && msg.getControllerNumber() == 74) {
            if (isRelevantChannel) {
                slideCC74 = std::clamp(static_cast<float>(msg.getControllerValue()) / 127.0f, 0.0f, 1.0f);
            }
        } else if (msg.isAllNotesOff() || msg.isAllSoundOff()) {
            reset();
        }
    }
};

} // namespace td3mo
