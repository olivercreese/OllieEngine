#pragma once
#include "physics/PhysicsAPI.h"
#include "physics/Collider.h"
#include <glm/gtc/quaternion.hpp>

#include <memory>

namespace eng
{
    // Engine side of a physics body. It keeps its settings until AddToWorld(),
    // then the PhysicsAPI creates the real body and hands back a handle.
    class RigidBody
    {
    public:
        RigidBody(BodyType type, const std::shared_ptr<Collider>& collider, float mass, float friction);
        ~RigidBody();

        void AddToWorld();
        void RemoveFromWorld();
        bool IsAddedToWorld() const;

        BodyType GetType() const;

        void SetPosition(const glm::vec3& pos);
        glm::vec3 GetPosition() const;
        void SetRotation(const glm::quat& rot);
        glm::quat GetRotation() const;

    private:
        BodyHandle m_handle = InvalidPhysicsHandle;
        BodyType m_type = BodyType::Static;
        std::shared_ptr<Collider> m_collider;
        float m_mass = 0.0f;
        float m_friction = 0.5f;

        // Used before the body is in the world (and passed in when it gets created)
        glm::vec3 m_position = glm::vec3(0.0f);
        glm::quat m_rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    };
}
