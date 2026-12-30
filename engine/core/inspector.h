// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/core/inspector.h
//
// Shows what an entity is made of, while the game is paused.
//
// "Why does my enemy not move?" is hard to answer by staring at the code. It is
// often easier to look at the enemy itself. Is its speed zero? Does it have a
// body at all? Does its script remember what you think it does?
//
// Press F2 to pause a game, and click something.

#ifndef LEAGUE_ENGINE_CORE_INSPECTOR_H_
#define LEAGUE_ENGINE_CORE_INSPECTOR_H_
#include <string>
#include <vector>

#include "engine/core/scene.h"
#include "engine/math/vec2.h"
#include "engine/services/renderer.h"
#include "engine/world/entity.h"
#include "engine/world/world.h"

namespace league {

// Remembers which entity was clicked, and describes it on the screen. The
// Engine has one, and only shows it during a pause.
class Inspector {
 public:
  // Chooses the entity that is drawn at this place in the world, in metres.
  // If there are several, it takes the one in front. If there is none,
  // nothing is chosen any more.
  void Select(World& world, Vec2 place);

  // Forgets the choice. A new scene has other entities, with the same ids.
  void Clear() { selected_ = 0; }

  // Returns the id of the chosen entity, or 0 if there is none.
  EntityId selected() const { return selected_; }

  // Returns the description of the chosen entity, line by line. It is
  // separate from Draw(), so that the tests can read it.
  std::vector<std::string> Describe(Scene& scene) const;

  // Draws a frame around the chosen entity, and a panel with its
  // description.
  void Draw(Scene& scene, Renderer& renderer) const;

 private:
  // An id, and not a pointer, because the entity may be destroyed while we
  // are looking at it.
  EntityId selected_ = 0;
};

}  // namespace league

#endif  // LEAGUE_ENGINE_CORE_INSPECTOR_H_
