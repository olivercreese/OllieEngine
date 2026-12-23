#include "Engine.h"
#include "Application.h"
#include "scene/GameObject.h"
#include "scene/Component.h"
#include "scene/components/CameraComponent.h"
#include "graphics/opengl/OpenGLGraphicsAPI.h"
#include "physics/bullet/BulletPhysicsAPI.h"
#include <GLFW/glfw3.h>
#include <iostream>

namespace eng
{
    void glfwErrorCallback(int error, const char* description)
    {
        std::cerr << "GLFW error " << error << ": " << description << std::endl;
    }

    void keyCallback(GLFWwindow* window, int key, int, int action, int) 
    {
        auto& inputManger = eng::Engine::GetInstance().GetInputManager();
        if (action == GLFW_PRESS)
        {
            inputManger.SetKeyPressed(key, true);
        }
        else if (action == GLFW_RELEASE)
        {
            inputManger.SetKeyPressed(key, false);
        }
    }

    void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
    {
        auto& inputManger = eng::Engine::GetInstance().GetInputManager();
        if (action == GLFW_PRESS)
        {
            inputManger.SetMouseButtonPressed(button, true);
        }
        else if (action == GLFW_RELEASE)
        {
            inputManger.SetMouseButtonPressed(button, false);
        }
    }

    void cursorPositionCallback(GLFWwindow* window, double xpos, double ypos)
    {
        auto& inputManger = eng::Engine::GetInstance().GetInputManager();

        inputManger.SetMousePositionOld(inputManger.GetMousePositionNew());

        glm::vec2 currentPos(static_cast<float>(xpos), static_cast<float>(ypos));
        inputManger.SetMousePositionNew(currentPos);

        inputManger.SetMousePositionChanged(true);
    }

    Engine& Engine::GetInstance() 
    {
        static Engine instance;
        return instance;
    }

    bool Engine::Init(int width, int height) 
    {
        if (!m_application)
        {
            return false;
        }

        Scene::RegisterTypes();
        m_application->RegisterTypes();

        glfwSetErrorCallback(glfwErrorCallback);

        if (!glfwInit())
        {
            return false;
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        m_window = glfwCreateWindow(width, height, "OllieEngine", nullptr, nullptr);

        if (m_window == nullptr)
        {
            std::cout << "Error creating window" << std::endl;
            glfwTerminate();
            return false;
        }

        glfwSetKeyCallback(m_window, keyCallback);
        glfwSetMouseButtonCallback(m_window, mouseButtonCallback);
        glfwSetCursorPosCallback(m_window, cursorPositionCallback);
        glfwSetInputMode(m_window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

        glfwMakeContextCurrent(m_window);

        // Pick the graphics backend here, the rest of the engine only sees the GraphicsAPI interface
        m_graphicsAPI = std::make_unique<OpenGLGraphicsAPI>();
        if (!m_graphicsAPI->Init())
        {
            glfwTerminate();
            return false;
        }

        // Pick the physics backend here, the rest of the engine only sees the PhysicsAPI interface
        m_physicsAPI = std::make_unique<BulletPhysicsAPI>();
        if (!m_physicsAPI->Init())
        {
            glfwTerminate();
            return false;
        }

        m_audioManager.Init();

        return m_application->Init();
    }

    void Engine::Run() 
    {
        if (!m_application) 
        {
            return;
        }

        m_lastTimePoint = std::chrono::high_resolution_clock::now();
        while (!glfwWindowShouldClose(m_window) && !m_application->NeedsToBeClosed()) 
        {
            glfwPollEvents();
            
            auto now = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float>(now - m_lastTimePoint).count();
            m_lastTimePoint = now;

            m_physicsAPI->Step(deltaTime);

            m_application->Update(deltaTime);

            m_graphicsAPI->SetClearColor(1.0f, 1.0f, 1.0f, 1.0f);
            m_graphicsAPI->ClearBuffers();

            CameraData cameraData;
            std::vector<LightData> lights;

            int width = 0;
            int height = 0;
            glfwGetWindowSize(m_window, &width, &height);
            float aspect = static_cast<float>(width) / static_cast<float>(height);

            if (m_currentScene)
            {
                if (auto cameraObject = m_currentScene->GetMainCamera())
                {
                    //logic for matrices
                    auto cameraComponent = cameraObject->GetComponent<CameraComponent>();
                    if (cameraComponent)
                    {
                        cameraData.viewMatrix = cameraComponent->GetViewMatrix();
                        cameraData.projectionMatrix = cameraComponent->GetProjectionMatrix(aspect);
                        cameraData.position = cameraObject->GetWorldPosition();
                    }
                }

                lights = m_currentScene->CollectLights();
            }

            m_renderQueue.Draw(*m_graphicsAPI, cameraData, lights);

            glfwSwapBuffers(m_window);

            m_inputManager.SetMousePositionChanged(false);

        }

    }

    void Engine::Destroy() 
    {
        if (m_application) 
        {
            m_application->Destroy();
            m_application.reset();
            glfwTerminate();
            m_window = nullptr;
        }

    }

    void Engine::SetApplication(Application* app) 
    {
        m_application.reset(app);
    }

    Application* Engine::GetApplication() 
    {
        return m_application.get();
    }

    InputManager& Engine::GetInputManager() 
    {
        return m_inputManager;
    }

    GraphicsAPI& Engine::GetGraphicsAPI()
    {
        return *m_graphicsAPI;
    }

    RenderQueue& Engine::GetRenderQueue()
    {
        return m_renderQueue;
    }

    FileSystem& Engine::GetFileSystem()
    {
        return m_fileSystem;
    }

    TextureManager& Engine::GetTextureManager()
    {
        return m_textureManager;
    }

    PhysicsAPI& Engine::GetPhysicsAPI()
    {
        return *m_physicsAPI;
    }

    AudioManager& Engine::GetAudioManager()
    {
        return m_audioManager;
    }

    void Engine::SetScene(const std::shared_ptr<Scene>& scene)
    {
        m_currentScene = scene;
    }

    Scene* Engine::GetScene()
    {
        return m_currentScene.get();
    }

}