#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"

namespace {

class DoomPictureAnimationRangeFields {
private:
    /// BORROW: string constant; never deleted.
    const char* nameRef;
    bool flat;
    /// BORROW: string constant; never deleted.
    const char* firstNameRef;
    /// BORROW: string constant; never deleted.
    const char* lastNameRef;

public:
    /// BORROW: `nameRef`: kept in attribute `nameRef`; string constant, never deleted.
    /// BORROW: `firstNameRef`: kept in attribute `firstNameRef`; string constant, never deleted.
    /// BORROW: `lastNameRef`: kept in attribute `lastNameRef`; string constant, never deleted.
    constexpr DoomPictureAnimationRangeFields(const char* nameRef, bool flat, const char* firstNameRef, const char* lastNameRef)
        : nameRef(nameRef), flat(flat), firstNameRef(firstNameRef), lastNameRef(lastNameRef)
    {
    }

    /// BORROW (return): the attribute `nameRef`; never deleted by the caller.
    const char* getNameRef() const { return nameRef; }
    bool isFlat() const { return flat; }
    /// BORROW (return): the attribute `firstNameRef`; never deleted by the caller.
    const char* getFirstNameRef() const { return firstNameRef; }
    /// BORROW (return): the attribute `lastNameRef`; never deleted by the caller.
    const char* getLastNameRef() const { return lastNameRef; }
};

const DoomPictureAnimationRangeFields FIELDS[DoomPictureAnimationRangeUtil::COUNT] = {
    { "NUKAGE", true, "NUKAGE1", "NUKAGE3" },
    { "FWATER", true, "FWATER1", "FWATER4" },
    { "SWATER", true, "SWATER1", "SWATER4" },
    { "LAVA", true, "LAVA1", "LAVA4" },
    { "BLOOD", true, "BLOOD1", "BLOOD3" },
    { "RROCK", true, "RROCK05", "RROCK08" },
    { "SLIME_WATER", true, "SLIME01", "SLIME04" },
    { "SLIME_BROWN", true, "SLIME05", "SLIME08" },
    { "SLIME_ROCK", true, "SLIME09", "SLIME12" },
    { "BLODGR", false, "BLODGR1", "BLODGR4" },
    { "SLADRIP", false, "SLADRIP1", "SLADRIP3" },
    { "BLODRIP", false, "BLODRIP1", "BLODRIP4" },
    { "FIREWALL", false, "FIREWALA", "FIREWALL" },
    { "GSTFONT", false, "GSTFONT1", "GSTFONT3" },
    { "FIRELAVA", false, "FIRELAV3", "FIRELAVA" },
    { "FIREMAG", false, "FIREMAG1", "FIREMAG3" },
    { "FIREBLU", false, "FIREBLU1", "FIREBLU2" },
    { "ROCKRED", false, "ROCKRED1", "ROCKRED3" },
    { "BFALL", false, "BFALL1", "BFALL4" },
    { "SFALL", false, "SFALL1", "SFALL4" },
    { "WFALL", false, "WFALL1", "WFALL4" },
    { "DBRAIN", false, "DBRAIN1", "DBRAIN4" }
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
    return FIELDS[static_cast<int>(range)].isFlat();
}

const char* DoomPictureAnimationRangeUtil::getFirstName(DoomPictureAnimationRange range)
{
    return FIELDS[static_cast<int>(range)].getFirstNameRef();
}

const char* DoomPictureAnimationRangeUtil::getLastName(DoomPictureAnimationRange range)
{
    return FIELDS[static_cast<int>(range)].getLastNameRef();
}

const DoomPictureAnimationRange* DoomPictureAnimationRangeUtil::values()
{
    return VALUES;
}

const char* DoomPictureAnimationRangeUtil::name(DoomPictureAnimationRange range)
{
    return FIELDS[static_cast<int>(range)].getNameRef();
}
