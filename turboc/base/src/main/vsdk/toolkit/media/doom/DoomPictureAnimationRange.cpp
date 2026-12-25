#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"

/**
The fields of a constant of DoomPictureAnimationRange

C++ port note: the attributes are public because the static table `FIELDS` is
initialized as an aggregate (this dialect allows it only without constructors
and private attributes), so the compiler fills it and no code runs before
`main`.
*/
struct DoomPictureAnimationRangeFields {
    /// BORROW: string constant; never deleted.
    const char *nameRef;
    BOOLEAN flat;
    /// BORROW: string constant; never deleted.
    const char *firstNameRef;
    /// BORROW: string constant; never deleted.
    const char *lastNameRef;
};

/// The fields of each constant, in the order of the constants
static const DoomPictureAnimationRangeFields FIELDS[DoomPictureAnimationRange::COUNT] = {
    { "NUKAGE", TRUE, "NUKAGE1", "NUKAGE3" },
    { "FWATER", TRUE, "FWATER1", "FWATER4" },
    { "SWATER", TRUE, "SWATER1", "SWATER4" },
    { "LAVA", TRUE, "LAVA1", "LAVA4" },
    { "BLOOD", TRUE, "BLOOD1", "BLOOD3" },
    { "RROCK", TRUE, "RROCK05", "RROCK08" },
    { "SLIME_WATER", TRUE, "SLIME01", "SLIME04" },
    { "SLIME_BROWN", TRUE, "SLIME05", "SLIME08" },
    { "SLIME_ROCK", TRUE, "SLIME09", "SLIME12" },
    { "BLODGR", FALSE, "BLODGR1", "BLODGR4" },
    { "SLADRIP", FALSE, "SLADRIP1", "SLADRIP3" },
    { "BLODRIP", FALSE, "BLODRIP1", "BLODRIP4" },
    { "FIREWALL", FALSE, "FIREWALA", "FIREWALL" },
    { "GSTFONT", FALSE, "GSTFONT1", "GSTFONT3" },
    { "FIRELAVA", FALSE, "FIRELAV3", "FIRELAVA" },
    { "FIREMAG", FALSE, "FIREMAG1", "FIREMAG3" },
    { "FIREBLU", FALSE, "FIREBLU1", "FIREBLU2" },
    { "ROCKRED", FALSE, "ROCKRED1", "ROCKRED3" },
    { "BFALL", FALSE, "BFALL1", "BFALL4" },
    { "SFALL", FALSE, "SFALL1", "SFALL4" },
    { "WFALL", FALSE, "WFALL1", "WFALL4" },
    { "DBRAIN", FALSE, "DBRAIN1", "DBRAIN4" }
};

const char *DoomPictureAnimationRange::name() const
{
    return FIELDS[value].nameRef;
}

BOOLEAN DoomPictureAnimationRange::isFlat() const
{
    return FIELDS[value].flat;
}

const char *DoomPictureAnimationRange::getFirstName() const
{
    return FIELDS[value].firstNameRef;
}

const char *DoomPictureAnimationRange::getLastName() const
{
    return FIELDS[value].lastNameRef;
}
