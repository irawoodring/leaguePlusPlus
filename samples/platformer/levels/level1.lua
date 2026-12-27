-- L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
-- File: samples/platformer/levels/level1.lua
--
-- The first level, drawn with letters.
--
-- HOW TO EDIT A LEVEL
-- The map is a list of text rows. The first row is the sky, and the last one is
-- the bottom. The legend says what each symbol means, and the names in it come
-- from prefabs.lua.
--
-- Change something, save, and press R in the game to see it. For example, put a
-- "c" above the crate, and you have a new coin.
--
-- RULES
-- - Every row must have the same number of characters.
-- - Every symbol must be in the legend, except for the space.
-- - There should be exactly one P, for the player.
-- - The player can jump about two and a half tiles high, and can cross a gap
--   of about six tiles.
--
-- If you break a rule, the game tells you what is wrong, and carries on with
-- the old level.
--
-- Each character is one tile, one metre across. Spaces are empty.

return {
    -- The level that comes after this one. A level without it is the last.
    next = "level2",

    -- Shown at the top of the screen.
    message = "Arrows or WASD, Space to jump",

    -- The symbols on the left are what you type in the map below.
    legend = {
        ["#"] = "grass",
        ["="] = "dirt",
        ["P"] = "player",
        ["c"] = "coin",
        ["s"] = "slime",
        ["B"] = "crate",
        ["^"] = "spikes",
        ["m"] = "platform",
        ["F"] = "flag",
    },

    -- Here is the map. Try to find the player, the slimes and the flag.
    rows = {
        "                                                        ",
        "                                                        ",
        "                                                        ",
        "                                                        ",
        "                                                        ",
        "                                                        ",
        "              cc       c     cc         c      cc       ",
        "=            ####                             ####     =",
        "=                                                      =",
        "= P   cc  B      s           ^^    s    m            F =",
        "######################   #############     #############",
        "======================   =============     =============",
    },
}
