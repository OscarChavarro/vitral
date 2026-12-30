import { Matrix4x4d, Vector3Dd } from "@vitral/base";
import type { Device } from "./Device";
import { HeadModel } from "./HeadModel";
import { PlacedModel } from "./PlacedModel";

/**
Virtual microphones with a name in common, which move and turn as one body.

A head is a set with a model: its place is the point between its ears. The place of any other set is the middle of its
microphones. A microphone of a set can still be moved alone.
*/
export class MicrophoneSet extends PlacedModel {
    /** Height of the ears of a person who stands */
    public static readonly HEAD_ALTITUDE = 1.6;
    public static readonly HEAD_RADIUS = 0.2;
    private static readonly NAME_DISTANCE = 0.12;

    private readonly members: Device[] = [];

    /** @param head whether it is a head */
    public constructor(
        name: string,
        position: Vector3Dd,
        private readonly head: boolean,
    ) {
        super(name, position);
    }

    public isHead(): boolean {
        return this.head;
    }

    public getMembers(): readonly Device[] {
        return this.members;
    }

    public addMember(microphone: Device): void {
        this.members.push(microphone);
    }

    public removeMember(microphone: Device): void {
        const index = this.members.indexOf(microphone);
        if (index >= 0) {
            this.members.splice(index, 1);
        }
    }

    /** False for a set without anything that has a place */
    public canBePlaced(): boolean {
        return this.head || this.members.length > 0;
    }

    public override getPosition(): Vector3Dd {
        if (this.head || this.members.length === 0) {
            return super.getPosition();
        }
        const sum = this.members.reduce((total, member) => total.add(member.getPosition()), new Vector3Dd());
        return sum.multiply(1.0 / this.members.length);
    }

    /** Takes all its microphones with it */
    public override setPosition(newPosition: Vector3Dd): void {
        const movement = newPosition.subtract(this.getPosition());
        for (const member of this.members) {
            member.setPosition(member.getPosition().add(movement));
        }
        super.setPosition(newPosition);
    }

    /** Turns all its microphones around its place */
    public override setRotation(newRotation: Matrix4x4d): void {
        const center = this.getPosition();
        const turn = newRotation.multiply(this.getRotation().invert());
        for (const member of this.members) {
            const arm = member.getPosition().subtract(center);
            member.setPosition(center.add(turn.multiply(arm)));
            member.setRotation(turn.multiply(member.getRotation()));
        }
        super.setRotation(newRotation);
    }

    public getRadius(): number {
        const center = this.getPosition();
        return this.members.reduce((largest, member) => {
            const arm = member.getPosition().subtract(center);
            return Math.max(largest, Math.hypot(arm.x(), arm.y()) + member.getRadius());
        }, MicrophoneSet.HEAD_RADIUS);
    }

    public getTop(): Vector3Dd {
        const center = this.getPosition();
        const top = this.members.reduce(
            (highest, member) => Math.max(highest, member.getPosition().z()),
            center.z() + (this.head ? HeadModel.HEIGHT : 0.0),
        );
        return new Vector3Dd(center.x(), center.y(), top + MicrophoneSet.NAME_DISTANCE);
    }
}
