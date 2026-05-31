#include "rendering/NullRenderBackend.hpp"

bool NullRenderBackend::Init() {
    initialized_ = true;
    framesRendered_ = 0;
    return true;
}

void NullRenderBackend::RenderFrame(const SceneRenderPacket& packet) {
    if (!initialized_) return;
    (void)packet;
    ++framesRendered_;
}

void NullRenderBackend::Shutdown() { initialized_ = false; }

bool NullRenderBackend::IsInitialized() const { return initialized_; }

int NullRenderBackend::FramesRendered() const { return framesRendered_; }
