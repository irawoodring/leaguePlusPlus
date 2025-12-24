#include <SDL3/SDL.h>
#include "engine.h"

int main(int argc, char** argv){
    Engine::instance().init();
    GameObject* boat = Engine::instance().loadOBJ("./assets/airboat.obj");
    boat->get<DrawComponent>()->mesh.color = glm::vec4{0.2f, 0.3f, 0.25f, 1.0f};
    Engine::instance().add_game_object(boat);

    Engine::instance().run();
    Engine::instance().shutdown();
}
