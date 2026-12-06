#pragma once 

#include "physics/PhysicsAPI.h"
#include <glm/vec3.hpp>

namespace eng
{
    // A collider is now just a description of a shape (type and size).
    // The physics backend builds the real shape when the body is created.
    class Collider
    {
    public:
        virtual ~Collider() = default;
        const ColliderDesc& GetDesc() const;

    protected:
        ColliderDesc m_desc;
    };

    class BoxCollider : public Collider
    {
    public:
        BoxCollider(const glm::vec3& extents);

    };

    class SphereCollider : public Collider
    {
    public:
        SphereCollider(float radius);

    };

    class CapsuleCollider : public Collider
    {
    public:
        CapsuleCollider(float radius, float height);

    };
}
