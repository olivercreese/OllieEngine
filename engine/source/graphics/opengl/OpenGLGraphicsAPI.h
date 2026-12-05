#pragma once
#include "graphics/GraphicsAPI.h"

namespace eng
{
    // OpenGL implementation of GraphicsAPI. This is the only place in the engine that calls gl* functions.
    class OpenGLGraphicsAPI : public GraphicsAPI
    {
    public:
        ~OpenGLGraphicsAPI() override;

        bool Init() override;

        // Shaders
        std::shared_ptr<ShaderProgram> CreateShaderProgram(const std::string& vertexSource,
                                                            const std::string& fragmentSource) override;
        void DestroyShaderProgram(ShaderHandle shader) override;
        int GetUniformLocation(ShaderHandle shader, const std::string& name) override;
        void SetUniform(int location, float value) override;
        void SetUniform(int location, float v0, float v1) override;
        void SetUniform(int location, const glm::vec3& value) override;
        void SetUniform(int location, const glm::mat4& mat) override;
        void SetTexture(int location, int textureUnit, Texture* texture) override;

        // Buffers
        BufferHandle CreateVertexBuffer(const std::vector<float>& vertices) override;
        BufferHandle CreateIndexBuffer(const std::vector<uint32_t>& indices) override;
        VertexArrayHandle CreateVertexArray(const VertexLayout& layout, BufferHandle vertexBuffer, BufferHandle indexBuffer) override;

        // Textures
        TextureHandle CreateTexture(int width, int height, int numChannels, unsigned char* data) override;
        void DestroyTexture(TextureHandle texture) override;

        // Frame
        void SetClearColor(float r, float g, float b, float a) override;
        void ClearBuffers() override;

        // Drawing
        void BindShaderProgram(ShaderProgram* shaderProgram) override;
        void BindMesh(Mesh* mesh) override;
        void DrawMesh(Mesh* mesh) override;
    };
}