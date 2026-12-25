#ifndef __DOOM_PICTURE_ANIM_RANGE__
#define __DOOM_PICTURE_ANIM_RANGE__

#include "vsdk/toolkit/common/VSDK.h"

/**
The animations of the pictures of the Doom engine (the table animdefs of P_InitPicAnims): the flats (the liquids) and
the wall textures that change while the game is played. Each one is given by the names of its first and its last
picture; its frames are all the pictures between them in the order of the WAD, so the names between them are not here.
A WAD has only the ones of its episodes.

C++ port note: a C++98 replacement of Java's enumeration
`vsdk.toolkit.media.doom.DoomPictureAnimationRange`, which keeps the
`DoomPictureAnimationRange::NUKAGE` syntax; the constants go from 0 to
COUNT - 1, and their fields are in a table of the .cpp file; `name` is the
one of Java's enum.
*/
class DoomPictureAnimationRange {
  public:
    enum Value {
        NUKAGE,
        FWATER,
        SWATER,
        LAVA,
        BLOOD,
        RROCK,
        SLIME_WATER,
        SLIME_BROWN,
        SLIME_ROCK,
        BLODGR,
        SLADRIP,
        BLODRIP,
        FIREWALL,
        GSTFONT,
        FIRELAVA,
        FIREMAG,
        FIREBLU,
        ROCKRED,
        BFALL,
        SFALL,
        WFALL,
        DBRAIN
    };

    /// The number of constants, as the length of Java's `values()`
    enum { COUNT = 22 };

    /// How long the engine shows each frame, in tics
    enum { TICS_PER_FRAME = 8 };

    DoomPictureAnimationRange(Value v) : value(v) {}
    operator Value() const { return value; }

    /**
    @return the name of the constant (i.e. "NUKAGE"), as Java's `name()`
    */
    /// BORROW (return): string constant; never deleted by the caller.
    const char *name() const;

    /**
    Whether its pictures are flats or wall textures
    */
    BOOLEAN isFlat() const;

    /// BORROW (return): string constant; never deleted by the caller.
    const char *getFirstName() const;
    /// BORROW (return): string constant; never deleted by the caller.
    const char *getLastName() const;

  private:
    Value value;
};

#endif
