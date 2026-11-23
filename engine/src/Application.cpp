#define MINIAUDIO_IMPLEMENTATION

#include <Application.h>
#include <Core/Definitions.h>
#include <GraphicsContext.h>
#include <imgui.h>
#include <ImGui/ImGuiLayer.h>
#include <Layer.h>
#include <Logger.h>
#include <Renderer.h>
#include <Renderer/Buffer.h>
#include <Window.h>

#include <miniaudio.h>
#include <SDL3/SDL.h>

namespace seed
{
    Application* Application::s_instance = nullptr;

    Application::Application()
    {
        SEED_PROFILE_FUNCTION();

        SEED_LOG_INFO("Starting Application...");
        Logger::set_log_level(SPD_LOG_LEVEL::VERBOSE);
        // Logger::set_log_level(SPD_LOG_LEVEL::DEBUG);
        // Logger::set_log_level(seed::SPD_LOG_LEVEL::INFO);
        // Logger::set_log_level(seed::SPD_LOG_LEVEL::FATAL_ERROR);

        s_instance = this;

        m_window = std::unique_ptr<Window>(Window::Create());
        m_window->SetEventCallback([this](auto&& PH1) { OnEvent(std::forward<decltype(PH1)>(PH1)); });

        m_imgui_layer = std::make_unique<ImGuiLayer>();
        PushOverlay(m_imgui_layer.get());

        m_is_app_running = true;
        SEED_LOG_INFO("Application started");
    }

    Application::~Application()
    {
        SEED_PROFILE_FUNCTION();

        SEED_LOG_INFO("Stopping Application...");

        PopOverlay(m_imgui_layer.get());
        m_imgui_layer.reset();

        m_window.reset();

        SDL_Quit();

        m_is_app_running = false;
    }

    auto Application::run() -> void
    {
        SEED_PROFILE_FUNCTION();

        while (m_is_app_running)
        {
            SEED_PROFILE_SCOPE("Main Loop");

            //* Handle Delta time & FPS
            // TODO: add constant when doing movement multiplied with delta time
            const auto current_time = SDL_GetTicksNS();

            if (!m_is_minimized)
            {
                SEED_PROFILE_SCOPE("LayerStack OnUpdate");

                if (!m_is_minimized)
                {
                    const auto& graphic_context = m_window->GetGraphicContext();
                    graphic_context->BeginFrame();

                    for (const auto& layer : m_layer_stack)
                    {
                        layer->OnUpdate(m_delta_timestep);
                    }

                    ImGuiLayer::Begin();
                    for (Layer* layer : m_layer_stack)
                    {
                        SEED_PROFILE_SCOPE("LayerStack OnImGuiRender & Window Update");
                        layer->OnImGuiRender(m_fps);
                    }
                    m_window->OnUpdate();

                    ImGuiLayer::End();

                    graphic_context->EndFrame();
                }
            }

            //* Handle Delta time & FPS
            m_delta_timestep = static_cast<float>(current_time - m_last_frame_time) / 1e9f;
            m_last_frame_time = current_time;
            if (m_delta_timestep.GetMilliSeconds() > 0.0f)
            {
                m_fps = 1.0f / static_cast<float>(m_delta_timestep);
            }

            // /*
            // if (m_delta_timestep < TARGET_FRAME_TIME)
            // {
            //     m_time_to_wait = TARGET_FRAME_TIME - m_delta_timestep;
            // }
            // if (m_time_to_wait > 0.0f)
            // {
            //     // SDL_DelayPrecise(static_cast<Uint64>(m_time_to_wait));
            // }
            // */
        }
    }

    auto Application::OnEvent(Event& e) -> void
    {
        SEED_PROFILE_FUNCTION();

        // NOTE: ON or OFF the events
        // SEED_LOG_DEBUG("{}", e.ToString());

        EventDispatcher dispatcher(e);
        dispatcher.Dispatch<WindowResizeEvent>(
            [this](auto&& PH1) { return OnWindowResize(std::forward<decltype(PH1)>(PH1)); });
        dispatcher.Dispatch<WindowCloseEvent>(
            [this](auto&& PH1) { return OnWindowClose(std::forward<decltype(PH1)>(PH1)); });

        for (auto it = m_layer_stack.end(); it != m_layer_stack.begin();)
        {
            (*--it)->OnEvent(e);
            if (e.GetHandled())
            {
                break;
            }
        }
    }

    auto Application::OnWindowClose([[maybe_unused]] WindowCloseEvent& e) -> bool
    {
        m_is_app_running = false;
        return true;
    }

    auto Application::OnWindowResize([[maybe_unused]] WindowResizeEvent& e) -> bool
    {
        SEED_PROFILE_FUNCTION();

        if (m_window->GetWidth() == 0 || m_window->GetHeight() == 0)
        {
            m_is_minimized = true;
            return false;
        }

        m_is_minimized = false;
        Renderer::OnWindowResize(e.GetWidth(), e.GetHeight());

        return false;
    }

    auto Application::PushLayer(Layer* layer) -> void
    {
        SEED_PROFILE_FUNCTION();

        m_layer_stack.PushLayer(layer);
        layer->OnAttach();
    }

    auto Application::PushOverlay(Layer* layer) -> void
    {
        SEED_PROFILE_FUNCTION();

        m_layer_stack.PushOverlay(layer);
        layer->OnAttach();
    }

    auto Application::PopLayer(Layer* layer) -> void
    {
        SEED_PROFILE_FUNCTION();

        m_layer_stack.PopLayer(layer);
    }

    auto Application::PopOverlay(Layer* layer) -> void
    {
        SEED_PROFILE_FUNCTION();

        m_layer_stack.PopOverlay(layer);
    }
} // namespace seed
