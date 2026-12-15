#include "Sound.h"
#include "Math3D.h"
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <random>
#include <vector>

// Owner: Member 5 (2D HUD, Scoring, Persistence & QA)

namespace {
constexpr int SAMPLE_RATE = 22050;
constexpr float VOLUME = 0.35f;

// A .wav file held in memory: this header, then one 16-bit number per sample.
struct WavHeader {
    char riff[4] = {'R', 'I', 'F', 'F'};
    std::uint32_t remainingBytes = 0;
    char wave[4] = {'W', 'A', 'V', 'E'};
    char format[4] = {'f', 'm', 't', ' '};
    std::uint32_t formatBytes = 16;
    std::uint16_t encoding = 1; // Uncompressed.
    std::uint16_t channels = 1;
    std::uint32_t sampleRate = SAMPLE_RATE;
    std::uint32_t bytesPerSecond = SAMPLE_RATE * 2;
    std::uint16_t bytesPerSample = 2;
    std::uint16_t bitsPerSample = 16;
    char data[4] = {'d', 'a', 't', 'a'};
    std::uint32_t dataBytes = 0;
};
static_assert(sizeof(WavHeader) == 44, "the .wav format fixes this layout");

std::map<GameSound, std::vector<char>> g_sounds;
bool g_isMuted = false;

// `wave` gives the air pressure, -1 to 1, at a time in seconds.
template <typename Wave>
std::vector<char> recordWave(float seconds, Wave wave) {
    const int sampleCount = static_cast<int>(seconds * SAMPLE_RATE);
    WavHeader header;
    header.dataBytes = static_cast<std::uint32_t>(sampleCount * 2);
    header.remainingBytes = header.dataBytes + sizeof(WavHeader) - 8;

    std::vector<char> file(sizeof(WavHeader) + header.dataBytes);
    std::memcpy(file.data(), &header, sizeof(header));
    for (int i = 0; i < sampleCount; ++i) {
        const float pressure = std::clamp(wave(static_cast<float>(i) / SAMPLE_RATE) * VOLUME, -1.0f, 1.0f);
        const auto sample = static_cast<std::int16_t>(pressure * 32767.0f);
        std::memcpy(file.data() + sizeof(WavHeader) + i * 2, &sample, sizeof(sample));
    }
    return file;
}

// Bell-like notes starting one after the other, each fading out. Frequencies are in hertz.
std::vector<char> recordNotes(const std::vector<float>& frequencies, float noteGap, float fadeSpeed) {
    const float seconds = noteGap * static_cast<float>(frequencies.size()) + 3.0f / fadeSpeed;
    return recordWave(seconds, [&](float time) {
        float sum = 0.0f;
        for (std::size_t i = 0; i < frequencies.size(); ++i) {
            const float age = time - noteGap * static_cast<float>(i);
            if (age > 0.0f) {
                const float phase = 2.0f * PI_F * frequencies[i] * age;
                const float attack = std::min(1.0f, age * 200.0f); // Avoids a click at the start.
                sum += (std::sin(phase) + 0.3f * std::sin(phase * 2.0f)) * attack * std::exp(-age * fadeSpeed);
            }
        }
        return sum * 0.6f;
    });
}

// Rocket or explosion noise. A smaller `sharpness` smooths the noise into a deeper rumble.
std::vector<char> recordRumble(float seconds, float sharpness, float loudness) {
    std::mt19937 random(7u);
    std::uniform_real_distribution<float> noise(-1.0f, 1.0f);
    float smoothed = 0.0f;
    return recordWave(seconds, [&](float time) {
        smoothed = mix(smoothed, noise(random), sharpness);
        const float attack = std::min(1.0f, time * 60.0f);
        const float fade = 1.0f - time / seconds;
        return smoothed * attack * fade * fade * loudness;
    });
}
} // namespace

void createSounds() {
    g_sounds[GameSound::MENU_MOVE] = recordNotes({880.0f}, 0.0f, 60.0f);
    g_sounds[GameSound::LAUNCH] = recordRumble(1.6f, 0.10f, 7.0f);
    g_sounds[GameSound::BURST] = recordRumble(0.5f, 0.25f, 4.0f);
    g_sounds[GameSound::RING] = recordNotes({659.0f, 988.0f}, 0.07f, 7.0f);
    g_sounds[GameSound::PERFECT_RING] = recordNotes({659.0f, 988.0f, 1319.0f}, 0.07f, 5.0f);
    g_sounds[GameSound::FUEL_CELL] = recordNotes({1047.0f, 1568.0f}, 0.05f, 10.0f);
    g_sounds[GameSound::CRASH] = recordRumble(1.8f, 0.04f, 14.0f);
    g_sounds[GameSound::WIN] = recordNotes({523.0f, 659.0f, 784.0f, 1047.0f}, 0.13f, 3.0f);
}

void playSound(GameSound sound) {
    const auto found = g_sounds.find(sound);
    if (!g_isMuted && found != g_sounds.end()) {
        PlaySoundA(found->second.data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    }
}

void toggleMute() {
    g_isMuted = !g_isMuted;
    if (g_isMuted) {
        PlaySoundA(nullptr, nullptr, 0); // Stops whatever is playing.
    }
}
