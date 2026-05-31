#pragma once

#include "rendering/RenderInterfaces.hpp"

class NullRenderBackend final : public IRenderBackend {
public:
    bool Init() override;
    void RenderFrame(const SceneRenderPacket& packet) override;
    void Shutdown() override;

    bool IsInitialized() const;
    int FramesRendered() const;

private:
    bool initialized_ = false;
    int framesRendered_ = 0;
};
