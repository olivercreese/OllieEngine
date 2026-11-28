#pragma once
#include "scene/Component.h"
#include <memory>


namespace eng
{
    class Mesh;
    class Material;

    class MeshComponent : public Component
    {
        COMPONENT(MeshComponent)
    public:
        MeshComponent() = default;
        MeshComponent(const std::shared_ptr<Mesh>& mesh, const std::shared_ptr<Material>& material);

        void Update(float deltaTime) override;
        void LoadProperties(const nlohmann::json& json) override;

        void SetMaterial(const std::shared_ptr<Material>& material);
        void SetMesh(const std::shared_ptr<Mesh>& mesh);

    private:
        std::shared_ptr<Material> m_material;
        std::shared_ptr<Mesh> m_mesh;

    };

}