import { PolyhedralBoundedSolidValidationEngine } from "@vitral/base";
import { describe, expect, it } from "vitest";
import { HeadModel } from "./HeadModel";
import { LoudspeakerModel } from "./LoudspeakerModel";
import { MicrophoneModel } from "./MicrophoneModel";
import { SolidMesh, type SolidMeshArrays } from "./SolidMesh";
import type { SolidPart } from "./SolidParts";
import { VirtualMicrophoneModel } from "./VirtualMicrophoneModel";
import { VirtualSourceModel } from "./VirtualSourceModel";

const TIMEOUT = 60000;

/** The volume inside the triangles: negative when they look inwards */
function volumeOf({ positions }: SolidMeshArrays): number {
    let volume = 0.0;
    for (let i = 0; i < positions.length; i += 9) {
        const [ax, ay, az, bx, by, bz, cx, cy, cz] = positions.subarray(i, i + 9);
        volume += ax * (by * cz - bz * cy) + ay * (bz * cx - bx * cz) + az * (bx * cy - by * cx);
    }
    return volume / 6.0;
}

function checkParts(parts: readonly SolidPart[]): void {
    for (const part of parts) {
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(part.solid), part.name).toBe(true);
        const mesh = SolidMesh.triangulate(part.solid);
        expect(mesh.normals.length, part.name).toBe(mesh.positions.length);
        expect(volumeOf(mesh), part.name).toBeGreaterThan(0.0);
    }
}

/** The smallest and the largest value of a coordinate in all the pieces */
function rangeOf(parts: readonly SolidPart[], axis: number): [number, number] {
    const bounds = parts.map((part) => part.solid.getMinMax());
    return [Math.min(...bounds.map((box) => box[axis])), Math.max(...bounds.map((box) => box[axis + 3]))];
}

describe("the solids of the devices", () => {
    it(
        "make a loudspeaker of valid pieces that stands on the floor",
        () => {
            const parts = LoudspeakerModel.createParts();
            checkParts(parts);
            const [bottom, top] = rangeOf(parts, 2);
            expect(bottom).toBeCloseTo(0.0, 6);
            expect(top).toBeCloseTo(LoudspeakerModel.HEIGHT, 6);
            const [left, right] = rangeOf(parts, 1);
            expect(right - left).toBeCloseTo(LoudspeakerModel.WIDTH, 6);
        },
        TIMEOUT,
    );

    it(
        "make a microphone of valid pieces that stands on the floor",
        () => {
            const parts = MicrophoneModel.createParts();
            checkParts(parts);
            const [bottom, top] = rangeOf(parts, 2);
            expect(bottom).toBeCloseTo(0.0, 6);
            expect(top).toBeGreaterThanOrEqual(MicrophoneModel.HEIGHT);
        },
        TIMEOUT,
    );

    it(
        "make the virtual devices and the head of valid pieces around their origin",
        () => {
            const source = VirtualSourceModel.createParts();
            const microphone = VirtualMicrophoneModel.createParts();
            const head = HeadModel.createParts();
            [source, microphone, head].forEach(checkParts);
            const [bottom, top] = rangeOf(source, 2);
            expect(top).toBeCloseTo(-bottom, 6);
            expect(rangeOf(microphone, 0)[1]).toBeCloseTo(VirtualMicrophoneModel.RADIUS, 6);
            expect(rangeOf(head, 2)[1]).toBeCloseTo(HeadModel.HEIGHT, 6);
            // The nose looks to +X
            const [back, front] = rangeOf(head, 0);
            expect(front).toBeGreaterThan(-back);
            // The middle of the grille of an ear is out of the head
            expect(rangeOf(head, 1)[1]).toBeLessThan(HeadModel.EAR_DISTANCE);
        },
        TIMEOUT,
    );
});
