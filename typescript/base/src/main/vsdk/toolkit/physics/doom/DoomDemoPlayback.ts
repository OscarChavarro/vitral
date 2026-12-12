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
    private readonly demo: DoomDemo;
    private readonly playerIndex: number;
    private tic: number;

    public constructor(inDemo: DoomDemo) {
        this.demo = inDemo;
        this.playerIndex = inDemo.getPlayerIndex(inDemo.getConsolePlayer());
        this.tic = 0;
    }

    public nextCommand(): WalkCommand | null {
        if (this.tic >= this.demo.getTicCount()) {
            return null;
        }
        return this.demo.getCommand(this.tic++, this.playerIndex);
    }

    public getDemo(): DoomDemo {
        return this.demo;
    }

    /**
    The tic of the next command: the tics played
    */
    public getTic(): number {
        return this.tic;
    }

    public isFinished(): boolean {
        return this.tic >= this.demo.getTicCount();
    }
}
