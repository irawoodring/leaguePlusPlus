-- L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
-- File: samples/starter_lua/levels/level1.lua
--
-- One empty room, drawn with letters.
--
-- samples/platformer/levels/level1.lua explains the rules for drawing a level.
-- This room is 20 tiles wide and 11 high, which just fits on the screen.

return {
    legend = {
        ["#"] = "wall",
        ["P"] = "player",
    },

    rows = {
        "####################",
        "#                  #",
        "#                  #",
        "#      ###         #",
        "#                  #",
        "#   P              #",
        "#                  #",
        "#            ##    #",
        "#            ##    #",
        "#                  #",
        "####################",
    },
}
