#ifndef             __H__GAME_OBJECTS__
#define             __H__GAME_OBJECTS__

#include "engine.h"

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texcoord;
};

struct Mesh {
    public:
        std::vector<Vertex> vertices;
        std::vector<uint32_t> indices;
        glm::vec4 color;    // Making the entire mesh one color for now.

        GLuint VAO = 0;
        GLuint VBO = 0;
        GLuint EBO = 0;
};


class IUpdateable {
public:
    virtual void update(float dt) = 0;
    virtual ~IUpdateable() = default;
};

class IDrawable {
public:
    virtual void draw() = 0;
    virtual ~IDrawable() = default;
};

class Component {
public:
    virtual ~Component() = default;
};

class UpdateComponent : public Component, public IUpdateable {
    void update(float dt) override { /* ... */ }
};

class DrawComponent : public Component, public IDrawable {
    public:
        glm::mat4 transform = glm::mat4(1.0f);
        Mesh mesh;

    void draw() override { /* ... */ }
};

class GameObject {
public:
    template<typename T>
    T* get() {
        for (auto& c : components)
            if (auto p = dynamic_cast<T*>(c.get()))
                return p;
        return nullptr;
    }

    void add(std::unique_ptr<Component> c) {
        components.push_back(std::move(c));
    }

private:
    std::vector<std::unique_ptr<Component>> components;
};

#endif