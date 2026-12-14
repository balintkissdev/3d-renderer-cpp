#ifndef SCENE_HPP
#define SCENE_HPP

#include "glm/vec3.hpp"

#include <string>
#include <unordered_map>
#include <vector>

enum class Model
{
    Cube,
    Teapot,
    Bunny,

    Count,
};

/// Node element that can be added or removed from the scene using the GUI.
/// TODO: Split down into ECS components
struct SceneNode
{
    std::string label;  /// Label used for display in GUI
    glm::vec3 position;
    glm::vec3 rotation;
    glm::vec3 color;  /// Material color in Linear color space
    float specularReflectivity;
    float shininess;
    Model model;

    SceneNode(const char* label, const Model model)
        : label{label}
        , position{0.0f}
        , rotation{0.0f}
        , color{0.0f, 0.8f, 1.0f}
        , specularReflectivity{1.0f}
        , shininess{64.0f}
        , model{model}
    {
    }
};

using SceneNodeCollection = std::vector<SceneNode>;

/// Scene tree containing list of entities the user is able to interact with and
/// the renderer can iterate on. A user is able to add or remove nodes from the
/// GUI.
///
/// TODO: This is not a real ECS yet.
/// TODO: Currently only supports adding models only
class Scene
{
public:
    /// Adding a node with the same label resolves duplicate labels and appends
    /// an occurence number to avoid name collisions.
    void add(SceneNode node);
    void remove(const size_t nodeIndex);
    SceneNode& get(const size_t nodeIndex);
    [[nodiscard]] const SceneNodeCollection& children() const;

private:
    SceneNodeCollection m_children;
    std::unordered_map<std::string, size_t> m_duplicateLabelResolver;
};

inline SceneNode& Scene::get(const size_t nodeIndex)
{
    return m_children[nodeIndex];
}

inline const SceneNodeCollection& Scene::children() const
{
    return m_children;
}

#endif

