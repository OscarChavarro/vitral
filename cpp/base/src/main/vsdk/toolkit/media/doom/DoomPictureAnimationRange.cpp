#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"

namespace {

struct DoomPictureAnimationRangeFields {
    bool flat;
    const char* firstName;
    const char* lastName;
};

const DoomPictureAnimationRangeFields FIELDS[DoomPictureAnimationRangeUtil::COUNT] = {
    { true, "NUKAGE1", "NUKAGE3" },
    { true, "FWATER1", "FWATER4" },
    { true, "SWATER1", "SWATER4" },
    { true, "LAVA1", "LAVA4" },
    { true, "BLOOD1", "BLOOD3" },
    { true, "RROCK05", "RROCK08" },
    { true, "SLIME01", "SLIME04" },
    { true, "SLIME05", "SLIME08" },
    { true, "SLIME09", "SLIME12" },
    { false, "BLODGR1", "BLODGR4" },
    { false, "SLADRIP1", "SLADRIP3" },
    { false, "BLODRIP1", "BLODRIP4" },
    { false, "FIREWALA", "FIREWALL" },
    { false, "GSTFONT1", "GSTFONT3" },
    { false, "FIRELAV3", "FIRELAVA" },
    { false, "FIREMAG1", "FIREMAG3" },
    { false, "FIREBLU1", "FIREBLU2" },
    { false, "ROCKRED1", "ROCKRED3" },
    { false, "BFALL1", "BFALL4" },
    { false, "SFALL1", "SFALL4" },
    { false, "WFALL1", "WFALL4" },
    { false, "DBRAIN1", "DBRAIN4" }
};

const DoomPictureAnimationRange VALUES[DoomPictureAnimationRangeUtil::COUNT] = {
    DoomPictureAnimationRange::NUKAGE,
    DoomPictureAnimationRange::FWATER,
    DoomPictureAnimationRange::SWATER,
    DoomPictureAnimationRange::LAVA,
    DoomPictureAnimationRange::BLOOD,
    DoomPictureAnimationRange::RROCK,
    DoomPictureAnimationRange::SLIME_WATER,
    DoomPictureAnimationRange::SLIME_BROWN,
    DoomPictureAnimationRange::SLIME_ROCK,
    DoomPictureAnimationRange::BLODGR,
    DoomPictureAnimationRange::SLADRIP,
    DoomPictureAnimationRange::BLODRIP,
    DoomPictureAnimationRange::FIREWALL,
    DoomPictureAnimationRange::GSTFONT,
    DoomPictureAnimationRange::FIRELAVA,
    DoomPictureAnimationRange::FIREMAG,
    DoomPictureAnimationRange::FIREBLU,
    DoomPictureAnimationRange::ROCKRED,
    DoomPictureAnimationRange::BFALL,
    DoomPictureAnimationRange::SFALL,
    DoomPictureAnimationRange::WFALL,
    DoomPictureAnimationRange::DBRAIN
};

}

constexpr int DoomPictureAnimationRangeUtil::TICS_PER_FRAME;
constexpr int DoomPictureAnimationRangeUtil::COUNT;

bool DoomPictureAnimationRangeUtil::isFlat(DoomPictureAnimationRange range)
{
    return FIELDS[static_cast<int>(range)].flat;
}

const char* DoomPictureAnimationRangeUtil::getFirstName(DoomPictureAnimationRange range)
{
    return FIELDS[static_cast<int>(range)].firstName;
}

const char* DoomPictureAnimationRangeUtil::getLastName(DoomPictureAnimationRange range)
{
    return FIELDS[static_cast<int>(range)].lastName;
}

const DoomPictureAnimationRange* DoomPictureAnimationRangeUtil::values()
{
    return VALUES;
}
