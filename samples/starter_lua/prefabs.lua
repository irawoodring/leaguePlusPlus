-- L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
-- File: samples/starter_lua/prefabs.lua
--
-- A recipe for everything that can appear in a level.
--
-- samples/platformer/prefabs.lua explains all the parts that a recipe can have.
-- Without a picture, a sprite is a plain box in the colour of its "tint".

return {
    -- Walls never move. "merge" joins neighbouring ones into one long wall.
    wall = {
        tag = "wall", merge = true,
        sprite = { tint = { 90, 100, 130 } },
        body = { type = "static" },
    },

    -- We look at this world from above, so nothing falls: gravity is 0. For a
    -- game that is seen from the side, leave that part out.
    player = {
        tag = "player", script = "player",
        sprite = { tint = { 110, 200, 255 }, size = { 0.8, 0.8 }, layer = 1 },
        body = { type = "dynamic", size = { 0.8, 0.8 }, gravity = 0, friction = 0, fixed_rotation = true },
    },
}
