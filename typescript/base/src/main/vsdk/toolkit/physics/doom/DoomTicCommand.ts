import { WalkCommand } from "../../environment/scene/WalkCommand.js";

/**
Port of `vsdk.toolkit.physics.doom.DoomTicCommand`.

What the player of the Doom engine asks for in a tic (a ticcmd_t): the walk
of WalkCommand (the move forward and to the right, in the units of the engine,
0x19 walking and 0x32 running, and the turn to the left, in the high 16 bits of
an angle) and the buttons held. The walk moves the player (DoomPlayerMotion);
the buttons act on the things of the map (the weapons, the doors, the
switches), which are not modeled yet, so they are only kept.
*/
export class DoomTicCommand extends WalkCommand {
    /// BT_ATTACK: fire the weapon
    public static readonly ATTACK = 1;
    /// BT_USE: open the door, press the switch in front of the player
    public static readonly USE = 2;
    /// BT_CHANGE: change to the weapon of the bits WEAPON_MASK
    public static readonly CHANGE = 4;
    public static readonly WEAPON_MASK = 0x38;
    public static readonly WEAPON_SHIFT = 3;
    /// BT_SPECIAL: the other bits are a special action (pause, save the game)
    public static readonly SPECIAL = 0x80;

    private readonly buttons: number;

    public constructor(inForwardMove: number, inSideMove: number, inAngleTurn: number, inButtons: number) {
        super(inForwardMove, inSideMove, inAngleTurn);
        this.buttons = inButtons;
    }

    public getButtons(): number {
        return this.buttons;
    }

    public isAttacking(): boolean {
        return (this.buttons & DoomTicCommand.SPECIAL) === 0 && (this.buttons & DoomTicCommand.ATTACK) !== 0;
    }

    public isUsing(): boolean {
        return (this.buttons & DoomTicCommand.SPECIAL) === 0 && (this.buttons & DoomTicCommand.USE) !== 0;
    }

    public isChangingWeapon(): boolean {
        return (this.buttons & DoomTicCommand.SPECIAL) === 0 && (this.buttons & DoomTicCommand.CHANGE) !== 0;
    }

    /**
    The weapon asked for by isChangingWeapon(), from 0 (the fist)
    */
    public getWeapon(): number {
        return (this.buttons & DoomTicCommand.WEAPON_MASK) >> DoomTicCommand.WEAPON_SHIFT;
    }
}
