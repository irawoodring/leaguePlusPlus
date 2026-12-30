// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/core/scene.hpp
//
// One screen of a game.
//
// INHERITANCE AND VIRTUAL FUNCTIONS
// The engine runs the game, but cannot know what your game does. So it offers a
// Scene with some empty functions. You write a class that INHERITS from it, and
// fill in the ones you need:
//
//     class Level : public Scene {
//         void update(Services& services, float dt) override { ... }
//     };
//
// "virtual" means "a child class may replace this". When the engine calls
// scene->update(), it runs YOUR version, although it only knows that it has
// some kind of Scene.
//
// We said that inheritance is a poor way to describe game objects. Here it is a
// good fit, because there is one simple level of it, and it will not grow.

#ifndef LEAGUE_ENGINE_CORE_SCENE_HPP_
#define LEAGUE_ENGINE_CORE_SCENE_HPP_
#include <memory>
#include <string>
#include <vector>

#include "services/services.hpp"
#include "systems/physics.hpp"
#include "world/world.hpp"

namespace eng {

// One screen of a game, such as a title or a level. Games inherit from this.
//
// Any class with virtual functions needs a virtual destructor. Otherwise,
// deleting a Level through a Scene pointer would clean up only half of it.
class Scene {
public:
    // Any class with virtual functions needs a virtual destructor. Otherwise,
    // deleting a Level through a Scene pointer would clean up only half of it.
    virtual ~Scene() = default;

    // Called once, when the scene begins. Spawn your entities here. A parameter
    // without a name is one that this version does not use.
    virtual void start(Services&) {}

    // Called 60 times a second. The rules of the game go here. The float is the
    // length of the step, in seconds.
    virtual void update(Services&, float) {}

    // Called for each new contact, just after the physics has moved everything.
    virtual void onContact(Services&, const Contact&) {}

    // Called after the world has been drawn, for scores and menus. Use the
    // renderer's screen functions.
    virtual void drawOverlay(Renderer&) {}

    // Returns more lines for the inspector to show about this entity. If your
    // scene keeps facts of its own, such as health, you can add them here:
    //
    //     std::vector<std::string> describe(EntityId id) override {
    //         if (id != player) return {};
    //         return {"health: " + std::to_string(health)};
    //     }
    virtual std::vector<std::string> describe(EntityId) { return {}; }

    // Members are destroyed in reverse order, so the entities (which own
    // bodies) go first, and then the physics world those bodies live in.
    Physics physics;
    World world;

    // The colour behind everything: red, green, blue and alpha.
    Color background{40, 44, 60, 255};

protected:
    // Switches to another scene. This takes effect at the end of the step, when
    // it is safe to delete this scene.
    //
    // "protected" is half way between public and private. Your scene may use
    // this, but code outside may not.
    //
    // A unique_ptr is the ONLY owner of the scene. It cannot be copied, because
    // then there would be two. So it is handed on, like a key: from the caller
    // to the parameter "scene", and with std::move from there to "next". Later,
    // the Engine takes it from "next". See BodyHandle in entity.hpp for more
    // about moving.
    //
    // When you call this, you do not need std::move yourself. The result of
    // make_unique has no name, so C++ moves it for you:
    //
    //     changeTo(std::make_unique<TitleScene>("PONG"));
    void changeTo(std::unique_ptr<Scene> scene) { next = std::move(scene); }

private:
    // A "friend" may use our private parts. Only the engine needs to see which
    // scene comes next.
    friend class Engine;
    std::unique_ptr<Scene> next;
};

}  // namespace eng

#endif  // LEAGUE_ENGINE_CORE_SCENE_HPP_
