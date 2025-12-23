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
        virtual void update(float delta_time) = 0;
        virtual ~IUpdateable() = default;
};

class IDrawable {
    public:
        virtual void draw() = 0;
        virtual ~IDrawable() = default;
        
};

class GameObject {
    public:
        glm::mat4 transform = glm::mat4(1.0f);
        Mesh mesh;
};

class UGameObject: public GameObject, public IUpdateable {

};

class DGameObject: public GameObject, public IDrawable {
    
};

class DUGameObject: public GameObject, public IDrawable, public IUpdateable {

};

#endif