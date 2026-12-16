#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"

/**
The fields of a constant of DoomPictureAnimationRange
*/
struct DoomPictureAnimationRangeFields {
    BOOLEAN flat;
    const char *firstName;
    const char *lastName;
};

/// The fields of each constant, in the order of the constants
static const DoomPictureAnimationRangeFields FIELDS[DoomPictureAnimationRange::COUNT] = {
    { TRUE, "NUKAGE1", "NUKAGE3" },
    { TRUE, "FWATER1", "FWATER4" },
    { TRUE, "SWATER1", "SWATER4" },
    { TRUE, "LAVA1", "LAVA4" },
    { TRUE, "BLOOD1", "BLOOD3" },
    { TRUE, "RROCK05", "RROCK08" },
    { TRUE, "SLIME01", "SLIME04" },
    { TRUE, "SLIME05", "SLIME08" },
    { TRUE, "SLIME09", "SLIME12" },
    { FALSE, "BLODGR1", "BLODGR4" },
    { FALSE, "SLADRIP1", "SLADRIP3" },
    { FALSE, "BLODRIP1", "BLODRIP4" },
    { FALSE, "FIREWALA", "FIREWALL" },
    { FALSE, "GSTFONT1", "GSTFONT3" },
    { FALSE, "FIRELAV3", "FIRELAVA" },
    { FALSE, "FIREMAG1", "FIREMAG3" },
    { FALSE, "FIREBLU1", "FIREBLU2" },
    { FALSE, "ROCKRED1", "ROCKRED3" },
    { FALSE, "BFALL1", "BFALL4" },
    { FALSE, "SFALL1", "SFALL4" },
    { FALSE, "WFALL1", "WFALL4" },
    { FALSE, "DBRAIN1", "DBRAIN4" }
};

BOOLEAN DoomPictureAnimationRange::isFlat() const
{
    return FIELDS[value].flat;
}

const char *DoomPictureAnimationRange::getFirstName() const
{
    return FIELDS[value].firstName;
}

const char *DoomPictureAnimationRange::getLastName() const
{
    return FIELDS[value].lastName;
}
