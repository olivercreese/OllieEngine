#pragma once
#include <glm/vec3.hpp>
#include <glm/gtc/quaternion.hpp>
#include <stdint.h>

namespace eng
{
    // Handles are plain ids that the backend gives out, the engine never looks inside them.
    // The backend keeps a table from handle to its own objects (e.g btRigidBody).
    // 0 is never given out, so it means "no body".
    using BodyHandle = uint32_t;
    using CharacterHandle = uint32_t;
    constexpr uint32_t InvalidPhysicsHandle = 0;

    enum class BodyType
    {
        Static,
        Dynamic,
        Kinematic
    };

    enum class ColliderType
    {
        Box,
        Sphere,
        Capsule
    };

    // Plain description of a collision shape. The backend builds its own shape from this.
    struct ColliderDesc
    {
        ColliderType type = ColliderType::Box;
        glm::vec3 halfExtents = glm::vec3(0.5f);    // box
        float radius = 0.5f;                        // sphere and capsule
        float height = 1.0f;                        // capsule, length of the middle part (without the end caps)
    };

    // Everything a backend needs to create a body in its world
    struct BodyDesc
    {
        BodyType type = BodyType::Static;
        ColliderDesc collider;
        float mass = 0.0f;
        float friction = 0.5f;
        glm::vec3 position = glm::vec3(0.0f);
        glm::quat rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    };

    // Abstract interface for physics. Only the backend (e.g BulletPhysicsAPI) talks to the physics library,
    // everything else in the engine goes through this class.
    class PhysicsAPI
    {
    public:
        virtual ~PhysicsAPI() = default;

        virtual bool Init() = 0;
        virtual void Step(float deltaTime) = 0;

        // Bodies
        virtual BodyHandle CreateBody(const BodyDesc& desc) = 0;
        virtual void DestroyBody(BodyHandle body) = 0;
        virtual void SetBodyTransform(BodyHandle body, const glm::vec3& position, const glm::quat& rotation) = 0;
        virtual glm::vec3 GetBodyPosition(BodyHandle body) = 0;
        virtual glm::quat GetBodyRotation(BodyHandle body) = 0;

        // Character (capsule that walks, jumps and slides along walls)
        virtual CharacterHandle CreateCharacter(float radius, float height, const glm::vec3& position) = 0;
        virtual void DestroyCharacter(CharacterHandle character) = 0;
        virtual void CharacterWalk(CharacterHandle character, const glm::vec3& direction) = 0;
        virtual void CharacterJump(CharacterHandle character, const glm::vec3& direction) = 0;
        virtual bool CharacterOnGround(CharacterHandle character) = 0;
        virtual glm::vec3 GetCharacterPosition(CharacterHandle character) = 0;   // centre of the capsule
        virtual glm::quat GetCharacterRotation(CharacterHandle character) = 0;
    };
}
