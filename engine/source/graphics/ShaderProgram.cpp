#include "graphics/ShaderProgram.h"
#include "graphics/Texture.h"
#include "Engine.h"

namespace eng
{

    ShaderProgram::ShaderProgram(ShaderHandle shaderProgramID) : m_shaderProgramID(shaderProgramID)
    {
    }

    ShaderProgram::~ShaderProgram()
    {
        Engine::GetInstance().GetGraphicsAPI().DestroyShaderProgram(m_shaderProgramID);
    }

    void ShaderProgram::Bind()
    {
        Engine::GetInstance().GetGraphicsAPI().BindShaderProgram(this);
        m_currentTextureUnit = 0;
    }

    ShaderHandle ShaderProgram::GetID() const
    {
        return m_shaderProgramID;
    }

    int ShaderProgram::GetUniformLocation(const std::string& name) 
    {
        auto it = m_uniformLocationCache.find(name);
        if (it != m_uniformLocationCache.end()) 
        {
            return it->second;
        }
        int location = Engine::GetInstance().GetGraphicsAPI().GetUniformLocation(m_shaderProgramID, name);
        m_uniformLocationCache[name] = location;
        return location;
    }

    void ShaderProgram::SetUniform(const std::string& name, float value)
    {
        auto location = GetUniformLocation(name);
        Engine::GetInstance().GetGraphicsAPI().SetUniform(location, value);
    }

    void ShaderProgram::SetUniform(const std::string& name, float v0, float v1)
    {
        auto location = GetUniformLocation(name);
        Engine::GetInstance().GetGraphicsAPI().SetUniform(location, v0, v1);
    }

    void ShaderProgram::SetUniform(const std::string& name, const glm::mat4& mat)
    {
        auto location = GetUniformLocation(name);
        Engine::GetInstance().GetGraphicsAPI().SetUniform(location, mat);
    }

    void ShaderProgram::SetUniform(const std::string& name, const glm::vec3& value)
    {
        auto location = GetUniformLocation(name);
        Engine::GetInstance().GetGraphicsAPI().SetUniform(location, value);
    }

    void ShaderProgram::SetTexture(const std::string& name, Texture* texture)
    {
        auto location = GetUniformLocation(name);
        Engine::GetInstance().GetGraphicsAPI().SetTexture(location, m_currentTextureUnit, texture);
        ++m_currentTextureUnit;
    }

}
