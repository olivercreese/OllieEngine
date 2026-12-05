#pragma once 
#include "graphics/GraphicsAPI.h"
#include "graphics/VertexLayout.h"

#include <glm/vec3.hpp>

#include <memory>
#include <string>

namespace eng
{
    class Mesh
    {
    public:
        Mesh(const VertexLayout& layout, const std::vector<float>& vertices, const std::vector<uint32_t>& indices);
        Mesh(const VertexLayout& layout, const std::vector<float>& vertices);
        Mesh(const Mesh&) = delete;
        Mesh& operator=(const Mesh&) = delete;

        VertexArrayHandle GetVertexArray() const;
        size_t GetVertexCount() const;
        size_t GetIndexCount() const;

        static std::shared_ptr<Mesh> CreateBox(const glm::vec3& extents = glm::vec3(1.0f));

    private:
        VertexLayout m_vertexLayout;
        BufferHandle m_VBO = 0;
        BufferHandle m_EBO = 0;
        VertexArrayHandle m_VAO = 0;

        size_t m_vertexCount = 0;
        size_t m_indexCount = 0;

    };
}