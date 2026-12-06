#pragma once
#include "physics/PhysicsAPI.h"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace eng
{
    // Engine side of the player's character. The capsule itself lives in the physics backend,
    // this class just holds its handle and adds the engine's own rules (eye height, only jump when grounded).
    class KinematicCharacterController
    {
    public:
        KinematicCharacterController(float radius, float height, const glm::vec3& position);
        ~KinematicCharacterController();

        glm::vec3 GetPosition() const;
        glm::quat GetRotation() const;

        void Walk(const glm::vec3& direction);
        void Jump(const glm::vec3& direction);
        bool OnGround() const;

    private:
        float m_height = 1.2f;
        float m_radius = 0.4f;

        CharacterHandle m_handle = InvalidPhysicsHandle;
    };
}
