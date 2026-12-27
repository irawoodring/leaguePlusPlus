-- L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
-- File: samples/platformer/levels/level3.lua
--
-- The last level, which is a playground.
--
-- The rules for drawing a level are explained in level1.lua.
--
-- There is no flag here, and no "next", so the game ends in this room. The star
-- is a spawner. It cannot be seen, and it drops crates and balls from the sky.
-- Its script is scripts/spawner.lua.
--
-- WHAT TO LOOK FOR
-- - Crates stack up, and fall over if the stack leans too far.
-- - Balls roll off crates, because of their round bodies.
-- - Press F1 to see the shapes that the physics works with.
-- - Then press F3 again and again, to watch them collide one step at a time.
--
-- TRY IT
-- - Add a second star.
-- - Make the balls bounce more, in prefabs.lua.
-- - Build a ramp of dirt, and see where everything ends up.
--
-- Each character is one tile, one metre across. Spaces are empty.

return {
    -- Shown at the top of the screen.
    message = "You made it! Push things around.",

    -- Only the symbols that this map uses.
    legend = {
        ["#"] = "grass",
        ["="] = "dirt",
        ["P"] = "player",
        ["*"] = "spawner",
    },

    -- The walls on both sides keep everything in the room.
    rows = {
        "             *          ",
        "                        ",
        "                        ",
        "                        ",
        "                        ",
        "                        ",
        "                        ",
        "                        ",
        "=                      =",
        "=                      =",
        "=                      =",
        "=  P                   =",
        "########################",
        "========================",
    },
}
