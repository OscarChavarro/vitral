import { ObjectGraphTransfer } from "../../../../java/concurrent/ObjectGraphTransfer.js";
import type { WorkerTransferValue } from "../../../../java/concurrent/WorkerProtocol.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Quaterniond } from "../../mathCore/linealAlgebra/Quaterniond.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "../../environment/camera/Camera.js";
import { AffinePlacement } from "../../environment/scene/AffinePlacement.js";
import { SimpleBody } from "../../environment/scene/SimpleBody.js";
import { Calligraphic2DBuffer } from "../../media/calligraphic/Calligraphic2DBuffer.js";
import { HiddenLineRenderer } from "./HiddenLineRenderer.js";

/**
What `ParallelHiddenLineRenderer` and its workers exchange besides the solids
(which travel as `PolyhedralBoundedSolidDescriptor`s): the placement of the
bodies, the camera, the diagnostics of the edges and the lines.

No Java counterpart (Java threads share these objects). Bodies, camera and
diagnostics are carried with an `ObjectGraphTransfer`, which restores every
field of each object with its bits, so a worker computes with the very
placement and camera of the caller (copying them through their constructors or
setters would compute derived fields, such as the vectors of a camera, again).
The geometry of a body, its material and images, and the listeners of every
entity are not carried: a worker attaches the solids it rebuilt.
*/
/// OWN: object of this module, made on the first use; lives as long as the program
let transfer: ObjectGraphTransfer | null = null;

/// OWN (return): new object; the caller owns it
function hiddenLineTransfer(): ObjectGraphTransfer {
    if (transfer === null) {
        transfer = new ObjectGraphTransfer(
            [
                SimpleBody,
                AffinePlacement,
                Camera,
                Matrix4x4d,
                Quaterniond,
                Vector3Dd,
                ArrayList,
                HiddenLineRenderer.AppelEdgeDump,
                HiddenLineRenderer.AppelSegmentDump,
                HiddenLineRenderer.AppelEventDump,
            ],
            new Set<string>([
                "entityListeners",
                "controlSpecifications",
                "geometry",
                "materialRef",
                "textureRef",
                "normalMapRef",
                "normalMapRgb",
            ]),
        );
    }
    return transfer;
}

/** @return the placements of the bodies, without their geometries */
export function encodeHiddenLineBodies(bodies: readonly SimpleBody[]): WorkerTransferValue {
    return hiddenLineTransfer().encode(bodies);
}

/** @return the bodies encoded by `encodeHiddenLineBodies`, without geometry */
export function decodeHiddenLineBodies(value: WorkerTransferValue): SimpleBody[] {
    return hiddenLineTransfer().decode(value) as SimpleBody[];
}

/// BORROW: `cameraRef`: valid during the call
export function encodeHiddenLineCamera(cameraRef: Camera): WorkerTransferValue {
    return hiddenLineTransfer().encode(cameraRef);
}

/// OWN (return): new object; the caller owns it
export function decodeHiddenLineCamera(value: WorkerTransferValue): Camera {
    return hiddenLineTransfer().decode(value) as Camera;
}

export function encodeHiddenLineDumps(dumps: ArrayList<HiddenLineRenderer.AppelEdgeDump>): WorkerTransferValue {
    return hiddenLineTransfer().encode(dumps);
}

export function decodeHiddenLineDumps(value: WorkerTransferValue): ArrayList<HiddenLineRenderer.AppelEdgeDump> {
    return hiddenLineTransfer().decode(value) as ArrayList<HiddenLineRenderer.AppelEdgeDump>;
}

/** @return x0, y0, x1, y1 of each line of the buffer, in order */
/// BORROW: `linesRef`: valid during the call
export function packHiddenLineLines(linesRef: Calligraphic2DBuffer): Float64Array {
    const packed = new Float64Array(4 * linesRef.getNumLines());
    for (let i = 0; i < linesRef.getNumLines(); i++) {
        const ends: [Vector3Dd, Vector3Dd] = linesRef.get2DLine(i);
        packed[4 * i] = ends[0].x();
        packed[4 * i + 1] = ends[0].y();
        packed[4 * i + 2] = ends[1].x();
        packed[4 * i + 3] = ends[1].y();
    }
    return packed;
}

/** Adds to a buffer, in order, the lines packed by `packHiddenLineLines` */
/// BORROW: `linesRef`: valid during the call
export function appendHiddenLineLines(linesRef: Calligraphic2DBuffer, packed: Float64Array): void {
    for (let i = 0; i + 3 < packed.length; i += 4) {
        linesRef.add2DLine(packed[i]!, packed[i + 1]!, packed[i + 2]!, packed[i + 3]!);
    }
}
