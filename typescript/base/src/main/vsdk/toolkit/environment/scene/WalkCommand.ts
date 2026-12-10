/**
What the one who walks in a scene asks for in a tic (SceneWalker.tic): the move forward and to the right, from
-MAXIMUM_MOVE to MAXIMUM_MOVE (the units of Doom: 0x19 walking and 0x32 running), and the turn to the left, in
1/65536 of a turn. Only the walk: what the one who walks does to the things of the scene is not a part of it.

Without arguments, a command that asks for nothing.
*/
export class WalkCommand {
    /// The largest move of a command, forward and sideways
    public static readonly MAXIMUM_MOVE = 0x32;

    private readonly forwardMove: number;
    private readonly sideMove: number;
    private readonly turn: number;

    public constructor(inForwardMove = 0, inSideMove = 0, inTurn = 0) {
        this.forwardMove = inForwardMove;
        this.sideMove = inSideMove;
        this.turn = inTurn;
    }

    public getForwardMove(): number {
        return this.forwardMove;
    }

    public getSideMove(): number {
        return this.sideMove;
    }

    public getTurn(): number {
        return this.turn;
    }
}
