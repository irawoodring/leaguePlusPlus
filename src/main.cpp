#include <SDL3/SDL.h>
#include "engine.h"

int main(int argc, char** argv){
    Engine::instance().init();
    GameObject boat = Engine::instance().loadOBJ("./assets/airboat.obj");
    boat.mesh.color = glm::vec4{0.2f, 0.3f, 0.25f, 1.0f};

    Engine::instance().add_drawable(boat);
    GameObject cow = Engine::instance().loadOBJ("./assets/cow.obj");
    cow.mesh.color = glm::vec4{1.0f, 1.0f, 1.0f, 1.0f};
    //cow.transform = glm::mat4(1.0f);
    glm::vec3 meshPos(2.0f, 4.0f, 0.0f); // Example position
    cow.transform = glm::translate(cow.transform, meshPos);
    Engine::instance().add_drawable(cow);
    Engine::instance().run();
    Engine::instance().shutdown();
}
