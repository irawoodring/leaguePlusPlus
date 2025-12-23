#include <SDL3/SDL.h>
#include "engine.h"

int main(int argc, char** argv){
    Engine::instance().init();
    GameObject boat = Engine::instance().loadOBJ("./assets/airboat.obj");
    Engine::instance().add_drawable(boat);
    GameObject cow = Engine::instance().loadOBJ("./assets/cow.obj");
    Engine::instance().add_drawable(cow);
    Engine::instance().run();
    Engine::instance().shutdown();
}
