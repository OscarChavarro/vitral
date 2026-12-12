/**
Port of the Java enum `vsdk.toolkit.environment.geometry.doom.DoomMapThingCategory`. Members are string constants,
as the rest of the TypeScript edition does for the Java enums, so that a category keeps its identity across a
structured clone.

What a thing of a map of the Doom engine is for the one who looks at the map: where a player starts, where the
teleports take it, a monster, something the player picks up (a weapon, its ammunition, health, armor, a power up or a
key), something that stops the player (an obstacle: a barrel, a lamp, a pillar, a tree), something that only adorns
the map (a decoration: a corpse, a pool of blood, a candle), or a point the game itself uses (the monster spawner of
the last map of DOOM II and its targets)
*/
export enum DoomMapThingCategory {
    PLAYER_START = "PLAYER_START",
    DEATHMATCH_START = "DEATHMATCH_START",
    TELEPORT_DESTINATION = "TELEPORT_DESTINATION",
    MONSTER = "MONSTER",
    WEAPON = "WEAPON",
    AMMUNITION = "AMMUNITION",
    HEALTH = "HEALTH",
    ARMOR = "ARMOR",
    POWER_UP = "POWER_UP",
    KEY = "KEY",
    OBSTACLE = "OBSTACLE",
    DECORATION = "DECORATION",
    GAME_CONTROL = "GAME_CONTROL",
    UNKNOWN = "UNKNOWN",
}
