package vsdk.toolkit.environment.geometry.doom;

/**
The types of the things of the maps of DOOM and DOOM II: the number that a record of the THINGS lump gives
(DoomEdNum, the number of the thing in the map editor of id Software) and its category. The numbers are those of the
info table of the Doom engine (`mobjinfo`, the `doomednum` of each `mobjtype_t`), and the starts of the players
(1 to 4) and of the deathmatch (11), which the engine handles by their numbers. Any other number is UNKNOWN: a thing
of another game of the engine (Heretic, Hexen, Strife) or of a modified one.
*/
public enum DoomMapThingType
{
    // player start
    PLAYER_1_START(1, DoomMapThingCategory.PLAYER_START),
    PLAYER_2_START(2, DoomMapThingCategory.PLAYER_START),
    PLAYER_3_START(3, DoomMapThingCategory.PLAYER_START),
    PLAYER_4_START(4, DoomMapThingCategory.PLAYER_START),

    // deathmatch start
    DEATHMATCH_START(11, DoomMapThingCategory.DEATHMATCH_START),

    // teleport destination
    TELEPORT_DESTINATION(14, DoomMapThingCategory.TELEPORT_DESTINATION),

    // monster
    ZOMBIEMAN(3004, DoomMapThingCategory.MONSTER),
    SHOTGUN_GUY(9, DoomMapThingCategory.MONSTER),
    ARCH_VILE(64, DoomMapThingCategory.MONSTER),
    REVENANT(66, DoomMapThingCategory.MONSTER),
    MANCUBUS(67, DoomMapThingCategory.MONSTER),
    HEAVY_WEAPON_DUDE(65, DoomMapThingCategory.MONSTER),
    IMP(3001, DoomMapThingCategory.MONSTER),
    DEMON(3002, DoomMapThingCategory.MONSTER),
    SPECTRE(58, DoomMapThingCategory.MONSTER),
    CACODEMON(3005, DoomMapThingCategory.MONSTER),
    BARON_OF_HELL(3003, DoomMapThingCategory.MONSTER),
    HELL_KNIGHT(69, DoomMapThingCategory.MONSTER),
    LOST_SOUL(3006, DoomMapThingCategory.MONSTER),
    SPIDER_MASTERMIND(7, DoomMapThingCategory.MONSTER),
    ARACHNOTRON(68, DoomMapThingCategory.MONSTER),
    CYBERDEMON(16, DoomMapThingCategory.MONSTER),
    PAIN_ELEMENTAL(71, DoomMapThingCategory.MONSTER),
    WOLFENSTEIN_SS(84, DoomMapThingCategory.MONSTER),
    COMMANDER_KEEN(72, DoomMapThingCategory.MONSTER),
    BOSS_BRAIN(88, DoomMapThingCategory.MONSTER),

    // weapon
    SHOTGUN(2001, DoomMapThingCategory.WEAPON),
    SUPER_SHOTGUN(82, DoomMapThingCategory.WEAPON),
    CHAINGUN(2002, DoomMapThingCategory.WEAPON),
    ROCKET_LAUNCHER(2003, DoomMapThingCategory.WEAPON),
    PLASMA_GUN(2004, DoomMapThingCategory.WEAPON),
    CHAINSAW(2005, DoomMapThingCategory.WEAPON),
    BFG9000(2006, DoomMapThingCategory.WEAPON),

    // ammunition
    CLIP(2007, DoomMapThingCategory.AMMUNITION),
    BOX_OF_BULLETS(2048, DoomMapThingCategory.AMMUNITION),
    SHOTGUN_SHELLS(2008, DoomMapThingCategory.AMMUNITION),
    BOX_OF_SHELLS(2049, DoomMapThingCategory.AMMUNITION),
    ROCKET(2010, DoomMapThingCategory.AMMUNITION),
    BOX_OF_ROCKETS(2046, DoomMapThingCategory.AMMUNITION),
    ENERGY_CELL(2047, DoomMapThingCategory.AMMUNITION),
    ENERGY_CELL_PACK(17, DoomMapThingCategory.AMMUNITION),
    BACKPACK(8, DoomMapThingCategory.AMMUNITION),

    // health
    STIMPACK(2011, DoomMapThingCategory.HEALTH),
    MEDIKIT(2012, DoomMapThingCategory.HEALTH),
    HEALTH_BONUS(2014, DoomMapThingCategory.HEALTH),

    // armor
    GREEN_ARMOR(2018, DoomMapThingCategory.ARMOR),
    BLUE_ARMOR(2019, DoomMapThingCategory.ARMOR),
    ARMOR_BONUS(2015, DoomMapThingCategory.ARMOR),

    // power up
    SOULSPHERE(2013, DoomMapThingCategory.POWER_UP),
    MEGASPHERE(83, DoomMapThingCategory.POWER_UP),
    INVULNERABILITY(2022, DoomMapThingCategory.POWER_UP),
    BERSERK(2023, DoomMapThingCategory.POWER_UP),
    PARTIAL_INVISIBILITY(2024, DoomMapThingCategory.POWER_UP),
    RADIATION_SUIT(2025, DoomMapThingCategory.POWER_UP),
    COMPUTER_AREA_MAP(2026, DoomMapThingCategory.POWER_UP),
    LIGHT_AMPLIFICATION_VISOR(2045, DoomMapThingCategory.POWER_UP),

    // key
    BLUE_KEYCARD(5, DoomMapThingCategory.KEY),
    YELLOW_KEYCARD(6, DoomMapThingCategory.KEY),
    RED_KEYCARD(13, DoomMapThingCategory.KEY),
    RED_SKULL_KEY(38, DoomMapThingCategory.KEY),
    YELLOW_SKULL_KEY(39, DoomMapThingCategory.KEY),
    BLUE_SKULL_KEY(40, DoomMapThingCategory.KEY),

    // obstacle
    BARREL(2035, DoomMapThingCategory.OBSTACLE),
    BURNING_BARREL(70, DoomMapThingCategory.OBSTACLE),
    TALL_TECHNO_FLOOR_LAMP(85, DoomMapThingCategory.OBSTACLE),
    SHORT_TECHNO_FLOOR_LAMP(86, DoomMapThingCategory.OBSTACLE),
    FLOOR_LAMP(2028, DoomMapThingCategory.OBSTACLE),
    TALL_GREEN_PILLAR(30, DoomMapThingCategory.OBSTACLE),
    SHORT_GREEN_PILLAR(31, DoomMapThingCategory.OBSTACLE),
    TALL_RED_PILLAR(32, DoomMapThingCategory.OBSTACLE),
    SHORT_RED_PILLAR(33, DoomMapThingCategory.OBSTACLE),
    SHORT_RED_PILLAR_WITH_SKULL(37, DoomMapThingCategory.OBSTACLE),
    SHORT_GREEN_PILLAR_WITH_HEART(36, DoomMapThingCategory.OBSTACLE),
    EVIL_EYE(41, DoomMapThingCategory.OBSTACLE),
    FLOATING_SKULL_ROCK(42, DoomMapThingCategory.OBSTACLE),
    BURNT_TREE(43, DoomMapThingCategory.OBSTACLE),
    TALL_BLUE_FIRESTICK(44, DoomMapThingCategory.OBSTACLE),
    TALL_GREEN_FIRESTICK(45, DoomMapThingCategory.OBSTACLE),
    TALL_RED_FIRESTICK(46, DoomMapThingCategory.OBSTACLE),
    SHORT_BLUE_FIRESTICK(55, DoomMapThingCategory.OBSTACLE),
    SHORT_GREEN_FIRESTICK(56, DoomMapThingCategory.OBSTACLE),
    SHORT_RED_FIRESTICK(57, DoomMapThingCategory.OBSTACLE),
    BROWN_STUMP(47, DoomMapThingCategory.OBSTACLE),
    TALL_TECHNO_COLUMN(48, DoomMapThingCategory.OBSTACLE),
    CANDELABRA(35, DoomMapThingCategory.OBSTACLE),
    LARGE_BROWN_TREE(54, DoomMapThingCategory.OBSTACLE),
    IMPALED_HUMAN(25, DoomMapThingCategory.OBSTACLE),
    TWITCHING_IMPALED_HUMAN(26, DoomMapThingCategory.OBSTACLE),
    SKULL_ON_A_POLE(27, DoomMapThingCategory.OBSTACLE),
    FIVE_SKULLS_SHISH_KEBAB(28, DoomMapThingCategory.OBSTACLE),
    PILE_OF_SKULLS_AND_CANDLES(29, DoomMapThingCategory.OBSTACLE),
    HANGING_VICTIM_TWITCHING(49, DoomMapThingCategory.OBSTACLE),
    HANGING_VICTIM_ARMS_OUT(50, DoomMapThingCategory.OBSTACLE),
    HANGING_VICTIM_ONE_LEGGED(51, DoomMapThingCategory.OBSTACLE),
    HANGING_PAIR_OF_LEGS(52, DoomMapThingCategory.OBSTACLE),
    HANGING_LEG(53, DoomMapThingCategory.OBSTACLE),
    HANGING_VICTIM_GUTS_REMOVED(73, DoomMapThingCategory.OBSTACLE),
    HANGING_VICTIM_GUTS_AND_BRAIN_REMOVED(74, DoomMapThingCategory.OBSTACLE),
    HANGING_TORSO_LOOKING_DOWN(75, DoomMapThingCategory.OBSTACLE),
    HANGING_TORSO_OPEN_SKULL(76, DoomMapThingCategory.OBSTACLE),
    HANGING_TORSO_LOOKING_UP(77, DoomMapThingCategory.OBSTACLE),
    HANGING_TORSO_BRAIN_REMOVED(78, DoomMapThingCategory.OBSTACLE),

    // decoration
    CANDLE(34, DoomMapThingCategory.DECORATION),
    PASSABLE_HANGING_VICTIM_ARMS_OUT(59, DoomMapThingCategory.DECORATION),
    PASSABLE_HANGING_PAIR_OF_LEGS(60, DoomMapThingCategory.DECORATION),
    PASSABLE_HANGING_VICTIM_ONE_LEGGED(61, DoomMapThingCategory.DECORATION),
    PASSABLE_HANGING_LEG(62, DoomMapThingCategory.DECORATION),
    PASSABLE_HANGING_VICTIM_TWITCHING(63, DoomMapThingCategory.DECORATION),
    DEAD_PLAYER(15, DoomMapThingCategory.DECORATION),
    DEAD_ZOMBIEMAN(18, DoomMapThingCategory.DECORATION),
    DEAD_SHOTGUN_GUY(19, DoomMapThingCategory.DECORATION),
    DEAD_IMP(20, DoomMapThingCategory.DECORATION),
    DEAD_DEMON(21, DoomMapThingCategory.DECORATION),
    DEAD_CACODEMON(22, DoomMapThingCategory.DECORATION),
    DEAD_LOST_SOUL(23, DoomMapThingCategory.DECORATION),
    BLOODY_MESS(10, DoomMapThingCategory.DECORATION),
    BLOODY_MESS_2(12, DoomMapThingCategory.DECORATION),
    POOL_OF_BLOOD_AND_FLESH(24, DoomMapThingCategory.DECORATION),
    POOL_OF_BLOOD(79, DoomMapThingCategory.DECORATION),
    POOL_OF_BLOOD_2(80, DoomMapThingCategory.DECORATION),
    POOL_OF_BRAINS(81, DoomMapThingCategory.DECORATION),

    // game control
    MONSTER_SPAWNER(89, DoomMapThingCategory.GAME_CONTROL),
    SPAWN_SPOT(87, DoomMapThingCategory.GAME_CONTROL),

    UNKNOWN(-1, DoomMapThingCategory.UNKNOWN);

    private final int doomEdNum;
    private final DoomMapThingCategory category;

    DoomMapThingType(int inDoomEdNum, DoomMapThingCategory inCategory)
    {
        doomEdNum = inDoomEdNum;
        category = inCategory;
    }

    /**
    The number of the type in the THINGS lump, or -1 for UNKNOWN
    */
    public int getDoomEdNum()
    {
        return doomEdNum;
    }

    public DoomMapThingCategory getCategory()
    {
        return category;
    }

    /**
    The type of a number of the THINGS lump, or UNKNOWN when no thing of DOOM or DOOM II has it
    */
    public static DoomMapThingType of(int doomEdNum)
    {
        final DoomMapThingType[] types = values();
        for ( int i = 0; i < types.length; i++ ) {
            if ( types[i].doomEdNum == doomEdNum && types[i] != UNKNOWN ) {
                return types[i];
            }
        }
        return UNKNOWN;
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
