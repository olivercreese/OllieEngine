#include "graphics/opengl/OpenGLGraphicsAPI.h"
#include "graphics/ShaderProgram.h"
#include "graphics/Texture.h"
#include "render/Mesh.h"
#include <GL/glew.h>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

namespace eng
{
    // Converts the engine's vertex type into the matching OpenGL type
    static GLenum ToGLType(VertexElementType type)
    {
        switch (type)
        {
        case VertexElementType::Float:
            return GL_FLOAT;
        }
        return GL_FLOAT;
    }

    OpenGLGraphicsAPI::~OpenGLGraphicsAPI()
    {
        // Release the default shader here, its destructor calls DestroyShaderProgram which
        // can't be called once we're in the GraphicsAPI base destructor
        m_defaultShaderProgram.reset();
    }

    bool OpenGLGraphicsAPI::Init()
    {
        // needs the OpenGL context to be current (done by the Engine after creating the window)
        if (glewInit() != GLEW_OK)
        {
            return false;
        }

        glEnable(GL_DEPTH_TEST);
        return true;    
    }

    std::shared_ptr<ShaderProgram> OpenGLGraphicsAPI::CreateShaderProgram(const std::string& vertexSource,
        const std::string& fragmentSource)
    {
        GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
        const char* vertexShaderCStr = vertexSource.c_str();
        glShaderSource(vertexShader, 1, &vertexShaderCStr, nullptr);
        glCompileShader(vertexShader);

        GLint success;
        glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            char infoLog[512];
            glGetShaderInfoLog(vertexShader, 512, nullptr, infoLog);
            std::cerr << "ERROR:VERTEX_SHADER_COMPILATION_FAILED: " << infoLog << std::endl;
            return nullptr;
        }

        GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
        const char* fragmentShaderSourceCStr = fragmentSource.c_str();
        glShaderSource(fragmentShader, 1, &fragmentShaderSourceCStr, nullptr);
        glCompileShader(fragmentShader);

        glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            char infoLog[512];
            glGetShaderInfoLog(fragmentShader, 512, nullptr, infoLog);
            std::cerr << "ERROR:FRAGMENT_SHADER_COMPILATION_FAILED: " << infoLog << std::endl;
            return nullptr;
        }

        GLuint shaderProgramID = glCreateProgram();
        glAttachShader(shaderProgramID, vertexShader);
        glAttachShader(shaderProgramID, fragmentShader);
        glLinkProgram(shaderProgramID);

        glGetProgramiv(shaderProgramID, GL_LINK_STATUS, &success);
        if (!success)
        {
            char infoLog[512];
            glGetProgramInfoLog(shaderProgramID, 512, nullptr, infoLog);
            std::cerr << "ERROR:SHADER_PROGRAM_LINKING_FAILED: " << infoLog << std::endl;
            return nullptr;
        }

        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        return std::make_shared<ShaderProgram>(shaderProgramID);
    }

    void OpenGLGraphicsAPI::DestroyShaderProgram(ShaderHandle shader)
    {
        glDeleteProgram(shader);
    }

    int OpenGLGraphicsAPI::GetUniformLocation(ShaderHandle shader, const std::string& name)
    {
        return glGetUniformLocation(shader, name.c_str());
    }

    void OpenGLGraphicsAPI::SetUniform(int location, float value)
    {
        glUniform1f(location, value);
    }

    void OpenGLGraphicsAPI::SetUniform(int location, float v0, float v1)
    {
        glUniform2f(location, v0, v1);
    }

    void OpenGLGraphicsAPI::SetUniform(int location, const glm::vec3& value)
    {
        glUniform3fv(location, 1, glm::value_ptr(value));
    }

    void OpenGLGraphicsAPI::SetUniform(int location, const glm::mat4& mat)
    {
        glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(mat));
    }

    void OpenGLGraphicsAPI::SetTexture(int location, int textureUnit, Texture* texture)
    {
        glActiveTexture(GL_TEXTURE0 + textureUnit);
        glBindTexture(GL_TEXTURE_2D, texture->GetID());
        glUniform1i(location, textureUnit);
    }

    BufferHandle OpenGLGraphicsAPI::CreateVertexBuffer(const std::vector<float>& vertices)
    {
        GLuint vbo = 0;
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        return vbo;
    }

    BufferHandle OpenGLGraphicsAPI::CreateIndexBuffer(const std::vector<uint32_t>& indices)
    {
        GLuint ebo = 0;
        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint32_t), indices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        return ebo;
    }

    VertexArrayHandle OpenGLGraphicsAPI::CreateVertexArray(const VertexLayout& layout, BufferHandle vertexBuffer, BufferHandle indexBuffer)
    {
        GLuint vao = 0;
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);

        glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);

        for (auto& element : layout.elements)
        {
            glVertexAttribPointer(element.index, element.size, ToGLType(element.type), GL_FALSE,
                layout.stride, (void*)(uintptr_t)element.offset);
            glEnableVertexAttribArray(element.index);
        }

        // 0 means the mesh has no index buffer
        if (indexBuffer > 0)
        {
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer);
        }

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

        return vao;
    }

    TextureHandle OpenGLGraphicsAPI::CreateTexture(int width, int height, int numChannels, unsigned char* data)
    {
        GLuint textureID = 0;
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);

        GLint internalFormat = GL_RGB;
        GLenum format = GL_RGB;

        if (numChannels == 4)
        {
            internalFormat = GL_RGBA;
            format = GL_RGBA;
        }

        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);

        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        return textureID;
    }

    void OpenGLGraphicsAPI::DestroyTexture(TextureHandle texture)
    {
        glDeleteTextures(1, &texture);
    }

    void OpenGLGraphicsAPI::SetClearColor(float r, float g, float b, float a)
    {
        glClearColor(r, g, b, a);
    }

    void OpenGLGraphicsAPI::ClearBuffers()
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    void OpenGLGraphicsAPI::BindShaderProgram(ShaderProgram* shaderProgram)
    {
        if (shaderProgram)
        {
            glUseProgram(shaderProgram->GetID());
        }
    }

    void OpenGLGraphicsAPI::BindMesh(Mesh* mesh)
    {
        if (mesh)
        {
            glBindVertexArray(mesh->GetVertexArray());
        }
    }

    void OpenGLGraphicsAPI::DrawMesh(Mesh* mesh)
    {
        if (!mesh)
        {
            return;
        }

        if (mesh->GetIndexCount() > 0)
        {
            glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh->GetIndexCount()), GL_UNSIGNED_INT, 0);
        }
        else
        {
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(mesh->GetVertexCount()));
        }
    }
}
