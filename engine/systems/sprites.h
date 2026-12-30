// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/systems/sprites.h
//
// Draws and animates every entity that has a Sprite.
//
// This system has no memory of its own, so it does not need to be a class. A
// few plain functions are enough. Use the simplest thing that works!

#ifndef LEAGUE_ENGINE_SYSTEMS_SPRITES_H_
#define LEAGUE_ENGINE_SYSTEMS_SPRITES_H_
#include "world/world.h"

namespace league {

// Starts an animation by its name. Has no effect if it is already playing.
void playAnimation(Sprite& sprite, const std::string& name);

// Moves every animation forward by dt seconds.
void animateSprites(World& world, float dt);

// Draws all the sprites, from the lowest layer to the highest.
//
// `alpha` says how far we are between the last step (0) and the next one (1).
void drawSprites(World& world, Renderer& renderer, float alpha);

// Outlines every physics body, so you can see what Box2D sees. `alpha` is the
// same as in drawSprites().
void drawBodies(World& world, Renderer& renderer, float alpha);

}  // namespace league

#endif  // LEAGUE_ENGINE_SYSTEMS_SPRITES_H_
