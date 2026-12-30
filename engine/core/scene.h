// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/core/scene.h
//
// One screen of a game.
//
// INHERITANCE AND VIRTUAL FUNCTIONS
// The engine runs the game, but cannot know what your game does. So it offers a
// Scene with some empty functions. You write a class that INHERITS from it, and
// fill in the ones you need:
//
//     class Level : public Scene {
//         void Update(Services& services, float dt) override { ... }
//     };
//
// "virtual" means "a child class may replace this". When the engine calls
// scene->Update(), it runs YOUR version, although it only knows that it has
// some kind of Scene.
//
// We said that inheritance is a poor way to describe game objects. Here it is a
// good fit, because there is one simple level of it, and it will not grow.

#ifndef LEAGUE_ENGINE_CORE_SCENE_H_
#define LEAGUE_ENGINE_CORE_SCENE_H_
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "engine/math/shapes.h"
#include "engine/services/renderer.h"
#include "engine/services/services.h"
#include "engine/systems/physics.h"
#include "engine/world/entity.h"
#include "engine/world/world.h"

namespace league {

// One screen of a game, such as a title or a level. Games inherit from this.
//
// Any class with virtual functions needs a virtual destructor. Otherwise,
// deleting a Level through a Scene pointer would clean up only half of it.
class Scene {
 public:
  // "= default" asks the compiler to write the usual version for us.
  Scene() = default;

  // A scene owns its world, so it cannot be copied. See window.h.
  Scene(const Scene&) = delete;
  Scene& operator=(const Scene&) = delete;

  // Any class with virtual functions needs a virtual destructor. Otherwise,
  // deleting a Level through a Scene pointer would clean up only half of it.
  virtual ~Scene() = default;

  // Called once, when the scene begins. Spawn your entities here. A parameter
  // whose name is only a comment is one that this version does not use.
  virtual void Start(Services& /*services*/) {}

  // Called 60 times a second. The rules of the game go here. "dt" is the
  // length of the step, in seconds.
  virtual void Update(Services& /*services*/, float /*dt*/) {}

  // Called for each new contact, just after the physics has moved everything.
  virtual void OnContact(Services& /*services*/, const Contact& /*contact*/) {}

  // Called after the world has been drawn, for scores and menus. Use the
  // renderer's screen functions.
  virtual void DrawOverlay(Renderer& /*renderer*/) {}

  // Returns more lines for the inspector to show about this entity. If your
  // scene keeps facts of its own, such as health, you can add them here:
  //
  //     std::vector<std::string> Describe(EntityId id) override {
  //         if (id != player) return {};
  //         return {"health: " + std::to_string(health)};
  //     }
  virtual std::vector<std::string> Describe(EntityId /*id*/) { return {}; }

  // These return the entities of this scene, and the laws of nature that they
  // obey. The results are references, so you can change what they refer to:
  //
  //     world().Spawn(std::move(entity));
  //
  // The members themselves are private, and end in "_". Functions like these,
  // which only give access to a member, are called ACCESSORS.
  World& world() { return world_; }
  Physics& physics() { return physics_; }

  // Returns, and changes, the colour behind everything: red, green, blue and
  // alpha.
  Color background() const { return background_; }
  void set_background(Color color) { background_ = color; }

 protected:
  // Switches to another scene. This takes effect at the end of the step, when
  // it is safe to delete this scene.
  //
  // "protected" is half way between public and private. Your scene may use
  // this, but code outside may not.
  //
  // A unique_ptr is the ONLY owner of the scene. It cannot be copied, because
  // then there would be two. So it is handed on, like a key: from the caller
  // to the parameter "scene", and with std::move from there to "next_". Later,
  // the Engine takes it from "next_". See BodyHandle in entity.h for more
  // about moving.
  //
  // When you call this, you do not need std::move yourself. The result of
  // make_unique has no name, so C++ moves it for you:
  //
  //     ChangeTo(std::make_unique<TitleScene>("PONG"));
  void ChangeTo(std::unique_ptr<Scene> scene) { next_ = std::move(scene); }

 private:
  // A "friend" may use our private parts. Only the engine needs to see which
  // scene comes next.
  friend class Engine;
  std::unique_ptr<Scene> next_;

  // Members are destroyed in reverse order, so the entities (which own
  // bodies) go first, and then the physics world those bodies live in.
  Physics physics_;
  World world_;
  Color background_{40, 44, 60, 255};
};

}  // namespace league

#endif  // LEAGUE_ENGINE_CORE_SCENE_H_
