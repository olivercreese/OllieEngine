#include "physics/RigidBody.h"
#include "Engine.h"

namespace eng
{
    RigidBody::RigidBody(BodyType type, const std::shared_ptr<Collider>& collider, float mass, float friction)
        : m_type(type), m_collider(collider), m_mass(mass), m_friction(friction)
    {
    }

    RigidBody::~RigidBody()
    {
        RemoveFromWorld();
    }

    void RigidBody::AddToWorld()
    {
        if (!m_collider || IsAddedToWorld())
        {
            return;
        }

        BodyDesc desc;
        desc.type = m_type;
        desc.collider = m_collider->GetDesc();
        desc.mass = m_mass;
        desc.friction = m_friction;
        desc.position = m_position;
        desc.rotation = m_rotation;

        m_handle = Engine::GetInstance().GetPhysicsAPI().CreateBody(desc);
    }

    void RigidBody::RemoveFromWorld()
    {
        if (IsAddedToWorld())
        {
            Engine::GetInstance().GetPhysicsAPI().DestroyBody(m_handle);
            m_handle = InvalidPhysicsHandle;
        }
    }

    bool RigidBody::IsAddedToWorld() const
    {
        return m_handle != InvalidPhysicsHandle;
    }

    BodyType RigidBody::GetType() const
    {
        return m_type;
    }

    void RigidBody::SetPosition(const glm::vec3& pos)
    {
        m_position = pos;
        if (IsAddedToWorld())
        {
            Engine::GetInstance().GetPhysicsAPI().SetBodyTransform(m_handle, m_position, GetRotation());
        }
    }

    glm::vec3 RigidBody::GetPosition() const
    {
        if (IsAddedToWorld())
        {
            return Engine::GetInstance().GetPhysicsAPI().GetBodyPosition(m_handle);
        }
        return m_position;
    }

    void RigidBody::SetRotation(const glm::quat& rot)
    {
        m_rotation = rot;
        if (IsAddedToWorld())
        {
            Engine::GetInstance().GetPhysicsAPI().SetBodyTransform(m_handle, GetPosition(), m_rotation);
        }
    }

    glm::quat RigidBody::GetRotation() const
    {
        if (IsAddedToWorld())
        {
            return Engine::GetInstance().GetPhysicsAPI().GetBodyRotation(m_handle);
        }
        return m_rotation;
    }
}
