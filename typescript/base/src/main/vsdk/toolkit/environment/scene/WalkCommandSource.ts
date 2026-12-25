import type { WalkCommand } from "./WalkCommand.js";

/**
Port of `vsdk.toolkit.environment.scene.WalkCommandSource`.

Where the commands of the tics of the one who walks in a scene come from when
they do not come from the keys and the mouse, such as a recorded walk (the demo
of a game): one command for each tic, in order.
*/
export interface WalkCommandSource {
    /**
    @return the command of the next tic, or null when there are no more
    */
    /// BORROW (return): command kept by the source, or null at the end; valid while the source lives
    nextCommand(): WalkCommand | null;
}
