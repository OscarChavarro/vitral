#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingType.h"

/**
The fields of a constant of DoomMapThingType: its number in the THINGS lump and its category

C++ port note: the attributes are public because the static table `FIELDS` is
initialized as an aggregate (this dialect allows it only without constructors
and private attributes), so the compiler fills it and no code runs before
`main`.
*/
struct DoomMapThingTypeFields {
    long doomEdNum;
    DoomMapThingCategory::Value category;
};

/// The fields of each constant, in the order of the constants
static const DoomMapThingTypeFields FIELDS[DoomMapThingType::COUNT] = {
    { 1, DoomMapThingCategory::PLAYER_START },
    { 2, DoomMapThingCategory::PLAYER_START },
    { 3, DoomMapThingCategory::PLAYER_START },
    { 4, DoomMapThingCategory::PLAYER_START },
    { 11, DoomMapThingCategory::DEATHMATCH_START },
    { 14, DoomMapThingCategory::TELEPORT_DESTINATION },
    { 3004, DoomMapThingCategory::MONSTER },
    { 9, DoomMapThingCategory::MONSTER },
    { 64, DoomMapThingCategory::MONSTER },
    { 66, DoomMapThingCategory::MONSTER },
    { 67, DoomMapThingCategory::MONSTER },
    { 65, DoomMapThingCategory::MONSTER },
    { 3001, DoomMapThingCategory::MONSTER },
    { 3002, DoomMapThingCategory::MONSTER },
    { 58, DoomMapThingCategory::MONSTER },
    { 3005, DoomMapThingCategory::MONSTER },
    { 3003, DoomMapThingCategory::MONSTER },
    { 69, DoomMapThingCategory::MONSTER },
    { 3006, DoomMapThingCategory::MONSTER },
    { 7, DoomMapThingCategory::MONSTER },
    { 68, DoomMapThingCategory::MONSTER },
    { 16, DoomMapThingCategory::MONSTER },
    { 71, DoomMapThingCategory::MONSTER },
    { 84, DoomMapThingCategory::MONSTER },
    { 72, DoomMapThingCategory::MONSTER },
    { 88, DoomMapThingCategory::MONSTER },
    { 2001, DoomMapThingCategory::WEAPON },
    { 82, DoomMapThingCategory::WEAPON },
    { 2002, DoomMapThingCategory::WEAPON },
    { 2003, DoomMapThingCategory::WEAPON },
    { 2004, DoomMapThingCategory::WEAPON },
    { 2005, DoomMapThingCategory::WEAPON },
    { 2006, DoomMapThingCategory::WEAPON },
    { 2007, DoomMapThingCategory::AMMUNITION },
    { 2048, DoomMapThingCategory::AMMUNITION },
    { 2008, DoomMapThingCategory::AMMUNITION },
    { 2049, DoomMapThingCategory::AMMUNITION },
    { 2010, DoomMapThingCategory::AMMUNITION },
    { 2046, DoomMapThingCategory::AMMUNITION },
    { 2047, DoomMapThingCategory::AMMUNITION },
    { 17, DoomMapThingCategory::AMMUNITION },
    { 8, DoomMapThingCategory::AMMUNITION },
    { 2011, DoomMapThingCategory::HEALTH },
    { 2012, DoomMapThingCategory::HEALTH },
    { 2014, DoomMapThingCategory::HEALTH },
    { 2018, DoomMapThingCategory::ARMOR },
    { 2019, DoomMapThingCategory::ARMOR },
    { 2015, DoomMapThingCategory::ARMOR },
    { 2013, DoomMapThingCategory::POWER_UP },
    { 83, DoomMapThingCategory::POWER_UP },
    { 2022, DoomMapThingCategory::POWER_UP },
    { 2023, DoomMapThingCategory::POWER_UP },
    { 2024, DoomMapThingCategory::POWER_UP },
    { 2025, DoomMapThingCategory::POWER_UP },
    { 2026, DoomMapThingCategory::POWER_UP },
    { 2045, DoomMapThingCategory::POWER_UP },
    { 5, DoomMapThingCategory::KEY },
    { 6, DoomMapThingCategory::KEY },
    { 13, DoomMapThingCategory::KEY },
    { 38, DoomMapThingCategory::KEY },
    { 39, DoomMapThingCategory::KEY },
    { 40, DoomMapThingCategory::KEY },
    { 2035, DoomMapThingCategory::OBSTACLE },
    { 70, DoomMapThingCategory::OBSTACLE },
    { 85, DoomMapThingCategory::OBSTACLE },
    { 86, DoomMapThingCategory::OBSTACLE },
    { 2028, DoomMapThingCategory::OBSTACLE },
    { 30, DoomMapThingCategory::OBSTACLE },
    { 31, DoomMapThingCategory::OBSTACLE },
    { 32, DoomMapThingCategory::OBSTACLE },
    { 33, DoomMapThingCategory::OBSTACLE },
    { 37, DoomMapThingCategory::OBSTACLE },
    { 36, DoomMapThingCategory::OBSTACLE },
    { 41, DoomMapThingCategory::OBSTACLE },
    { 42, DoomMapThingCategory::OBSTACLE },
    { 43, DoomMapThingCategory::OBSTACLE },
    { 44, DoomMapThingCategory::OBSTACLE },
    { 45, DoomMapThingCategory::OBSTACLE },
    { 46, DoomMapThingCategory::OBSTACLE },
    { 55, DoomMapThingCategory::OBSTACLE },
    { 56, DoomMapThingCategory::OBSTACLE },
    { 57, DoomMapThingCategory::OBSTACLE },
    { 47, DoomMapThingCategory::OBSTACLE },
    { 48, DoomMapThingCategory::OBSTACLE },
    { 35, DoomMapThingCategory::OBSTACLE },
    { 54, DoomMapThingCategory::OBSTACLE },
    { 25, DoomMapThingCategory::OBSTACLE },
    { 26, DoomMapThingCategory::OBSTACLE },
    { 27, DoomMapThingCategory::OBSTACLE },
    { 28, DoomMapThingCategory::OBSTACLE },
    { 29, DoomMapThingCategory::OBSTACLE },
    { 49, DoomMapThingCategory::OBSTACLE },
    { 50, DoomMapThingCategory::OBSTACLE },
    { 51, DoomMapThingCategory::OBSTACLE },
    { 52, DoomMapThingCategory::OBSTACLE },
    { 53, DoomMapThingCategory::OBSTACLE },
    { 73, DoomMapThingCategory::OBSTACLE },
    { 74, DoomMapThingCategory::OBSTACLE },
    { 75, DoomMapThingCategory::OBSTACLE },
    { 76, DoomMapThingCategory::OBSTACLE },
    { 77, DoomMapThingCategory::OBSTACLE },
    { 78, DoomMapThingCategory::OBSTACLE },
    { 34, DoomMapThingCategory::DECORATION },
    { 59, DoomMapThingCategory::DECORATION },
    { 60, DoomMapThingCategory::DECORATION },
    { 61, DoomMapThingCategory::DECORATION },
    { 62, DoomMapThingCategory::DECORATION },
    { 63, DoomMapThingCategory::DECORATION },
    { 15, DoomMapThingCategory::DECORATION },
    { 18, DoomMapThingCategory::DECORATION },
    { 19, DoomMapThingCategory::DECORATION },
    { 20, DoomMapThingCategory::DECORATION },
    { 21, DoomMapThingCategory::DECORATION },
    { 22, DoomMapThingCategory::DECORATION },
    { 23, DoomMapThingCategory::DECORATION },
    { 10, DoomMapThingCategory::DECORATION },
    { 12, DoomMapThingCategory::DECORATION },
    { 24, DoomMapThingCategory::DECORATION },
    { 79, DoomMapThingCategory::DECORATION },
    { 80, DoomMapThingCategory::DECORATION },
    { 81, DoomMapThingCategory::DECORATION },
    { 89, DoomMapThingCategory::GAME_CONTROL },
    { 87, DoomMapThingCategory::GAME_CONTROL },
    { -1, DoomMapThingCategory::UNKNOWN }
};

long DoomMapThingType::getDoomEdNum() const
{
    return FIELDS[value].doomEdNum;
}

DoomMapThingCategory DoomMapThingType::getCategory() const
{
    return FIELDS[value].category;
}

DoomMapThingType DoomMapThingType::of(long doomEdNum)
{
    long i;

    for ( i = 0; i < COUNT; i++ ) {
        if ( FIELDS[i].doomEdNum == doomEdNum && i != UNKNOWN ) {
            return DoomMapThingType((Value)i);
        }
    }
    return DoomMapThingType(UNKNOWN);
}
