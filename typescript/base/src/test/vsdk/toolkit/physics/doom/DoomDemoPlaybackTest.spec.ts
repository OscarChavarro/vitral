// Port of java/base/src/test/vsdk/toolkit/physics/doom/DoomDemoPlaybackTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { DoomDemo } from "vsdk/toolkit/physics/doom/DoomDemo.js";
import { DoomDemoPlayback } from "vsdk/toolkit/physics/doom/DoomDemoPlayback.js";
import { DoomTicCommand } from "vsdk/toolkit/physics/doom/DoomTicCommand.js";

function createDemo(): DoomDemo {
    const commands = new ArrayList<DoomTicCommand>();
    for (let tic = 1; tic <= 2; tic++) {
        commands.add(new DoomTicCommand(-tic, 0, 0, 0));
        commands.add(new DoomTicCommand(tic, 0, 0, 0));
    }
    return new DoomDemo(109, 3, 1, 1, 0, false, false, false, 1, [true, true, false, false], commands);
}

/**
The playback of a demo of two players (1 and 2) with the view of the player 2,
2 tics: the commands of the player 2 move forward 1 and 2.
*/
describe("DoomDemoPlaybackTest", () => {
    it("given_demo_when_played_then_commandsOfThePlayerOfTheViewThenNone", () => {
        // Arrange
        const playback = new DoomDemoPlayback(createDemo());

        // Action
        const first = playback.nextCommand();
        const second = playback.nextCommand();
        const none = playback.nextCommand();

        // Assert
        expect(first!.getForwardMove()).toBe(1);
        expect(second!.getForwardMove()).toBe(2);
        expect(none).toBeNull();
        expect(playback.getTic()).toBe(2);
        expect(playback.isFinished()).toBe(true);
    });
});
