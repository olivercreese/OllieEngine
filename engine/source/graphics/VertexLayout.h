#pragma once
#include <vector>
#include <stdint.h>

namespace eng
{
    // API independent data type, each graphics backend converts this to its own type (e.g GL_FLOAT)
    enum class VertexElementType
    {
        Float
    };

    struct VertexElement
    {
        uint32_t index; // attribute location
        uint32_t size; // number of componenet
        VertexElementType type = VertexElementType::Float; // data type
        uint32_t offset; // bytes offset from start of vertex

        static constexpr int PositionIndex = 0;
        static constexpr int ColorIndex = 1;
        static constexpr int UVIndex = 2;
        static constexpr int NormalIndex = 3;
    };
    struct VertexLayout
    {
        std::vector<VertexElement> elements;
        uint32_t stride = 0; // totla size of a single vertex
    };
}
