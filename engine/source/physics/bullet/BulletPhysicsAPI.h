#pragma once
#include "physics/PhysicsAPI.h"
#include <memory>
#include <unordered_map>

class btBroadphaseInterface;
class btDefaultCollisionConfiguration;
class btCollisionDispatcher;
class btSequentialImpulseConstraintSolver;
class btDiscreteDynamicsWorld;
class btGhostPairCallback;
class btCollisionShape;
class btMotionState;
class btRigidBody;
class btPairCachingGhostObject;
class btKinematicCharacterController;

namespace eng
{
    // Bullet implementation of PhysicsAPI. This is the only place in the engine that uses bt* types.
    class BulletPhysicsAPI : public PhysicsAPI
    {
    public:
        BulletPhysicsAPI();
        ~BulletPhysicsAPI() override;

        bool Init() override;
        void Step(float deltaTime) override;

        // Bodies
        BodyHandle CreateBody(const BodyDesc& desc) override;
        void DestroyBody(BodyHandle body) override;
        void SetBodyTransform(BodyHandle body, const glm::vec3& position, const glm::quat& rotation) override;
        glm::vec3 GetBodyPosition(BodyHandle body) override;
        glm::quat GetBodyRotation(BodyHandle body) override;

        // Character
        CharacterHandle CreateCharacter(float radius, float height, const glm::vec3& position) override;
        void DestroyCharacter(CharacterHandle character) override;
        void CharacterWalk(CharacterHandle character, const glm::vec3& direction) override;
        void CharacterJump(CharacterHandle character, const glm::vec3& direction) override;
        bool CharacterOnGround(CharacterHandle character) override;
        glm::vec3 GetCharacterPosition(CharacterHandle character) override;
        glm::quat GetCharacterRotation(CharacterHandle character) override;

    private:
        // Everything Bullet needs for one body. The backend owns all of it now,
        // so the shape and motion state get deleted together with the body.
        struct BodyData
        {
            std::unique_ptr<btCollisionShape> shape;
            std::unique_ptr<btMotionState> motionState;
            std::unique_ptr<btRigidBody> body;
        };

        struct CharacterData
        {
            std::unique_ptr<btCollisionShape> shape;
            std::unique_ptr<btPairCachingGhostObject> ghost;
            std::unique_ptr<btKinematicCharacterController> controller;
        };

        BodyData* FindBody(BodyHandle body);
        CharacterData* FindCharacter(CharacterHandle character);

        std::unique_ptr<btBroadphaseInterface> m_broadPhase;
        std::unique_ptr<btDefaultCollisionConfiguration> m_collisionConfig;
        std::unique_ptr<btCollisionDispatcher> m_dispatcher;
        std::unique_ptr<btSequentialImpulseConstraintSolver> m_solver;
        std::unique_ptr<btGhostPairCallback> m_ghostPairCallback;
        std::unique_ptr<btDiscreteDynamicsWorld> m_world;

        std::unordered_map<BodyHandle, BodyData> m_bodies;
        std::unordered_map<CharacterHandle, CharacterData> m_characters;
        uint32_t m_nextHandle = 1;
    };
}
