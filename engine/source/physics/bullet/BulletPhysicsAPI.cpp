#include "physics/bullet/BulletPhysicsAPI.h"

#include <btBulletCollisionCommon.h>
#include <btBulletDynamicsCommon.h>
#include <BulletDynamics/Character/btKinematicCharacterController.h>
#include <BulletCollision/CollisionDispatch/btGhostObject.h>

namespace eng
{
    // Small helpers to convert between glm and Bullet math types
    static btVector3 ToBt(const glm::vec3& v)
    {
        return btVector3(btScalar(v.x), btScalar(v.y), btScalar(v.z));
    }

    static btQuaternion ToBt(const glm::quat& q)
    {
        return btQuaternion(btScalar(q.x), btScalar(q.y), btScalar(q.z), btScalar(q.w));
    }

    static glm::vec3 ToGlm(const btVector3& v)
    {
        return glm::vec3(v.x(), v.y(), v.z());
    }

    static glm::quat ToGlm(const btQuaternion& q)
    {
        return glm::quat(q.w(), q.x(), q.y(), q.z());
    }

    // Builds the Bullet shape that matches the engine's collider description
    static std::unique_ptr<btCollisionShape> CreateShape(const ColliderDesc& desc)
    {
        switch (desc.type)
        {
        case ColliderType::Box:
            return std::make_unique<btBoxShape>(ToBt(desc.halfExtents));
        case ColliderType::Sphere:
            return std::make_unique<btSphereShape>(btScalar(desc.radius));
        case ColliderType::Capsule:
            return std::make_unique<btCapsuleShape>(btScalar(desc.radius), btScalar(desc.height));
        }
        return nullptr;
    }

    BulletPhysicsAPI::BulletPhysicsAPI()
    {
    }

    BulletPhysicsAPI::~BulletPhysicsAPI()
    {
        // Take everything out of the world before it gets destroyed,
        // otherwise the world would touch objects that are already deleted
        if (m_world)
        {
            for (auto& [handle, character] : m_characters)
            {
                m_world->removeAction(character.controller.get());
                m_world->removeCollisionObject(character.ghost.get());
            }
            for (auto& [handle, body] : m_bodies)
            {
                m_world->removeRigidBody(body.body.get());
            }
        }
        m_characters.clear();
        m_bodies.clear();
        m_world.reset();
    }

    bool BulletPhysicsAPI::Init()
    {
        m_broadPhase = std::make_unique<btDbvtBroadphase>();
        m_collisionConfig = std::make_unique<btDefaultCollisionConfiguration>();
        m_dispatcher = std::make_unique<btCollisionDispatcher>(m_collisionConfig.get());
        m_solver = std::make_unique<btSequentialImpulseConstraintSolver>();
        m_world = std::make_unique<btDiscreteDynamicsWorld>(
            m_dispatcher.get(), m_broadPhase.get(), m_solver.get(), m_collisionConfig.get()
        );

        m_world->setGravity(btVector3(0, -9.81f, 0));

        // Needed by the character's ghost object. Set once here instead of once per character.
        m_ghostPairCallback = std::make_unique<btGhostPairCallback>();
        m_world->getBroadphase()->getOverlappingPairCache()->setInternalGhostPairCallback(m_ghostPairCallback.get());

        return true;
    }

    void BulletPhysicsAPI::Step(float deltaTime)
    {
        const btScalar fixedTimeStep = 1.0f / 60.0f;
        const int maxSubsteps = 4;
        m_world->stepSimulation(deltaTime, maxSubsteps, fixedTimeStep);
    }

    BulletPhysicsAPI::BodyData* BulletPhysicsAPI::FindBody(BodyHandle body)
    {
        auto it = m_bodies.find(body);
        return it != m_bodies.end() ? &it->second : nullptr;
    }

    BulletPhysicsAPI::CharacterData* BulletPhysicsAPI::FindCharacter(CharacterHandle character)
    {
        auto it = m_characters.find(character);
        return it != m_characters.end() ? &it->second : nullptr;
    }

    // ---------------- Bodies ----------------

    BodyHandle BulletPhysicsAPI::CreateBody(const BodyDesc& desc)
    {
        BodyData data;
        data.shape = CreateShape(desc.collider);
        if (!data.shape)
        {
            return InvalidPhysicsHandle;
        }

        // Bullet treats mass 0 as "doesn't move", so only dynamic bodies get a mass
        const btScalar mass = (desc.type == BodyType::Dynamic) ? btScalar(desc.mass) : btScalar(0);

        btVector3 inertia(0, 0, 0);
        if (mass > 0.0f)
        {
            data.shape->calculateLocalInertia(mass, inertia);
        }

        btTransform transform;
        transform.setIdentity();
        transform.setOrigin(ToBt(desc.position));
        transform.setRotation(ToBt(desc.rotation));
        data.motionState = std::make_unique<btDefaultMotionState>(transform);

        btRigidBody::btRigidBodyConstructionInfo info(mass, data.motionState.get(), data.shape.get(), inertia);
        data.body = std::make_unique<btRigidBody>(info);
        data.body->setFriction(desc.friction);

        if (desc.type == BodyType::Kinematic)
        {
            data.body->setCollisionFlags(data.body->getCollisionFlags() | btCollisionObject::CF_KINEMATIC_OBJECT);
            data.body->setActivationState(DISABLE_DEACTIVATION);
        }

        // Same filter as before the refactor: every body goes in the static group
        m_world->addRigidBody(data.body.get(), btBroadphaseProxy::StaticFilter, btBroadphaseProxy::AllFilter);

        const BodyHandle handle = m_nextHandle++;
        m_bodies.emplace(handle, std::move(data));
        return handle;
    }

    void BulletPhysicsAPI::DestroyBody(BodyHandle body)
    {
        auto it = m_bodies.find(body);
        if (it == m_bodies.end())
        {
            return;
        }

        m_world->removeRigidBody(it->second.body.get());
        m_bodies.erase(it);
    }

    void BulletPhysicsAPI::SetBodyTransform(BodyHandle body, const glm::vec3& position, const glm::quat& rotation)
    {
        auto data = FindBody(body);
        if (!data)
        {
            return;
        }

        btTransform transform;
        transform.setIdentity();
        transform.setOrigin(ToBt(position));
        transform.setRotation(ToBt(rotation));

        data->motionState->setWorldTransform(transform);
        data->body->setWorldTransform(transform);
    }

    glm::vec3 BulletPhysicsAPI::GetBodyPosition(BodyHandle body)
    {
        auto data = FindBody(body);
        return data ? ToGlm(data->body->getWorldTransform().getOrigin()) : glm::vec3(0.0f);
    }

    glm::quat BulletPhysicsAPI::GetBodyRotation(BodyHandle body)
    {
        auto data = FindBody(body);
        return data ? ToGlm(data->body->getWorldTransform().getRotation()) : glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    }

    // ---------------- Character ----------------

    CharacterHandle BulletPhysicsAPI::CreateCharacter(float radius, float height, const glm::vec3& position)
    {
        CharacterData data;
        data.shape = std::make_unique<btCapsuleShape>(btScalar(radius), btScalar(height));
        auto capsule = static_cast<btConvexShape*>(data.shape.get());

        data.ghost = std::make_unique<btPairCachingGhostObject>();
        btTransform start;
        start.setIdentity();
        start.setOrigin(ToBt(position));
        data.ghost->setWorldTransform(start);
        data.ghost->setCollisionShape(capsule);
        data.ghost->setCollisionFlags(data.ghost->getCollisionFlags() | btCollisionObject::CF_CHARACTER_OBJECT);

        const btScalar stepHeight = 0.35f;
        data.controller = std::make_unique<btKinematicCharacterController>(data.ghost.get(), capsule, stepHeight);
        data.controller->setMaxSlope(btRadians(50.0f));
        data.controller->setGravity(m_world->getGravity());

        m_world->addCollisionObject(
            data.ghost.get(),
            btBroadphaseProxy::CharacterFilter,
            btBroadphaseProxy::AllFilter & ~btBroadphaseProxy::SensorTrigger);
        m_world->addAction(data.controller.get());

        const CharacterHandle handle = m_nextHandle++;
        m_characters.emplace(handle, std::move(data));
        return handle;
    }

    void BulletPhysicsAPI::DestroyCharacter(CharacterHandle character)
    {
        auto it = m_characters.find(character);
        if (it == m_characters.end())
        {
            return;
        }

        m_world->removeAction(it->second.controller.get());
        m_world->removeCollisionObject(it->second.ghost.get());
        m_characters.erase(it);
    }

    void BulletPhysicsAPI::CharacterWalk(CharacterHandle character, const glm::vec3& direction)
    {
        if (auto data = FindCharacter(character))
        {
            data->controller->setWalkDirection(ToBt(direction));
        }
    }

    void BulletPhysicsAPI::CharacterJump(CharacterHandle character, const glm::vec3& direction)
    {
        if (auto data = FindCharacter(character))
        {
            data->controller->jump(ToBt(direction));
        }
    }

    bool BulletPhysicsAPI::CharacterOnGround(CharacterHandle character)
    {
        auto data = FindCharacter(character);
        return data ? data->controller->onGround() : false;
    }

    glm::vec3 BulletPhysicsAPI::GetCharacterPosition(CharacterHandle character)
    {
        auto data = FindCharacter(character);
        return data ? ToGlm(data->ghost->getWorldTransform().getOrigin()) : glm::vec3(0.0f);
    }

    glm::quat BulletPhysicsAPI::GetCharacterRotation(CharacterHandle character)
    {
        auto data = FindCharacter(character);
        return data ? ToGlm(data->ghost->getWorldTransform().getRotation()) : glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    }
}
