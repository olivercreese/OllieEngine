#include "graphics/Texture.h"
#include "Engine.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace eng
{
    Texture::Texture(int width, int height, int numChannels, unsigned char* data)
        : m_width(width), m_height(height), m_numChannels(numChannels)
    {
        Init(width, height, numChannels, data);
    }

    Texture::~Texture()
    {
        if (m_textureID > 0)
        {
            Engine::GetInstance().GetGraphicsAPI().DestroyTexture(m_textureID);
        }
    }
    TextureHandle Texture::GetID() const
    {
        return m_textureID;
    }
    void Texture::Init(int width, int height, int numChannels, unsigned char* data)
    {
        m_textureID = Engine::GetInstance().GetGraphicsAPI().CreateTexture(width, height, numChannels, data);
    }
    

    std::shared_ptr<Texture> Texture::Load(const std::string& path)
    {
        int width, height, numChannels;
        auto& fs = Engine::GetInstance().GetFileSystem();
        auto fullpath = fs.GetAssetsFolder() / path;

        if (!std::filesystem::exists(fullpath))
        {
            return nullptr;
        }

        std::shared_ptr<Texture> result;

        unsigned char* data = stbi_load(fullpath.string().c_str(), &width, &height, &numChannels, 0);

        if (data)
        {
            result = std::make_shared<Texture>(width, height, numChannels, data);
            stbi_image_free(data);
        }

        return result;
    }

    std::shared_ptr<Texture> TextureManager::GetOrLoadTexture(const std::string& path)
    {
        auto it = m_textures.find(path);
        if (it != m_textures.end())
        {
            return it->second;
        }

        auto texture = Texture::Load(path);
        m_textures[path] = texture;
        return texture;
    }

}