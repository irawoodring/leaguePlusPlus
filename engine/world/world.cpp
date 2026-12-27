// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/world/world.cpp
//
// Adding, finding and removing entities.

// This also includes entity.hpp, where BodyHandle is described.
#include "world/world.hpp"

// The full Box2D library, which is needed to destroy bodies.
#include <box2d/box2d.h>

#include <algorithm>

// <iterator> has std::back_inserter, and <utility> has std::exchange, std::move
// and std::swap. All of them are used below.
#include <iterator>
#include <utility>

namespace eng {

// The body may already be gone, if the whole physics world was destroyed first.
// So ask Box2D whether it still exists.
BodyHandle::~BodyHandle() {
    if (b2Body_IsValid(id)) b2DestroyBody(id);
}

// std::exchange puts a new value in, and gives the old one back. So in one
// step, we take other's id and leave it with "no body".
//
// Moving takes the body and leaves the other handle empty. If both kept it, it
// would be destroyed twice.
BodyHandle::BodyHandle(BodyHandle&& other) noexcept
    : id(std::exchange(other.id, b2_nullBodyId)) {}

// Swapping is a neat way to replace something. We get the new body, and "other"
// gets our old one, and cleans it up when it is destroyed.
BodyHandle& BodyHandle::operator=(BodyHandle&& other) noexcept {
    std::swap(id, other.id);  // `other` now destroys our old body
    return *this;
}

// "nextId++" uses the number, and then adds one to it. So every entity gets a
// different id: 1, 2, 3, and so on.
EntityId World::spawn(Entity entity) {
    entity.id = nextId++;

    // It was in the same place one step ago, as far as drawing is concerned.
    entity.previous = entity.transform;

    // Join the queue. We must use std::move, because an Entity cannot be
    // copied. back() is the last item in the vector, which is the one we just
    // added.
    pending.push_back(std::move(entity));
    return pending.back().id;
}

// An if can both make a variable and test it. If find() returns null, there is
// nothing to do.
//
// We only mark the entity here. It is removed in flush().
void World::destroy(EntityId id) {
    if (Entity* entity = find(id)) entity->alive = false;
}

// Used when changing to another level.
void World::clear() {
    for (Entity& e : active) e.alive = false;
    for (Entity& e : pending) e.alive = false;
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
static Entity* findIn(std::vector<Entity>& list, EntityId id) {
    const auto found = std::ranges::lower_bound(list, id, {}, &Entity::id);  // binary search
    if (found == list.end() || found->id != id || !found->alive) return nullptr;

    // "*found" is the entity at this position, and "&" takes its address.
    // Together they turn an iterator into an ordinary pointer.
    return &*found;
}

// Look in the main list first, and then among those still waiting.
Entity* World::find(EntityId id) {
    // Most entities are in here, so it makes sense to try this one first.
    if (Entity* entity = findIn(active, id)) return entity;
    return findIn(pending, id);
}

// Tags are in no special order, so here we do have to look at every entity. The
// outer loop goes through the two lists, using a pointer to each.
Entity* World::findTag(const std::string& tag) {
    for (std::vector<Entity>* list : {&active, &pending})
        for (Entity& e : *list)
            if (e.alive && e.tag == tag) return &e;
    return nullptr;
}

// Move everybody who is waiting onto the end of the main list. They all have
// higher ids than anyone already there, so the list stays in order.
void World::flush() {
    std::ranges::move(pending, std::back_inserter(active));

    // The queue is empty again.
    pending.clear();

    // Remove every entity for which the small function (a lambda) says true.
    // Their destructors run now, which also destroys their bodies.
    std::erase_if(active, [](const Entity& e) { return !e.alive; });
}

}  // namespace eng
