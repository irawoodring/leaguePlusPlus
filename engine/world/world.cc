// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/world/world.cc
//
// Adding, finding and removing entities.

// This also includes entity.h, where BodyHandle is described.
#include "engine/world/world.h"

// The full Box2D library, which is needed to destroy bodies.
#include <box2d/box2d.h>

#include <algorithm>

// <iterator> has std::back_inserter, and <utility> has std::exchange, std::move
// and std::swap. All of them are used below.
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "engine/world/entity.h"

namespace league {

// The body may already be gone, if the whole physics world was destroyed first.
// So ask Box2D whether it still exists.
BodyHandle::~BodyHandle() {
  if (b2Body_IsValid(id_)) {
    b2DestroyBody(id_);
  }
}

// The move constructor. It takes the body, and leaves the other handle empty.
// If both kept it, it would be destroyed twice.
//
// std::exchange(x, y) puts y into x, and gives back what was in x before. So
// this one line does two things. It is short for:
//
//     id = other.id;              // Take the body.
//     other.id = b2_nullBodyId;   // Leave nothing behind.
//
// Say that a holds body 7, and we write "BodyHandle b = std::move(a);":
//
//     before:   a = 7
//     after:    a = nothing,   b = 7
//
// When a is destroyed later, its destructor finds nothing, and does nothing.
// Body 7 is destroyed once, by b.
BodyHandle::BodyHandle(BodyHandle&& other) noexcept
    : id_(std::exchange(other.id_, b2_nullBodyId)) {}

// The move assignment. This time we may already have a body of our own, and it
// must not be forgotten, or nobody would ever destroy it.
//
// Swapping is a neat way to do that. We get the new body, and "other" gets our
// old one, and cleans it up when it is destroyed. Say that a holds 7 and b
// holds 4, and we write "b = std::move(a);":
//
//     before:   a = 7,   b = 4
//     after:    a = 4,   b = 7
//
// "return *this" gives back the object itself, as with "+=" in vec2.h.
BodyHandle& BodyHandle::operator=(BodyHandle&& other) noexcept {
  std::swap(id_, other.id_);  // `other` now destroys our old body
  return *this;
}

// "next_id_++" uses the number, and then adds one to it. So every entity gets a
// different id: 1, 2, 3, and so on.
EntityId World::Spawn(Entity entity) {
  entity.id = next_id_++;

  // It was in the same place one step ago, as far as drawing is concerned.
  entity.previous = entity.transform;

  // Join the queue. "entity" is a variable of this function, and it would be
  // gone at the closing bracket anyway. So we let the vector take what is
  // inside.
  //
  // We must use std::move, because an Entity cannot be copied. Without it,
  // the compiler refuses. BodyHandle, in entity.h, explains why.
  pending_.push_back(std::move(entity));

  // From here on, we must not use "entity", because it has been emptied. That
  // is why we ask the vector for the id. back() is the last item in it, which
  // is the one we just added.
  return pending_.back().id;
}

// An if can both make a variable and test it. If Find() returns null, there is
// nothing to do.
//
// We only mark the entity here. It is removed in Flush().
void World::Destroy(EntityId id) {
  if (Entity* entity = Find(id)) {
    entity->alive = false;
  }
}

// Used when changing to another level.
void World::Clear() {
  for (Entity& e : active_) {
    e.alive = false;
  }
  for (Entity& e : pending_) {
    e.alive = false;
  }
}

// Returns the entity with this id from a list sorted by id, or null.
//
// BINARY SEARCH
// To find a word in a dictionary, you do not read every page. You open it in
// the middle, see whether you are too far on, and throw away half. Repeat, and
// twenty steps are enough for a million words. It only works because the
// dictionary is in order, and our lists are in order of id.
//
// lower_bound finds the first entity whose id is not smaller than ours. That is
// either the one we want, or proof that it is not there.
static Entity* FindIn(std::vector<Entity>& list, EntityId id) {
  const auto found =
      std::ranges::lower_bound(list, id, {}, &Entity::id);  // binary search
  if (found == list.end() || found->id != id || !found->alive) {
    return nullptr;
  }

  // "*found" is the entity at this position, and "&" takes its address.
  // Together they turn an iterator into an ordinary pointer.
  return &*found;
}

// Look in the main list first, and then among those still waiting.
Entity* World::Find(EntityId id) {
  // Most entities are in here, so it makes sense to try this one first.
  if (Entity* entity = FindIn(active_, id)) {
    return entity;
  }
  return FindIn(pending_, id);
}

// Tags are in no special order, so here we do have to look at every entity. The
// outer loop goes through the two lists, using a pointer to each.
Entity* World::FindTag(const std::string& tag) {
  for (std::vector<Entity>* list : {&active_, &pending_}) {
    for (Entity& e : *list) {
      if (e.alive && e.tag == tag) {
        return &e;
      }
    }
  }
  return nullptr;
}

// Move everybody who is waiting onto the end of the main list. They all have
// higher ids than anyone already there, so the list stays in order.
void World::Flush() {
  // This is a cousin of std::move, and this one really does move things! It
  // goes through a whole list, and moves every item in it. std::back_inserter
  // means "add each one at the end of this list".
  //
  // Afterwards, "pending_" is as long as before, but its entities are empty
  // shells. So the next thing to do is to throw those away.
  std::ranges::move(pending_, std::back_inserter(active_));

  // Now the queue is really empty.
  pending_.clear();

  // Remove every entity for which the small function (a lambda) says true.
  // Their destructors run now, which also destroys their bodies.
  std::erase_if(active_, [](const Entity& e) { return !e.alive; });
}

}  // namespace league
