import { DoomMapThingCategory } from "./DoomMapThingCategory.js";

/**
Port of `vsdk.toolkit.environment.geometry.doom.DoomMapThingType`. A Java enum whose constants carry fields is a
class with one frozen instance per constant, in declaration order, so that `values()`, `name()` and `ordinal()`
answer what the Java ones answer.

The types of the things of the maps of DOOM and DOOM II: the number that a record of the THINGS lump gives
(DoomEdNum, the number of the thing in the map editor of id Software) and its category. The numbers are those of the
info table of the Doom engine (`mobjinfo`, the `doomednum` of each `mobjtype_t`), and the starts of the players
(1 to 4) and of the deathmatch (11), which the engine handles by their numbers. Any other number is UNKNOWN: a thing
of another game of the engine (Heretic, Hexen, Strife) or of a modified one.
*/
export class DoomMapThingType {
    public static readonly PLAYER_1_START = new DoomMapThingType(
        "PLAYER_1_START",
        0,
        1,
        DoomMapThingCategory.PLAYER_START,
    );
    public static readonly PLAYER_2_START = new DoomMapThingType(
        "PLAYER_2_START",
        1,
        2,
        DoomMapThingCategory.PLAYER_START,
    );
    public static readonly PLAYER_3_START = new DoomMapThingType(
        "PLAYER_3_START",
        2,
        3,
        DoomMapThingCategory.PLAYER_START,
    );
    public static readonly PLAYER_4_START = new DoomMapThingType(
        "PLAYER_4_START",
        3,
        4,
        DoomMapThingCategory.PLAYER_START,
    );
    public static readonly DEATHMATCH_START = new DoomMapThingType(
        "DEATHMATCH_START",
        4,
        11,
        DoomMapThingCategory.DEATHMATCH_START,
    );
    public static readonly TELEPORT_DESTINATION = new DoomMapThingType(
        "TELEPORT_DESTINATION",
        5,
        14,
        DoomMapThingCategory.TELEPORT_DESTINATION,
    );
    public static readonly ZOMBIEMAN = new DoomMapThingType("ZOMBIEMAN", 6, 3004, DoomMapThingCategory.MONSTER);
    public static readonly SHOTGUN_GUY = new DoomMapThingType("SHOTGUN_GUY", 7, 9, DoomMapThingCategory.MONSTER);
    public static readonly ARCH_VILE = new DoomMapThingType("ARCH_VILE", 8, 64, DoomMapThingCategory.MONSTER);
    public static readonly REVENANT = new DoomMapThingType("REVENANT", 9, 66, DoomMapThingCategory.MONSTER);
    public static readonly MANCUBUS = new DoomMapThingType("MANCUBUS", 10, 67, DoomMapThingCategory.MONSTER);
    public static readonly HEAVY_WEAPON_DUDE = new DoomMapThingType(
        "HEAVY_WEAPON_DUDE",
        11,
        65,
        DoomMapThingCategory.MONSTER,
    );
    public static readonly IMP = new DoomMapThingType("IMP", 12, 3001, DoomMapThingCategory.MONSTER);
    public static readonly DEMON = new DoomMapThingType("DEMON", 13, 3002, DoomMapThingCategory.MONSTER);
    public static readonly SPECTRE = new DoomMapThingType("SPECTRE", 14, 58, DoomMapThingCategory.MONSTER);
    public static readonly CACODEMON = new DoomMapThingType("CACODEMON", 15, 3005, DoomMapThingCategory.MONSTER);
    public static readonly BARON_OF_HELL = new DoomMapThingType(
        "BARON_OF_HELL",
        16,
        3003,
        DoomMapThingCategory.MONSTER,
    );
    public static readonly HELL_KNIGHT = new DoomMapThingType("HELL_KNIGHT", 17, 69, DoomMapThingCategory.MONSTER);
    public static readonly LOST_SOUL = new DoomMapThingType("LOST_SOUL", 18, 3006, DoomMapThingCategory.MONSTER);
    public static readonly SPIDER_MASTERMIND = new DoomMapThingType(
        "SPIDER_MASTERMIND",
        19,
        7,
        DoomMapThingCategory.MONSTER,
    );
    public static readonly ARACHNOTRON = new DoomMapThingType("ARACHNOTRON", 20, 68, DoomMapThingCategory.MONSTER);
    public static readonly CYBERDEMON = new DoomMapThingType("CYBERDEMON", 21, 16, DoomMapThingCategory.MONSTER);
    public static readonly PAIN_ELEMENTAL = new DoomMapThingType(
        "PAIN_ELEMENTAL",
        22,
        71,
        DoomMapThingCategory.MONSTER,
    );
    public static readonly WOLFENSTEIN_SS = new DoomMapThingType(
        "WOLFENSTEIN_SS",
        23,
        84,
        DoomMapThingCategory.MONSTER,
    );
    public static readonly COMMANDER_KEEN = new DoomMapThingType(
        "COMMANDER_KEEN",
        24,
        72,
        DoomMapThingCategory.MONSTER,
    );
    public static readonly BOSS_BRAIN = new DoomMapThingType("BOSS_BRAIN", 25, 88, DoomMapThingCategory.MONSTER);
    public static readonly SHOTGUN = new DoomMapThingType("SHOTGUN", 26, 2001, DoomMapThingCategory.WEAPON);
    public static readonly SUPER_SHOTGUN = new DoomMapThingType("SUPER_SHOTGUN", 27, 82, DoomMapThingCategory.WEAPON);
    public static readonly CHAINGUN = new DoomMapThingType("CHAINGUN", 28, 2002, DoomMapThingCategory.WEAPON);
    public static readonly ROCKET_LAUNCHER = new DoomMapThingType(
        "ROCKET_LAUNCHER",
        29,
        2003,
        DoomMapThingCategory.WEAPON,
    );
    public static readonly PLASMA_GUN = new DoomMapThingType("PLASMA_GUN", 30, 2004, DoomMapThingCategory.WEAPON);
    public static readonly CHAINSAW = new DoomMapThingType("CHAINSAW", 31, 2005, DoomMapThingCategory.WEAPON);
    public static readonly BFG9000 = new DoomMapThingType("BFG9000", 32, 2006, DoomMapThingCategory.WEAPON);
    public static readonly CLIP = new DoomMapThingType("CLIP", 33, 2007, DoomMapThingCategory.AMMUNITION);
    public static readonly BOX_OF_BULLETS = new DoomMapThingType(
        "BOX_OF_BULLETS",
        34,
        2048,
        DoomMapThingCategory.AMMUNITION,
    );
    public static readonly SHOTGUN_SHELLS = new DoomMapThingType(
        "SHOTGUN_SHELLS",
        35,
        2008,
        DoomMapThingCategory.AMMUNITION,
    );
    public static readonly BOX_OF_SHELLS = new DoomMapThingType(
        "BOX_OF_SHELLS",
        36,
        2049,
        DoomMapThingCategory.AMMUNITION,
    );
    public static readonly ROCKET = new DoomMapThingType("ROCKET", 37, 2010, DoomMapThingCategory.AMMUNITION);
    public static readonly BOX_OF_ROCKETS = new DoomMapThingType(
        "BOX_OF_ROCKETS",
        38,
        2046,
        DoomMapThingCategory.AMMUNITION,
    );
    public static readonly ENERGY_CELL = new DoomMapThingType("ENERGY_CELL", 39, 2047, DoomMapThingCategory.AMMUNITION);
    public static readonly ENERGY_CELL_PACK = new DoomMapThingType(
        "ENERGY_CELL_PACK",
        40,
        17,
        DoomMapThingCategory.AMMUNITION,
    );
    public static readonly BACKPACK = new DoomMapThingType("BACKPACK", 41, 8, DoomMapThingCategory.AMMUNITION);
    public static readonly STIMPACK = new DoomMapThingType("STIMPACK", 42, 2011, DoomMapThingCategory.HEALTH);
    public static readonly MEDIKIT = new DoomMapThingType("MEDIKIT", 43, 2012, DoomMapThingCategory.HEALTH);
    public static readonly HEALTH_BONUS = new DoomMapThingType("HEALTH_BONUS", 44, 2014, DoomMapThingCategory.HEALTH);
    public static readonly GREEN_ARMOR = new DoomMapThingType("GREEN_ARMOR", 45, 2018, DoomMapThingCategory.ARMOR);
    public static readonly BLUE_ARMOR = new DoomMapThingType("BLUE_ARMOR", 46, 2019, DoomMapThingCategory.ARMOR);
    public static readonly ARMOR_BONUS = new DoomMapThingType("ARMOR_BONUS", 47, 2015, DoomMapThingCategory.ARMOR);
    public static readonly SOULSPHERE = new DoomMapThingType("SOULSPHERE", 48, 2013, DoomMapThingCategory.POWER_UP);
    public static readonly MEGASPHERE = new DoomMapThingType("MEGASPHERE", 49, 83, DoomMapThingCategory.POWER_UP);
    public static readonly INVULNERABILITY = new DoomMapThingType(
        "INVULNERABILITY",
        50,
        2022,
        DoomMapThingCategory.POWER_UP,
    );
    public static readonly BERSERK = new DoomMapThingType("BERSERK", 51, 2023, DoomMapThingCategory.POWER_UP);
    public static readonly PARTIAL_INVISIBILITY = new DoomMapThingType(
        "PARTIAL_INVISIBILITY",
        52,
        2024,
        DoomMapThingCategory.POWER_UP,
    );
    public static readonly RADIATION_SUIT = new DoomMapThingType(
        "RADIATION_SUIT",
        53,
        2025,
        DoomMapThingCategory.POWER_UP,
    );
    public static readonly COMPUTER_AREA_MAP = new DoomMapThingType(
        "COMPUTER_AREA_MAP",
        54,
        2026,
        DoomMapThingCategory.POWER_UP,
    );
    public static readonly LIGHT_AMPLIFICATION_VISOR = new DoomMapThingType(
        "LIGHT_AMPLIFICATION_VISOR",
        55,
        2045,
        DoomMapThingCategory.POWER_UP,
    );
    public static readonly BLUE_KEYCARD = new DoomMapThingType("BLUE_KEYCARD", 56, 5, DoomMapThingCategory.KEY);
    public static readonly YELLOW_KEYCARD = new DoomMapThingType("YELLOW_KEYCARD", 57, 6, DoomMapThingCategory.KEY);
    public static readonly RED_KEYCARD = new DoomMapThingType("RED_KEYCARD", 58, 13, DoomMapThingCategory.KEY);
    public static readonly RED_SKULL_KEY = new DoomMapThingType("RED_SKULL_KEY", 59, 38, DoomMapThingCategory.KEY);
    public static readonly YELLOW_SKULL_KEY = new DoomMapThingType(
        "YELLOW_SKULL_KEY",
        60,
        39,
        DoomMapThingCategory.KEY,
    );
    public static readonly BLUE_SKULL_KEY = new DoomMapThingType("BLUE_SKULL_KEY", 61, 40, DoomMapThingCategory.KEY);
    public static readonly BARREL = new DoomMapThingType("BARREL", 62, 2035, DoomMapThingCategory.OBSTACLE);
    public static readonly BURNING_BARREL = new DoomMapThingType(
        "BURNING_BARREL",
        63,
        70,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly TALL_TECHNO_FLOOR_LAMP = new DoomMapThingType(
        "TALL_TECHNO_FLOOR_LAMP",
        64,
        85,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly SHORT_TECHNO_FLOOR_LAMP = new DoomMapThingType(
        "SHORT_TECHNO_FLOOR_LAMP",
        65,
        86,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly FLOOR_LAMP = new DoomMapThingType("FLOOR_LAMP", 66, 2028, DoomMapThingCategory.OBSTACLE);
    public static readonly TALL_GREEN_PILLAR = new DoomMapThingType(
        "TALL_GREEN_PILLAR",
        67,
        30,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly SHORT_GREEN_PILLAR = new DoomMapThingType(
        "SHORT_GREEN_PILLAR",
        68,
        31,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly TALL_RED_PILLAR = new DoomMapThingType(
        "TALL_RED_PILLAR",
        69,
        32,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly SHORT_RED_PILLAR = new DoomMapThingType(
        "SHORT_RED_PILLAR",
        70,
        33,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly SHORT_RED_PILLAR_WITH_SKULL = new DoomMapThingType(
        "SHORT_RED_PILLAR_WITH_SKULL",
        71,
        37,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly SHORT_GREEN_PILLAR_WITH_HEART = new DoomMapThingType(
        "SHORT_GREEN_PILLAR_WITH_HEART",
        72,
        36,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly EVIL_EYE = new DoomMapThingType("EVIL_EYE", 73, 41, DoomMapThingCategory.OBSTACLE);
    public static readonly FLOATING_SKULL_ROCK = new DoomMapThingType(
        "FLOATING_SKULL_ROCK",
        74,
        42,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly BURNT_TREE = new DoomMapThingType("BURNT_TREE", 75, 43, DoomMapThingCategory.OBSTACLE);
    public static readonly TALL_BLUE_FIRESTICK = new DoomMapThingType(
        "TALL_BLUE_FIRESTICK",
        76,
        44,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly TALL_GREEN_FIRESTICK = new DoomMapThingType(
        "TALL_GREEN_FIRESTICK",
        77,
        45,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly TALL_RED_FIRESTICK = new DoomMapThingType(
        "TALL_RED_FIRESTICK",
        78,
        46,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly SHORT_BLUE_FIRESTICK = new DoomMapThingType(
        "SHORT_BLUE_FIRESTICK",
        79,
        55,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly SHORT_GREEN_FIRESTICK = new DoomMapThingType(
        "SHORT_GREEN_FIRESTICK",
        80,
        56,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly SHORT_RED_FIRESTICK = new DoomMapThingType(
        "SHORT_RED_FIRESTICK",
        81,
        57,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly BROWN_STUMP = new DoomMapThingType("BROWN_STUMP", 82, 47, DoomMapThingCategory.OBSTACLE);
    public static readonly TALL_TECHNO_COLUMN = new DoomMapThingType(
        "TALL_TECHNO_COLUMN",
        83,
        48,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly CANDELABRA = new DoomMapThingType("CANDELABRA", 84, 35, DoomMapThingCategory.OBSTACLE);
    public static readonly LARGE_BROWN_TREE = new DoomMapThingType(
        "LARGE_BROWN_TREE",
        85,
        54,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly IMPALED_HUMAN = new DoomMapThingType("IMPALED_HUMAN", 86, 25, DoomMapThingCategory.OBSTACLE);
    public static readonly TWITCHING_IMPALED_HUMAN = new DoomMapThingType(
        "TWITCHING_IMPALED_HUMAN",
        87,
        26,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly SKULL_ON_A_POLE = new DoomMapThingType(
        "SKULL_ON_A_POLE",
        88,
        27,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly FIVE_SKULLS_SHISH_KEBAB = new DoomMapThingType(
        "FIVE_SKULLS_SHISH_KEBAB",
        89,
        28,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly PILE_OF_SKULLS_AND_CANDLES = new DoomMapThingType(
        "PILE_OF_SKULLS_AND_CANDLES",
        90,
        29,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly HANGING_VICTIM_TWITCHING = new DoomMapThingType(
        "HANGING_VICTIM_TWITCHING",
        91,
        49,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly HANGING_VICTIM_ARMS_OUT = new DoomMapThingType(
        "HANGING_VICTIM_ARMS_OUT",
        92,
        50,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly HANGING_VICTIM_ONE_LEGGED = new DoomMapThingType(
        "HANGING_VICTIM_ONE_LEGGED",
        93,
        51,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly HANGING_PAIR_OF_LEGS = new DoomMapThingType(
        "HANGING_PAIR_OF_LEGS",
        94,
        52,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly HANGING_LEG = new DoomMapThingType("HANGING_LEG", 95, 53, DoomMapThingCategory.OBSTACLE);
    public static readonly HANGING_VICTIM_GUTS_REMOVED = new DoomMapThingType(
        "HANGING_VICTIM_GUTS_REMOVED",
        96,
        73,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly HANGING_VICTIM_GUTS_AND_BRAIN_REMOVED = new DoomMapThingType(
        "HANGING_VICTIM_GUTS_AND_BRAIN_REMOVED",
        97,
        74,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly HANGING_TORSO_LOOKING_DOWN = new DoomMapThingType(
        "HANGING_TORSO_LOOKING_DOWN",
        98,
        75,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly HANGING_TORSO_OPEN_SKULL = new DoomMapThingType(
        "HANGING_TORSO_OPEN_SKULL",
        99,
        76,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly HANGING_TORSO_LOOKING_UP = new DoomMapThingType(
        "HANGING_TORSO_LOOKING_UP",
        100,
        77,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly HANGING_TORSO_BRAIN_REMOVED = new DoomMapThingType(
        "HANGING_TORSO_BRAIN_REMOVED",
        101,
        78,
        DoomMapThingCategory.OBSTACLE,
    );
    public static readonly CANDLE = new DoomMapThingType("CANDLE", 102, 34, DoomMapThingCategory.DECORATION);
    public static readonly PASSABLE_HANGING_VICTIM_ARMS_OUT = new DoomMapThingType(
        "PASSABLE_HANGING_VICTIM_ARMS_OUT",
        103,
        59,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly PASSABLE_HANGING_PAIR_OF_LEGS = new DoomMapThingType(
        "PASSABLE_HANGING_PAIR_OF_LEGS",
        104,
        60,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly PASSABLE_HANGING_VICTIM_ONE_LEGGED = new DoomMapThingType(
        "PASSABLE_HANGING_VICTIM_ONE_LEGGED",
        105,
        61,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly PASSABLE_HANGING_LEG = new DoomMapThingType(
        "PASSABLE_HANGING_LEG",
        106,
        62,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly PASSABLE_HANGING_VICTIM_TWITCHING = new DoomMapThingType(
        "PASSABLE_HANGING_VICTIM_TWITCHING",
        107,
        63,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly DEAD_PLAYER = new DoomMapThingType("DEAD_PLAYER", 108, 15, DoomMapThingCategory.DECORATION);
    public static readonly DEAD_ZOMBIEMAN = new DoomMapThingType(
        "DEAD_ZOMBIEMAN",
        109,
        18,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly DEAD_SHOTGUN_GUY = new DoomMapThingType(
        "DEAD_SHOTGUN_GUY",
        110,
        19,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly DEAD_IMP = new DoomMapThingType("DEAD_IMP", 111, 20, DoomMapThingCategory.DECORATION);
    public static readonly DEAD_DEMON = new DoomMapThingType("DEAD_DEMON", 112, 21, DoomMapThingCategory.DECORATION);
    public static readonly DEAD_CACODEMON = new DoomMapThingType(
        "DEAD_CACODEMON",
        113,
        22,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly DEAD_LOST_SOUL = new DoomMapThingType(
        "DEAD_LOST_SOUL",
        114,
        23,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly BLOODY_MESS = new DoomMapThingType("BLOODY_MESS", 115, 10, DoomMapThingCategory.DECORATION);
    public static readonly BLOODY_MESS_2 = new DoomMapThingType(
        "BLOODY_MESS_2",
        116,
        12,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly POOL_OF_BLOOD_AND_FLESH = new DoomMapThingType(
        "POOL_OF_BLOOD_AND_FLESH",
        117,
        24,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly POOL_OF_BLOOD = new DoomMapThingType(
        "POOL_OF_BLOOD",
        118,
        79,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly POOL_OF_BLOOD_2 = new DoomMapThingType(
        "POOL_OF_BLOOD_2",
        119,
        80,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly POOL_OF_BRAINS = new DoomMapThingType(
        "POOL_OF_BRAINS",
        120,
        81,
        DoomMapThingCategory.DECORATION,
    );
    public static readonly MONSTER_SPAWNER = new DoomMapThingType(
        "MONSTER_SPAWNER",
        121,
        89,
        DoomMapThingCategory.GAME_CONTROL,
    );
    public static readonly SPAWN_SPOT = new DoomMapThingType("SPAWN_SPOT", 122, 87, DoomMapThingCategory.GAME_CONTROL);
    public static readonly UNKNOWN = new DoomMapThingType("UNKNOWN", 123, -1, DoomMapThingCategory.UNKNOWN);

    private static readonly VALUES: readonly DoomMapThingType[] = [
        DoomMapThingType.PLAYER_1_START,
        DoomMapThingType.PLAYER_2_START,
        DoomMapThingType.PLAYER_3_START,
        DoomMapThingType.PLAYER_4_START,
        DoomMapThingType.DEATHMATCH_START,
        DoomMapThingType.TELEPORT_DESTINATION,
        DoomMapThingType.ZOMBIEMAN,
        DoomMapThingType.SHOTGUN_GUY,
        DoomMapThingType.ARCH_VILE,
        DoomMapThingType.REVENANT,
        DoomMapThingType.MANCUBUS,
        DoomMapThingType.HEAVY_WEAPON_DUDE,
        DoomMapThingType.IMP,
        DoomMapThingType.DEMON,
        DoomMapThingType.SPECTRE,
        DoomMapThingType.CACODEMON,
        DoomMapThingType.BARON_OF_HELL,
        DoomMapThingType.HELL_KNIGHT,
        DoomMapThingType.LOST_SOUL,
        DoomMapThingType.SPIDER_MASTERMIND,
        DoomMapThingType.ARACHNOTRON,
        DoomMapThingType.CYBERDEMON,
        DoomMapThingType.PAIN_ELEMENTAL,
        DoomMapThingType.WOLFENSTEIN_SS,
        DoomMapThingType.COMMANDER_KEEN,
        DoomMapThingType.BOSS_BRAIN,
        DoomMapThingType.SHOTGUN,
        DoomMapThingType.SUPER_SHOTGUN,
        DoomMapThingType.CHAINGUN,
        DoomMapThingType.ROCKET_LAUNCHER,
        DoomMapThingType.PLASMA_GUN,
        DoomMapThingType.CHAINSAW,
        DoomMapThingType.BFG9000,
        DoomMapThingType.CLIP,
        DoomMapThingType.BOX_OF_BULLETS,
        DoomMapThingType.SHOTGUN_SHELLS,
        DoomMapThingType.BOX_OF_SHELLS,
        DoomMapThingType.ROCKET,
        DoomMapThingType.BOX_OF_ROCKETS,
        DoomMapThingType.ENERGY_CELL,
        DoomMapThingType.ENERGY_CELL_PACK,
        DoomMapThingType.BACKPACK,
        DoomMapThingType.STIMPACK,
        DoomMapThingType.MEDIKIT,
        DoomMapThingType.HEALTH_BONUS,
        DoomMapThingType.GREEN_ARMOR,
        DoomMapThingType.BLUE_ARMOR,
        DoomMapThingType.ARMOR_BONUS,
        DoomMapThingType.SOULSPHERE,
        DoomMapThingType.MEGASPHERE,
        DoomMapThingType.INVULNERABILITY,
        DoomMapThingType.BERSERK,
        DoomMapThingType.PARTIAL_INVISIBILITY,
        DoomMapThingType.RADIATION_SUIT,
        DoomMapThingType.COMPUTER_AREA_MAP,
        DoomMapThingType.LIGHT_AMPLIFICATION_VISOR,
        DoomMapThingType.BLUE_KEYCARD,
        DoomMapThingType.YELLOW_KEYCARD,
        DoomMapThingType.RED_KEYCARD,
        DoomMapThingType.RED_SKULL_KEY,
        DoomMapThingType.YELLOW_SKULL_KEY,
        DoomMapThingType.BLUE_SKULL_KEY,
        DoomMapThingType.BARREL,
        DoomMapThingType.BURNING_BARREL,
        DoomMapThingType.TALL_TECHNO_FLOOR_LAMP,
        DoomMapThingType.SHORT_TECHNO_FLOOR_LAMP,
        DoomMapThingType.FLOOR_LAMP,
        DoomMapThingType.TALL_GREEN_PILLAR,
        DoomMapThingType.SHORT_GREEN_PILLAR,
        DoomMapThingType.TALL_RED_PILLAR,
        DoomMapThingType.SHORT_RED_PILLAR,
        DoomMapThingType.SHORT_RED_PILLAR_WITH_SKULL,
        DoomMapThingType.SHORT_GREEN_PILLAR_WITH_HEART,
        DoomMapThingType.EVIL_EYE,
        DoomMapThingType.FLOATING_SKULL_ROCK,
        DoomMapThingType.BURNT_TREE,
        DoomMapThingType.TALL_BLUE_FIRESTICK,
        DoomMapThingType.TALL_GREEN_FIRESTICK,
        DoomMapThingType.TALL_RED_FIRESTICK,
        DoomMapThingType.SHORT_BLUE_FIRESTICK,
        DoomMapThingType.SHORT_GREEN_FIRESTICK,
        DoomMapThingType.SHORT_RED_FIRESTICK,
        DoomMapThingType.BROWN_STUMP,
        DoomMapThingType.TALL_TECHNO_COLUMN,
        DoomMapThingType.CANDELABRA,
        DoomMapThingType.LARGE_BROWN_TREE,
        DoomMapThingType.IMPALED_HUMAN,
        DoomMapThingType.TWITCHING_IMPALED_HUMAN,
        DoomMapThingType.SKULL_ON_A_POLE,
        DoomMapThingType.FIVE_SKULLS_SHISH_KEBAB,
        DoomMapThingType.PILE_OF_SKULLS_AND_CANDLES,
        DoomMapThingType.HANGING_VICTIM_TWITCHING,
        DoomMapThingType.HANGING_VICTIM_ARMS_OUT,
        DoomMapThingType.HANGING_VICTIM_ONE_LEGGED,
        DoomMapThingType.HANGING_PAIR_OF_LEGS,
        DoomMapThingType.HANGING_LEG,
        DoomMapThingType.HANGING_VICTIM_GUTS_REMOVED,
        DoomMapThingType.HANGING_VICTIM_GUTS_AND_BRAIN_REMOVED,
        DoomMapThingType.HANGING_TORSO_LOOKING_DOWN,
        DoomMapThingType.HANGING_TORSO_OPEN_SKULL,
        DoomMapThingType.HANGING_TORSO_LOOKING_UP,
        DoomMapThingType.HANGING_TORSO_BRAIN_REMOVED,
        DoomMapThingType.CANDLE,
        DoomMapThingType.PASSABLE_HANGING_VICTIM_ARMS_OUT,
        DoomMapThingType.PASSABLE_HANGING_PAIR_OF_LEGS,
        DoomMapThingType.PASSABLE_HANGING_VICTIM_ONE_LEGGED,
        DoomMapThingType.PASSABLE_HANGING_LEG,
        DoomMapThingType.PASSABLE_HANGING_VICTIM_TWITCHING,
        DoomMapThingType.DEAD_PLAYER,
        DoomMapThingType.DEAD_ZOMBIEMAN,
        DoomMapThingType.DEAD_SHOTGUN_GUY,
        DoomMapThingType.DEAD_IMP,
        DoomMapThingType.DEAD_DEMON,
        DoomMapThingType.DEAD_CACODEMON,
        DoomMapThingType.DEAD_LOST_SOUL,
        DoomMapThingType.BLOODY_MESS,
        DoomMapThingType.BLOODY_MESS_2,
        DoomMapThingType.POOL_OF_BLOOD_AND_FLESH,
        DoomMapThingType.POOL_OF_BLOOD,
        DoomMapThingType.POOL_OF_BLOOD_2,
        DoomMapThingType.POOL_OF_BRAINS,
        DoomMapThingType.MONSTER_SPAWNER,
        DoomMapThingType.SPAWN_SPOT,
        DoomMapThingType.UNKNOWN,
    ];

    private constructor(
        private readonly constantName: string,
        private readonly constantOrdinal: number,
        private readonly doomEdNum: number,
        private readonly category: DoomMapThingCategory,
    ) {
        Object.freeze(this);
    }

    /** The number of the type in the THINGS lump, or -1 for UNKNOWN */
    public getDoomEdNum(): number {
        return this.doomEdNum;
    }

    public getCategory(): DoomMapThingCategory {
        return this.category;
    }

    /** The type of a number of the THINGS lump, or UNKNOWN when no thing of DOOM or DOOM II has it */
    public static of(doomEdNum: number): DoomMapThingType {
        for (const type of DoomMapThingType.VALUES) {
            if (type.doomEdNum === doomEdNum && type !== DoomMapThingType.UNKNOWN) {
                return type;
            }
        }
        return DoomMapThingType.UNKNOWN;
    }

    /// OWN (return): new list of the static values; the caller owns it
    public static values(): DoomMapThingType[] {
        return [...DoomMapThingType.VALUES];
    }

    public name(): string {
        return this.constantName;
    }

    public ordinal(): number {
        return this.constantOrdinal;
    }

    public toString(): string {
        return this.constantName;
    }
}
