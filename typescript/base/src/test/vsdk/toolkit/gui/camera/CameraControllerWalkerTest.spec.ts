// Translation of cpp/base/src/test/vsdk/toolkit/gui/camera/CameraControllerWalkerTest.cpp
import { beforeEach, describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectTrue } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { SceneWalker } from "vsdk/toolkit/environment/scene/SceneWalker.js";
import { WalkCommand } from "vsdk/toolkit/environment/scene/WalkCommand.js";
import type { WalkCommandSource } from "vsdk/toolkit/environment/scene/WalkCommandSource.js";
import { CameraControllerWalker } from "vsdk/toolkit/gui/camera/CameraControllerWalker.js";
import { KeyEvent } from "vsdk/toolkit/gui/KeyEvent.js";

/**
One who walks at 35 tics per second that does not move: its eyes are at (1, 2, 3), looking along +y
(the nested class `RecordingWalker` of the C++ test)
*/
class RecordingWalker extends SceneWalker {
    private status: number;
    private readonly commands: ArrayList<WalkCommand>;

    public constructor() {
        super();
        this.status = SceneWalker.WALKING;
        this.commands = new ArrayList<WalkCommand>();
    }

    public setStatus(inStatus: number): void {
        this.status = inStatus;
    }

    public getCommands(): ArrayList<WalkCommand> {
        return this.commands;
    }

    public override getTicsPerSecond(): number {
        return 35;
    }

    public override getStatus(): number {
        return this.status;
    }

    public override tic(command: WalkCommand): void {
        this.commands.add(command);
    }

    public override getEyePosition(): Vector3Dd {
        return new Vector3Dd(1, 2, 3);
    }

    public override getYaw(): number {
        return Math.acos(-1.0) / 2.0;
    }
}

/**
A source of the commands given, one for each tic, and then none (the nested class `ListSource` of the Java test)
*/
class ListSource implements WalkCommandSource {
    private readonly commands: WalkCommand[];
    private next: number;

    public constructor(inCommands: WalkCommand[]) {
        this.commands = inCommands;
        this.next = 0;
    }

    public nextCommand(): WalkCommand | null {
        return this.next < this.commands.length ? this.commands[this.next++]! : null;
    }
}

/**
The tests of CameraControllerWalker, with one who walks that keeps the commands of its tics.
*/
describe("CameraControllerWalkerTest", () => {
    // The time of the first tick
    const START = 10.0;
    let camera: Camera;
    let walker: RecordingWalker;

    beforeEach(() => {
        camera = new Camera();
        walker = new RecordingWalker();
    });

    /**
    The event of a key, with the modifiers given
    */
    const key = (keycode: number, modifierMask: number): KeyEvent => {
        const event = new KeyEvent();
        event.setKeycode(keycode);
        event.setModifierMask(modifierMask);
        return event;
    };

    /**
    The time at which the tics given are due, half a tic later
    */
    const after = (tics: number): number => {
        return START + (tics + 0.5) / 35.0;
    };

    it("AKeyHeldWalksInEachTicDueAndTheCameraLooksFromTheEyes", () => {
        // Arrange
        const controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);

        // Action
        const taken = controller.processKeyPressedEvent(key(KeyEvent.KEY_W, 0));
        controller.tick(after(3));

        // Assert
        expectTrue(taken);
        expectEq(3, walker.getCommands().size());
        for (let i = 0; i < 3; i++) {
            expectEq(0x19, walker.getCommands().get(i).getForwardMove());
            expectEq(0, walker.getCommands().get(i).getTurn());
        }
        expectDoubleEq(1.0, camera.getPosition().x());
        expectDoubleEq(2.0, camera.getPosition().y());
        expectDoubleEq(3.0, camera.getPosition().z());
    });

    it("ShiftRunsAndTheKeysThatAreNotOfTheWalkAreLeftToTheHost", () => {
        // Arrange
        const controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);

        // Action: a running walk, and the keys of a game (use, attack, a weapon) pressed and released
        controller.processKeyPressedEvent(key(KeyEvent.KEY_W, KeyEvent.MASK_SHIFT));
        const space = controller.processKeyPressedEvent(key(KeyEvent.KEY_SPACE, KeyEvent.MASK_SHIFT));
        controller.processKeyReleasedEvent(key(KeyEvent.KEY_SPACE, KeyEvent.MASK_SHIFT));
        const control = controller.processKeyPressedEvent(key(KeyEvent.KEY_LCTRL, KeyEvent.MASK_SHIFT));
        const three = controller.processKeyPressedEvent(key(KeyEvent.KEY_3, 0));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_LSHIFT, KeyEvent.MASK_SHIFT));
        controller.tick(after(2));

        // Assert
        expectFalse(space);
        expectFalse(control);
        expectFalse(three);
        expectEq(2, walker.getCommands().size());
        expectEq(0x32, walker.getCommands().get(0).getForwardMove());
        expectEq(0x32, walker.getCommands().get(1).getForwardMove());
    });

    it("ATurnStartsSlow", () => {
        // Arrange
        const controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_LEFT, 0));
        controller.tick(after(CameraControllerWalker.SLOW_TURN_TICS + 1));

        // Assert: the count of the tics held goes up before the test, so the first SLOW_TURN_TICS - 1 tics go slow
        expectEq(CameraControllerWalker.SLOW_TURN_TICS + 1, walker.getCommands().size());
        expectEq(320, walker.getCommands().get(0).getTurn());
        expectEq(
            320,
            walker
                .getCommands()
                .get(CameraControllerWalker.SLOW_TURN_TICS - 2)
                .getTurn(),
        );
        expectEq(
            640,
            walker
                .getCommands()
                .get(CameraControllerWalker.SLOW_TURN_TICS - 1)
                .getTurn(),
        );
    });

    it("APauseRunsTenTicsAtMost", () => {
        // Arrange
        const controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);

        // Action
        controller.tick(START + 5.0);

        // Assert
        expectEq(CameraControllerWalker.MAXIMUM_TICS_PER_TICK, walker.getCommands().size());
    });

    it("NoTicsRunOnceTheWalkerStops", () => {
        // Arrange
        const controller = new CameraControllerWalker(camera, walker);
        controller.tick(START);
        walker.setStatus(SceneWalker.STOPPED);

        // Action
        controller.tick(after(5));

        // Assert
        expectEq(0, walker.getCommands().size());
    });

    it("WithoutGroundTheCameraFlies", () => {
        // Arrange
        walker.setStatus(SceneWalker.NO_GROUND);
        const start = new Vector3Dd(camera.getPosition());
        const controller = new CameraControllerWalker(camera, walker);

        // Action
        controller.tick(START);
        const taken = controller.processKeyPressedEvent(key(KeyEvent.KEY_UP, 0));
        controller.tick(after(5));

        // Assert: the keys are the ones of the flight, and the walker does not move the camera
        expectTrue(taken);
        expectEq(0, walker.getCommands().size());
        expectDoubleEq(start.x(), camera.getPosition().x());
        expectDoubleEq(start.y(), camera.getPosition().y());
        expectDoubleEq(start.z(), camera.getPosition().z());
    });

    it("WithACommandSourceTheTicsTakeItsCommandsUntilItHasNoMore", () => {
        // Arrange: a source of 3 commands, and the key W held
        const commands: WalkCommand[] = [];
        for (let i = 0; i < 3; i++) {
            commands.push(new WalkCommand(i, -i, 256 * i));
        }
        const controller = new CameraControllerWalker(camera, walker);
        controller.setCommandSource(new ListSource(commands));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_W, 0));
        controller.tick(START);

        // Action
        controller.tick(after(5));

        // Assert
        expectEq(3, walker.getCommands().size());
        for (let i = 0; i < 3; i++) {
            expectTrue(walker.getCommands().get(i) === commands[i]);
        }
    });
});
