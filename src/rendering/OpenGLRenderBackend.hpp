#pragma once

#include "rendering/RenderInterfaces.hpp"

struct SDL_Window;

class OpenGLRenderBackend final : public IRenderBackend {
public:
    bool Init() override;
    bool InitForWindow(SDL_Window* window, int width, int height);
    void RenderFrame(const SceneRenderPacket& packet) override;
    void Shutdown() override;

    bool IsInitialized() const;
    bool HasContext() const;
    int FramesRendered() const;

private:
    bool initialized_ = false;
    bool hasContext_ = false;
    int framesRendered_ = 0;
    int width_ = 1;
    int height_ = 1;

    struct Impl;
    Impl* impl_ = nullptr;
};
