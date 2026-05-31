#pragma once

// Audio seam mirroring IRenderBackend: gameplay triggers abstract sound cues and
// a backend decides how to produce them. Implementations must no-op safely when
// no audio device is available.
enum class SoundId {
    Fire,
    Hit,
    Kill,
    Hurt,
    WaveStart,
    Build,
    Claim,
    Win,
    Lose,
    Count,
};

class IAudioBackend {
public:
    virtual ~IAudioBackend() = default;
    virtual bool Init() = 0;
    virtual void Play(SoundId id) = 0;
    virtual void Shutdown() = 0;
};
