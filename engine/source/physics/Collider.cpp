#include "physics/Collider.h"

namespace eng
{
    const ColliderDesc& Collider::GetDesc() const
    {
        return m_desc;
    }

    BoxCollider::BoxCollider(const glm::vec3& extents)
    {
        m_desc.type = ColliderType::Box;
        m_desc.halfExtents = extents * 0.5f;
    }

    SphereCollider::SphereCollider(float radius)
    {
        m_desc.type = ColliderType::Sphere;
        m_desc.radius = radius;
    }

    CapsuleCollider::CapsuleCollider(float radius, float height)
    {
        m_desc.type = ColliderType::Capsule;
        m_desc.radius = radius;
        m_desc.height = height;
    }
}
