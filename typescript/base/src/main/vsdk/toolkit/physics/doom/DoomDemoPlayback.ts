import type { WalkCommand } from "../../environment/scene/WalkCommand.js";
import type { WalkCommandSource } from "../../environment/scene/WalkCommandSource.js";
import type { DoomDemo } from "./DoomDemo.js";

/**
Port of `vsdk.toolkit.physics.doom.DoomDemoPlayback`.

The commands of a demo for the player of its view (getConsolePlayer), one
for each tic, from the first one: what makes the player walk on the map as
in the demo (CameraControllerWalker.setCommandSource). Only the walk of that
player: the other players, the things of the map and the buttons of the
commands are not played.
*/
export class DoomDemoPlayback implements WalkCommandSource {
    /// BORROW: demo of the caller; must outlive this playback
    private readonly demoRef: DoomDemo;
    private readonly playerIndex: number;
    private tic: number;

    /// BORROW: `inDemoRef`: demo of the caller; must outlive this playback
    public constructor(inDemoRef: DoomDemo) {
        this.demoRef = inDemoRef;
        this.playerIndex = inDemoRef.getPlayerIndex(inDemoRef.getConsolePlayer());
        this.tic = 0;
    }

    /// BORROW (return): command kept by the source, or null at the end; valid while the source lives
    public nextCommand(): WalkCommand | null {
        if (this.tic >= this.demoRef.getTicCount()) {
            return null;
        }
        return this.demoRef.getCommand(this.tic++, this.playerIndex);
    }

    /// BORROW (return): demo of the caller of the constructor
    public getDemo(): DoomDemo {
        return this.demoRef;
    }

    /**
    The tic of the next command: the tics played
    */
    public getTic(): number {
        return this.tic;
    }

    public isFinished(): boolean {
        return this.tic >= this.demoRef.getTicCount();
    }
}
