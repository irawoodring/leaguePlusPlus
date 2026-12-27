-- L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
-- File: samples/starter_lua/scripts/player.lua
--
-- An almost empty game in Lua, to copy when you begin one of your own.
--
-- It shows a blue square that you can move with the arrow keys or WASD. That is
-- all, and the rest is up to you.
--
-- HOW TO MAKE IT YOURS
-- 1. Copy the folder samples/starter_lua, and give the copy your game's name.
-- 2. In CMakeLists.txt, copy the lines about "starter_lua", and change the name
--    in all of them.
-- 3. Change the comment at the top of each file, so that it describes your
--    game.
--
-- THINGS TO TRY FIRST
-- - Change the speed while the game is running, and save this file.
-- - Draw a larger room in levels/level1.lua, and let the camera follow the
--   player with camera.move().
-- - Add a coin to prefabs.lua, and pick it up in on_contact.
-- - Choose a key of your own with input.bind(), and let it do something.
--
-- samples/platformer/scripts/player.lua explains how a script works.

-- In metres per second. The screen is 20 metres wide.
local Player = { speed = 6 }

-- Sets up the game. This runs once, when the level begins.
function Player:start()
    world.background({ 30, 34, 48 })

    -- Look at the middle of the room, which is 20 metres wide and 11 high.
    camera.move(level.width / 2, level.height / 2)

    -- Places go from 0 to 1, so this is in the middle, close to the bottom.
    hud.text("help", "Move with the arrow keys or WASD", { y = 0.96, size = 2 })
end

-- Applies the rules. This runs 60 times a second, and dt is 1/60.
function Player:update(dt)
    -- Each of these is -1, 0 or 1.
    local x = input.axis("horizontal")
    local y = input.axis("vertical")
    physics.set_velocity(self.id, x * self.speed, y * self.speed)
end

-- Runs when the player touches something.
function Player:on_contact(other, nx, ny)
    -- For example: if world.tag(other) == "coin" then world.destroy(other) end
end

return Player
