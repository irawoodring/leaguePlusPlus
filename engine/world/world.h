// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/world/world.h
//
// The box that holds every entity.

#ifndef LEAGUE_ENGINE_WORLD_WORLD_H_
#define LEAGUE_ENGINE_WORLD_WORLD_H_
#include <string>
#include <vector>

#include "engine/services/renderer.h"
#include "engine/world/entity.h"

namespace league {

// Owns every entity in a scene. Example:
//
//     const EntityId id = world.Spawn(std::move(entity));
//     world.Destroy(id);
//
// Spawning and destroying are delayed until Flush(). Code can therefore loop
// over entities() and spawn or destroy as it goes, without the vector changing
// underneath it.
//
// WHY WAIT?
// Imagine crossing names off a list while someone is still reading it aloud.
// They lose their place. A program does too: changing a vector in the middle of
// a loop over it is a classic cause of crashes. So we write down what is
// wanted, and do it all at the end of the step, when nobody is reading.
class World {
 public:
  World() = default;

  // Two worlds cannot share their entities. See window.h.
  World(const World&) = delete;
  World& operator=(const World&) = delete;

  // Adds an entity, and returns its new id, so that you can refer to it
  // later. "Spawn" is the games word for bringing something into the world.
  //
  // The entity is passed without a "&", so this function gets one of its own.
  // An Entity cannot be copied, so you have to hand yours over:
  // world.Spawn(std::move(entity)). Do not use your variable after that. Use
  // the id, and Find().
  EntityId Spawn(Entity entity);

  // Removes an entity. It is safe to destroy something twice, or something
  // that is already gone.
  void Destroy(EntityId id);

  // Destroys everything, including entities that are still waiting.
  void Clear();

  // Returns the living entity with this id, or null if there is none. Do not
  // keep the pointer: the next spawn or flush may move the entity in memory.
  // Keep the id instead.
  Entity* Find(EntityId id);

  // Returns the first living entity with this tag, or null. It is handy for
  // things there is only one of, such as the player.
  Entity* FindTag(const std::string& tag);

  // Returns every entity, for loops such as:
  //
  //     for (Entity& e : world.entities()) { ... }
  std::vector<Entity>& entities() { return active_; }

  // Adds the newcomers, and removes the dead. The engine calls it once per
  // step.
  void Flush();

  // Returns the view of this world that gets drawn. The result is a reference,
  // so you can change it:
  //
  //     world.camera().center = {3, 2};
  //
  // The second version is for a World that may not be changed.
  Camera& camera() { return camera_; }
  const Camera& camera() const { return camera_; }

 private:
  // "active_" are in the world. "pending_" are waiting for the next Flush().
  // Both are sorted by id, because ids only go up. Find() relies on it.
  std::vector<Entity> active_;
  std::vector<Entity> pending_;
  EntityId next_id_ = 1;
  Camera camera_;
};

}  // namespace league

#endif  // LEAGUE_ENGINE_WORLD_WORLD_H_
