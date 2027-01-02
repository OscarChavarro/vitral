import { Matrix4x4d, Vector3Dd, type Camera } from "@vitral/base";
import { Device } from "../room/Device";
import { HeadModel } from "../room/HeadModel";
import { MicrophoneSet } from "../room/MicrophoneSet";

/**
The head of who walks: its ears are where the sound of the environment is heard in first person.

It goes with the camera, and looks to where the camera looks. It is not in the `Room` nor in the environment, so it is
not drawn, selected nor saved.
*/
export class WalkingHead {
    private static readonly NAME = "You";

    private readonly head = new MicrophoneSet(WalkingHead.NAME, new Vector3Dd(), true);

    public constructor() {
        this.head.setRotation(new Matrix4x4d());
        this.head.setMembers([WalkingHead.createEar("Left ear", 1.0), WalkingHead.createEar("Right ear", -1.0)]);
    }

    /** @returns the head and its ears where the camera is now; the next call moves the same ones */
    public follow(camera: Camera): MicrophoneSet {
        this.head.setPosition(camera.getPosition());
        this.head.setRotation(camera.getRotation());
        return this.head;
    }

    /** @param side 1 for the left and -1 for the right */
    private static createEar(name: string, side: number): Device {
        const ear = new Device("virtualMicrophone", name, new Vector3Dd(0.0, side * HeadModel.EAR_DISTANCE, 0.0));
        ear.setRotation(new Matrix4x4d().axisRotation((side * Math.PI) / 2.0, 0.0, 0.0, 1.0));
        return ear;
    }
}
