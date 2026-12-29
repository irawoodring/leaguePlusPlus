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
    --
    -- The player looks square, but its body is round. "merge" only joins tiles
    -- that are side by side, so the walls on the left and right are stacks of
    -- separate boxes. Sharp corners would get caught where those boxes meet.
    -- Press F1 to see the shapes. To feel the problem, change "circle" to
    -- "box", start the game again, and push against a side wall while you move
    -- up.
    player = {
        tag = "player", script = "player",
        sprite = { tint = { 110, 200, 255 }, size = { 0.8, 0.8 }, layer = 1 },
        body = {
            type = "dynamic", shape = "circle", size = { 0.8, 0.8 },
            gravity = 0, friction = 0, fixed_rotation = true,
        },
    },
}
