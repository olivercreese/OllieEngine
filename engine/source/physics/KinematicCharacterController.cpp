#include "physics/KinematicCharacterController.h"
#include "Engine.h"

namespace eng
{
    KinematicCharacterController::KinematicCharacterController(float radius, float height, const glm::vec3& position)
        :   m_height(height), m_radius(radius)
    {
        m_handle = Engine::GetInstance().GetPhysicsAPI().CreateCharacter(m_radius, m_height, position);
    }

    KinematicCharacterController::~KinematicCharacterController()
    {
        Engine::GetInstance().GetPhysicsAPI().DestroyCharacter(m_handle);
    }

    glm::vec3 KinematicCharacterController::GetPosition() const
    {
        // Lift from the capsule centre up to where the camera sits
        const glm::vec3 offset(0.0f, m_height + 0.05f + m_radius, 0.0f);
        return Engine::GetInstance().GetPhysicsAPI().GetCharacterPosition(m_handle) + offset;
    }

    glm::quat KinematicCharacterController::GetRotation() const
    {
        return Engine::GetInstance().GetPhysicsAPI().GetCharacterRotation(m_handle);
    }

    void KinematicCharacterController::Walk(const glm::vec3& direction)
    {
        Engine::GetInstance().GetPhysicsAPI().CharacterWalk(m_handle, direction);
    }

    void KinematicCharacterController::Jump(const glm::vec3& direction)
    {
        if (OnGround())
        {
            Engine::GetInstance().GetPhysicsAPI().CharacterJump(m_handle, direction);
        }
    }

    bool KinematicCharacterController::OnGround() const
    {
        return Engine::GetInstance().GetPhysicsAPI().CharacterOnGround(m_handle);
    }
}
