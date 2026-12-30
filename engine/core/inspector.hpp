// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/core/inspector.hpp
//
// Shows what an entity is made of, while the game is paused.
//
// "Why does my enemy not move?" is hard to answer by staring at the code. It is
// often easier to look at the enemy itself. Is its speed zero? Does it have a
// body at all? Does its script remember what you think it does?
//
// Press F2 to pause a game, and click something.

#ifndef LEAGUE_ENGINE_CORE_INSPECTOR_HPP_
#define LEAGUE_ENGINE_CORE_INSPECTOR_HPP_
#include <string>
#include <vector>

#include "core/scene.hpp"

namespace eng {

// Remembers which entity was clicked, and describes it on the screen. The
// Engine has one, and only shows it during a pause.
class Inspector {
public:
    // Chooses the entity that is drawn at this place in the world, in metres.
    // If there are several, it takes the one in front. If there is none,
    // nothing is chosen any more.
    void select(World& world, Vec2 place);

    // Forgets the choice. A new scene has other entities, with the same ids.
    void clear() { selected = 0; }

    // Returns the id of the chosen entity, or 0 if there is none.
    EntityId selection() const { return selected; }

    // Returns the description of the chosen entity, line by line. It is
    // separate from draw(), so that the tests can read it.
    std::vector<std::string> describe(Scene& scene) const;

    // Draws a frame around the chosen entity, and a panel with its
    // description.
    void draw(Scene& scene, Renderer& renderer) const;

private:
    // An id, and not a pointer, because the entity may be destroyed while we
    // are looking at it.
    EntityId selected = 0;
};

}  // namespace eng

#endif  // LEAGUE_ENGINE_CORE_INSPECTOR_HPP_
