#pragma once

#include <cstdint>
#include <vector>

#include "audio/IAudioBackend.hpp"

// Procedural SFX over SDL's queued audio: short synthesized blips, one per cue.
// Init failure (e.g. no audio device, as on headless CI) is non-fatal - Play()
// simply does nothing.
class SdlAudioBackend final : public IAudioBackend {
public:
    bool Init() override;
    void Play(SoundId id) override;
    void Shutdown() override;

private:
    std::uint32_t device_ = 0;  // SDL_AudioDeviceID
    bool ready_ = false;
    std::vector<std::vector<std::int16_t>> sounds_;
};
