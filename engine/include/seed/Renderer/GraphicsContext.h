#pragma once

namespace seed
{
    class GraphicsContext
    {
    public:
        virtual ~GraphicsContext() = default;

        virtual auto Init() -> void = 0;
        virtual auto SwapBuffers() -> void = 0;
        virtual auto BeginFrame() -> void = 0;
        virtual auto EndFrame() -> void = 0;
        virtual auto Shutdown() -> void = 0;
    };
} // namespace seed
