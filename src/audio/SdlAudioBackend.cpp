#include "audio/SdlAudioBackend.hpp"

#include "playtest/SdlPlatform.hpp"  // SDL include + HAVE_SDL / SDL_VER

#if HAVE_SDL && SDL_VER == 2
#include <cmath>
#include <cstddef>

namespace {
constexpr int kSampleRate = 22050;
constexpr float kTwoPi = 6.2831853F;

// Synthesize a short mono S16 blip: square sweep freq->freqEnd, or white noise,
// with a linear decay envelope. Amplitude is intentionally low to avoid loud output.
std::vector<std::int16_t> Synth(float freq, float freqEnd, float seconds, float amp, bool noise) {
    const int n = static_cast<int>(static_cast<float>(kSampleRate) * seconds);
    std::vector<std::int16_t> buf(static_cast<std::size_t>(n > 0 ? n : 1), 0);
    std::uint32_t rng = 0x1234567U;
    for (int i = 0; i < n; ++i) {
        const float u = static_cast<float>(i) / static_cast<float>(n);
        const float env = 1.0F - u;
        float s;
        if (noise) {
            rng = rng * 1664525U + 1013904223U;
            s = (static_cast<float>((rng >> 9) & 0x7FFFU) / 16384.0F) - 1.0F;
        } else {
            const float f = freq + (freqEnd - freq) * u;
            const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
            s = std::sin(kTwoPi * f * t) >= 0.0F ? 1.0F : -1.0F;  // square wave
        }
        buf[static_cast<std::size_t>(i)] = static_cast<std::int16_t>(s * amp * env * 32767.0F);
    }
    return buf;
}
}  // namespace

bool SdlAudioBackend::Init() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;

    SDL_AudioSpec want{};
    want.freq = kSampleRate;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 512;
    SDL_AudioSpec have{};
    device_ = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (device_ == 0) return false;

    const float a = 0.22F;
    sounds_.resize(static_cast<std::size_t>(SoundId::Count));
    sounds_[static_cast<std::size_t>(SoundId::Fire)] = Synth(0.0F, 0.0F, 0.06F, a, true);
    sounds_[static_cast<std::size_t>(SoundId::Hit)] = Synth(900.0F, 700.0F, 0.05F, a, false);
    sounds_[static_cast<std::size_t>(SoundId::Kill)] = Synth(720.0F, 200.0F, 0.18F, a, false);
    sounds_[static_cast<std::size_t>(SoundId::Hurt)] = Synth(150.0F, 90.0F, 0.16F, a, false);
    sounds_[static_cast<std::size_t>(SoundId::WaveStart)] = Synth(300.0F, 620.0F, 0.28F, a, false);
    sounds_[static_cast<std::size_t>(SoundId::Build)] = Synth(500.0F, 780.0F, 0.08F, a, false);
    sounds_[static_cast<std::size_t>(SoundId::Claim)] = Synth(440.0F, 880.0F, 0.22F, a, false);
    sounds_[static_cast<std::size_t>(SoundId::Win)] = Synth(523.0F, 1046.0F, 0.5F, a, false);
    sounds_[static_cast<std::size_t>(SoundId::Lose)] = Synth(330.0F, 110.0F, 0.5F, a, false);

    SDL_PauseAudioDevice(device_, 0);
    ready_ = true;
    return true;
}

void SdlAudioBackend::Play(SoundId id) {
    if (!ready_) return;
    const std::size_t i = static_cast<std::size_t>(id);
    if (i >= sounds_.size()) return;
    // Drop cues if the queue is backing up, so rapid events do not lag the audio.
    if (SDL_GetQueuedAudioSize(device_) > static_cast<Uint32>(kSampleRate)) return;
    const std::vector<std::int16_t>& buf = sounds_[i];
    SDL_QueueAudio(device_, buf.data(), static_cast<Uint32>(buf.size() * sizeof(std::int16_t)));
}

void SdlAudioBackend::Shutdown() {
    if (device_ != 0) {
        SDL_CloseAudioDevice(device_);
        device_ = 0;
    }
    ready_ = false;
}
#else
bool SdlAudioBackend::Init() { return false; }
void SdlAudioBackend::Play(SoundId) {}
void SdlAudioBackend::Shutdown() {}
#endif
