package vsdk.toolkit.physics.doom;

import vsdk.toolkit.environment.scene.WalkCommand;

/**
What the player of the Doom engine asks for in a tic (a ticcmd_t): the walk
of WalkCommand (the move forward and to the right, in the units of the engine,
0x19 walking and 0x32 running, and the turn to the left, in the high 16 bits of
an angle) and the buttons held. The walk moves the player (DoomPlayerMotion);
the buttons act on the things of the map (the weapons, the doors, the
switches), which are not modeled yet, so they are only kept.
*/
public class DoomTicCommand extends WalkCommand
{
    /// BT_ATTACK: fire the weapon
    public static final int ATTACK = 1;
    /// BT_USE: open the door, press the switch in front of the player
    public static final int USE = 2;
    /// BT_CHANGE: change to the weapon of the bits WEAPON_MASK
    public static final int CHANGE = 4;
    public static final int WEAPON_MASK = 0x38;
    public static final int WEAPON_SHIFT = 3;
    /// BT_SPECIAL: the other bits are a special action (pause, save the game)
    public static final int SPECIAL = 0x80;

    private final int buttons;

    public DoomTicCommand(int inForwardMove, int inSideMove, int inAngleTurn, int inButtons)
    {
        super(inForwardMove, inSideMove, inAngleTurn);
        buttons = inButtons;
    }

    public int getButtons()
    {
        return buttons;
    }

    public boolean isAttacking()
    {
        return (buttons & SPECIAL) == 0 && (buttons & ATTACK) != 0;
    }

    public boolean isUsing()
    {
        return (buttons & SPECIAL) == 0 && (buttons & USE) != 0;
    }

    public boolean isChangingWeapon()
    {
        return (buttons & SPECIAL) == 0 && (buttons & CHANGE) != 0;
    }

    /**
    The weapon asked for by isChangingWeapon(), from 0 (the fist)
    */
    public int getWeapon()
    {
        return (buttons & WEAPON_MASK) >> WEAPON_SHIFT;
    }
}
