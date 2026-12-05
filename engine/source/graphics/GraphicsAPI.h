#pragma once
#include "graphics/VertexLayout.h"
#include <glm/vec3.hpp>
#include <glm/mat4x4.hpp>
#include <memory>
#include <vector>
#include <string>
#include <stdint.h>

namespace eng
{
    class ShaderProgram;
    class Material;
    class Mesh;
    class Texture;

    // Handles are plain ids that the backend gives out, the engine never looks inside them.
    // OpenGL stores its GLuint ids in them, another backend can map them to its own objects.
    using BufferHandle = uint32_t;
    using VertexArrayHandle = uint32_t;
    using TextureHandle = uint32_t;
    using ShaderHandle = uint32_t;

    // Abstract interface for the renderer. Only the backend (e.g OpenGLGraphicsAPI) talks to the graphics API,
    // everything else in the engine goes through this class.
    class GraphicsAPI
    {
    public:
        virtual ~GraphicsAPI() = default;

        virtual bool Init() = 0;

        // Shaders
        virtual std::shared_ptr<ShaderProgram> CreateShaderProgram(const std::string& vertexSource,
                                                                    const std::string& fragmentSource) = 0;
        virtual void DestroyShaderProgram(ShaderHandle shader) = 0;
        virtual int GetUniformLocation(ShaderHandle shader, const std::string& name) = 0;
        virtual void SetUniform(int location, float value) = 0;
        virtual void SetUniform(int location, float v0, float v1) = 0;
        virtual void SetUniform(int location, const glm::vec3& value) = 0;
        virtual void SetUniform(int location, const glm::mat4& mat) = 0;
        virtual void SetTexture(int location, int textureUnit, Texture* texture) = 0;
        const std::shared_ptr<ShaderProgram>& GetDefaultShaderProgram();

        // Buffers
        virtual BufferHandle CreateVertexBuffer(const std::vector<float>& vertices) = 0;
        virtual BufferHandle CreateIndexBuffer(const std::vector<uint32_t>& indices) = 0;
        virtual VertexArrayHandle CreateVertexArray(const VertexLayout& layout, BufferHandle vertexBuffer, BufferHandle indexBuffer) = 0;

        // Textures
        virtual TextureHandle CreateTexture(int width, int height, int numChannels, unsigned char* data) = 0;
        virtual void DestroyTexture(TextureHandle texture) = 0;

        // Frame
        virtual void SetClearColor(float r, float g, float b, float a) = 0;
        virtual void ClearBuffers() = 0;

        // Drawing
        virtual void BindShaderProgram(ShaderProgram* shaderProgram) = 0;
        void BindMaterial(Material* material);
        virtual void BindMesh(Mesh* mesh) = 0;
        virtual void DrawMesh(Mesh* mesh) = 0;

    protected:
        // protected so the backend can release it in its destructor, while its Destroy functions still work
        std::shared_ptr<ShaderProgram> m_defaultShaderProgram;
    };
}
