// world.hpp: the box that holds every entity.

#pragma once
#include <vector>

#include "services/renderer.hpp"
#include "world/entity.hpp"

namespace eng {

// WHY WAIT?
// Imagine crossing names off a list while someone is still reading
// it aloud. They lose their place. A program does too: changing a
// vector in the middle of a loop over it is a classic cause of
// crashes. So we write down what is wanted, and do it all at the end
// of the step, when nobody is reading.
//
// Owns every entity in a scene.
//
// Spawning and destroying are delayed until flush(). Code can therefore loop
// over entities() and spawn or destroy as it goes, without the vector changing
// underneath it.
class World {
public:
    // "Spawn" is the games word for bringing something into
    // the world. It returns the id of the new entity, so
    // that you can refer to it later.
    EntityId spawn(Entity entity);

    // It is safe to destroy something twice, or
    // something that is already gone.
    void destroy(EntityId id);
    void clear();  // destroys everything, including entities still waiting

    // Null if there is no such living entity. Do not keep the pointer: the next
    // spawn or flush may move the entity in memory. Keep the id instead.
    Entity* find(EntityId id);

    // The first living entity with this tag, or null. It is handy for
    // things there is only one of, such as the player.
    Entity* findTag(const std::string& tag);

    // Every entity, for loops such as:
    //
    //     for (Entity& e : world.entities()) { ... }
    std::vector<Entity>& entities() { return active; }

    // Adds the newcomers, and removes the dead. The
    // engine calls it once per step.
    void flush();

    Camera camera;

private:
    // "active" are in the world. "pending" are
    // waiting for the next flush().
    // Both are sorted by id, because ids only go up. find() relies on it.
    std::vector<Entity> active;
    std::vector<Entity> pending;
    EntityId nextId = 1;
};

}  // namespace eng
