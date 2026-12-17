#ifndef __VSDK_DOOM_TIC_COMMAND__
#define __VSDK_DOOM_TIC_COMMAND__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/scene/WalkCommand.h"

/**
What the player of the Doom engine asks for in a tic (a ticcmd_t): the walk
of WalkCommand (the move forward and to the right, in the units of the engine,
0x19 walking and 0x32 running, and the turn to the left, in the high 16 bits of
an angle) and the buttons held. The walk moves the player (DoomPlayerMotion);
the buttons act on the things of the map (the weapons, the doors, the
switches), which are not modeled yet, so they are only kept.
*/
class DoomTicCommand : public WalkCommand
{
  public:
    /// BT_ATTACK: fire the weapon
    enum { ATTACK = 1 };
    /// BT_USE: open the door, press the switch in front of the player
    enum { USE = 2 };
    /// BT_CHANGE: change to the weapon of the bits WEAPON_MASK
    enum { CHANGE = 4 };
    enum { WEAPON_MASK = 0x38 };
    enum { WEAPON_SHIFT = 3 };
    /// BT_SPECIAL: the other bits are a special action (pause, save the game)
    enum { SPECIAL = 0x80 };

  private:
    long buttons;

  public:
    /**
    C++ port note: a command that asks for nothing, which ArrayList needs to
    hold commands
    */
    // Only used by ArrayList
    DoomTicCommand();
    DoomTicCommand(long inForwardMove, long inSideMove, long inAngleTurn, long inButtons);

    long getButtons() const;
    BOOLEAN isAttacking() const;
    BOOLEAN isUsing() const;
    BOOLEAN isChangingWeapon() const;
    long getWeapon() const;
};

inline DoomTicCommand::DoomTicCommand()
    : WalkCommand(), buttons(0)
{
}

inline DoomTicCommand::DoomTicCommand(long inForwardMove, long inSideMove, long inAngleTurn, long inButtons)
    : WalkCommand(inForwardMove, inSideMove, inAngleTurn), buttons(inButtons)
{
}

inline long DoomTicCommand::getButtons() const
{
    return buttons;
}

inline BOOLEAN DoomTicCommand::isAttacking() const
{
    return (buttons & SPECIAL) == 0 && (buttons & ATTACK) != 0;
}

inline BOOLEAN DoomTicCommand::isUsing() const
{
    return (buttons & SPECIAL) == 0 && (buttons & USE) != 0;
}

inline BOOLEAN DoomTicCommand::isChangingWeapon() const
{
    return (buttons & SPECIAL) == 0 && (buttons & CHANGE) != 0;
}

/**
The weapon asked for by isChangingWeapon(), from 0 (the fist)
*/
inline long DoomTicCommand::getWeapon() const
{
    return (buttons & WEAPON_MASK) >> WEAPON_SHIFT;
}

#endif
