-- L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
-- File: samples/platformer/prefabs.lua
--
-- A recipe for everything that can appear in a level.
--
-- HOW TO READ THIS FILE
-- Two dashes start a comment in Lua. Curly brackets make a TABLE, which is a
-- collection of values, each with a name:
--
--     { shape = "circle", bounce = 0.7 }
--
-- Tables can contain other tables. This whole file is one large table, which is
-- handed to the engine by the word "return".
--
-- Each recipe may have these parts, and all of them can be left out:
-- - tag:    a label, so that scripts can ask what something is
-- - sprite: what it looks like
-- - body:   how it moves and bumps into things
-- - script: the file in scripts/ that brings it to life
-- - merge:  true joins neighbouring tiles into one long piece
--
-- TRY IT: change the ball's bounce to 1, save, and press R on the last level.
--
-- Every kind of thing a level can contain. Sizes are in metres. "source" is {x,
-- y, width, height} in pixels within the image.

-- Returns the "source" of one tile. Our picture is a sheet of tiles, each 16
-- pixels wide and 16 high. So the tile in column 2, row 0 starts at pixel (32,
-- 0).
--
-- "local" means that only this file can use it. Always write it in front of a
-- new variable. Without it, the variable would be shared by all scripts.
local function tile(column, row)
    return { column * 16, row * 16, 16, 16 }
end

-- The picture is in the assets folder.
local image = "tiles.png"

return {
    -- The ground. Static things never move, and cost almost nothing.
    grass = {
        tag = "ground", merge = true,
        sprite = { texture = image, source = tile(0, 0) },
        body = { type = "static" },
    },

    -- Dirt goes underneath the grass, and is also used for walls.
    dirt = {
        tag = "ground", merge = true,
        sprite = { texture = image, source = tile(1, 0) },
        body = { type = "static" },
    },

    -- Crates can be pushed. They are a little smaller than one metre, so that
    -- they fit through gaps. A low density makes them light enough to push.
    crate = {
        tag = "crate",
        sprite = { texture = image, source = tile(2, 0), size = { 0.9, 0.9 } },
        body = { type = "dynamic", size = { 0.9, 0.9 }, density = 0.4 },
    },

    -- Bounce is 0.7, so it keeps 0.7 of its speed each time that it lands.
    ball = {
        tag = "ball",
        sprite = { texture = image, source = tile(3, 2), size = { 0.8, 0.8 } },
        body = { type = "dynamic", shape = "circle", size = { 0.8, 0.8 }, density = 0.3, bounce = 0.7 },
    },

    -- A sensor notices the player, but does not stop them. The body is smaller
    -- than the picture, so that a near miss does not hurt. Players notice when
    -- a game is unfair, but never when it is generous!
    spikes = {
        tag = "spikes",
        sprite = { texture = image, source = tile(3, 0) },
        body = { type = "static", size = { 0.7, 0.6 }, sensor = true },
    },

    -- Kinematic means that it moves just as its script says. Nobody can push
    -- it.
    platform = {
        tag = "platform", script = "platform",
        sprite = { texture = image, source = { 64, 0, 32, 8 }, size = { 2, 0.5 } },
        body = { type = "kinematic", size = { 2, 0.5 } },
    },

    -- "play" chooses the animation to begin with. The spin has four pictures,
    -- and shows eight a second, so the coin turns twice every second.
    coin = {
        tag = "coin",
        sprite = {
            texture = image, size = { 0.7, 0.7 }, play = "spin",
            animations = { spin = { source = tile(7, 0), frames = 4, fps = 8 } },
        },
        body = { type = "static", shape = "circle", size = { 0.6, 0.6 }, sensor = true },
    },

    -- The end of the level. See Player:on_contact in scripts/player.lua.
    flag = {
        tag = "flag",
        sprite = { texture = image, source = tile(6, 0) },
        body = { type = "static", size = { 0.4, 1 }, sensor = true },
    },

    -- The enemy. A higher layer is drawn in front of the ones below it.
    slime = {
        tag = "slime", script = "slime",
        sprite = {
            -- Only the bottom 11 rows of the tile are drawn on, so use just
            -- those.
            texture = image, layer = 1, size = { 1, 0.69 }, play = "walk",
            animations = { walk = { source = { 0, 37, 16, 11 }, frames = 2, fps = 4 } },
        },
        body = { type = "dynamic", size = { 0.8, 0.69 }, friction = 0, fixed_rotation = true },
    },

    -- The player has three animations, and its script chooses between them.
    player = {
        tag = "player", script = "player",
        sprite = {
            texture = image, layer = 2, play = "idle",
            animations = {
                -- Standing still, running, and in the air.
                idle = { source = tile(0, 1), frames = 1 },
                run = { source = tile(1, 1), frames = 4, fps = 12 },
                jump = { source = tile(5, 1), frames = 1 },
            },
        },
        -- No friction, so the player does not stick to walls.
        body = { type = "dynamic", shape = "capsule", size = { 0.6, 1 }, friction = 0, fixed_rotation = true },
    },

    -- This one cannot be seen or touched. It has nothing but a script.
    spawner = { script = "spawner" },
}
