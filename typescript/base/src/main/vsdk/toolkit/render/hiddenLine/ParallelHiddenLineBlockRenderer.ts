import { IllegalStateException } from "../../../../java/lang/IllegalStateException.js";
import { System } from "../../../../java/lang/System.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { Camera } from "../../environment/camera/Camera.js";
import type { PolyhedralBoundedSolid } from "../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import {
    type PolyhedralBoundedSolidDescriptor,
    PolyhedralBoundedSolidTransfer,
} from "../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTransfer.js";
import type { SimpleBody } from "../../environment/scene/SimpleBody.js";
import { Calligraphic2DBuffer } from "../../media/calligraphic/Calligraphic2DBuffer.js";
import { Calligraphic3DBuffer } from "../../media/calligraphic/Calligraphic3DBuffer.js";
import { _AppelEdgeOutput, type _AppelRenderGeneration, HiddenLineRenderer } from "./HiddenLineRenderer.js";
import type {
    ParallelHiddenLineFrame,
    ParallelHiddenLineRequest,
    ParallelHiddenLineResult,
} from "./ParallelHiddenLineRenderer.js";
import {
    decodeHiddenLineBodies,
    decodeHiddenLineCamera,
    encodeHiddenLineDumps,
    packHiddenLineLines,
} from "./ParallelHiddenLineTransfer.js";

const NO_LINES: Float64Array = new Float64Array(0);

/**
Worker-side half of `ParallelHiddenLineRenderer`. Java has no counterpart: its
block workers are `Callable`s on threads of the same JVM, which share the
caller's render generation. A worker shares nothing, so it keeps a generation
of its own:
  - The solids are rebuilt from their descriptors once per geometry version
    (see `PolyhedralBoundedSolidTransfer`), and reused by every frame of that
    version.
  - The bodies (their placements, with the rebuilt solids) and the camera are
    rebuilt once per frame, and the generation is prepared over them, with
    the visibility-query caches of the solids, with the steps of the caller
    (`HiddenLineRenderer.prepareGeneration`); its edges are the caller's ones,
    in the same order, so a block names a range of them.
  - Each block of edges is processed with `HiddenLineRenderer.processEdgeRange`
    into buffers of its own, returned as packed lines.

A worker module installs one of these, i.e. for a Web Worker:
    const renderer = new ParallelHiddenLineBlockRenderer();
    self.addEventListener("message", createWorkerMessageHandler(
        (request) => renderer.renderBlock(request),
        (response) => self.postMessage(response)));
*/
export class ParallelHiddenLineBlockRenderer {
    private geometryVersion = -1;
    private solids: PolyhedralBoundedSolid[] = [];
    private frameVersion = -1;
    private generation: _AppelRenderGeneration | null = null;
    private querySolids: ArrayList<PolyhedralBoundedSolid> | null = null;

    /**
    Processes the block (or the free lines) of a request.
    @param request what the owner sent
    @return the lines (and diagnostics) of the block
    */
    public renderBlock(request: ParallelHiddenLineRequest): ParallelHiddenLineResult {
        const startTime: number = System.nanoTime();

        this.updateGeometry(request);
        this.updateFrame(request);
        const generation: _AppelRenderGeneration = this.generation!;

        if (request.freeLines !== null) {
            return this.renderFreeLines(generation, request.freeLines, startTime);
        }
        const edges: number = request.endEdge - request.firstEdge;
        const output = new _AppelEdgeOutput(
            new Calligraphic2DBuffer(2 * edges),
            new Calligraphic2DBuffer(2 * edges),
            new Calligraphic2DBuffer(2 * edges),
        );
        output.setEdgeDumps(
            generation.isCollectDiagnostics() ? new ArrayList<HiddenLineRenderer.AppelEdgeDump>() : null,
        );
        output.setDebugMessages(new ArrayList<string>());
        HiddenLineRenderer.processEdgeRange(generation, request.firstEdge, request.endEdge, output);

        const debugMessages: string[] = [];
        for (let i = 0; i < output.getDebugMessages()!.size(); i++) {
            debugMessages.push(output.getDebugMessages()!.get(i));
        }
        return {
            visibleContourLines: packHiddenLineLines(output.getVisibleContourLines()),
            visibleNonContourLines: packHiddenLineLines(output.getVisibleNonContourLines()),
            hiddenLines: packHiddenLineLines(output.getHiddenLines()),
            edgeDumps: output.getEdgeDumps() === null ? null : encodeHiddenLineDumps(output.getEdgeDumps()!),
            debugMessages,
            visibleFreeLines: null,
            hiddenFreeLines: null,
            nanoseconds: System.nanoTime() - startTime,
        };
    }

    /** Ends the visibility queries of the current generation, if any */
    public dispose(): void {
        this.endFrame();
        this.solids = [];
        this.geometryVersion = -1;
    }

    private updateGeometry(request: ParallelHiddenLineRequest): void {
        if (request.geometryVersion === this.geometryVersion) {
            return;
        }
        if (request.geometry === null) {
            throw new IllegalStateException(
                "The worker has no geometry of version " + request.geometryVersion + " and none was sent",
            );
        }
        this.endFrame();
        const descriptors = request.geometry as unknown as readonly PolyhedralBoundedSolidDescriptor[];
        this.solids = descriptors.map((descriptor) => PolyhedralBoundedSolidTransfer.decode(descriptor));
        this.geometryVersion = request.geometryVersion;
    }

    private updateFrame(request: ParallelHiddenLineRequest): void {
        if (request.frameVersion === this.frameVersion && this.generation !== null) {
            return;
        }
        if (request.frame === null) {
            throw new IllegalStateException(
                "The worker has no frame of version " + request.frameVersion + " and none was sent",
            );
        }
        this.endFrame();
        const frame = request.frame as unknown as ParallelHiddenLineFrame;
        const bodies: SimpleBody[] = decodeHiddenLineBodies(frame.bodies);
        for (let i = 0; i < bodies.length; i++) {
            bodies[i]!.setGeometryReference(this.solids[frame.solidIndexes[i]!]!);
        }
        const camera: Camera = decodeHiddenLineCamera(frame.camera);
        const generation: _AppelRenderGeneration = HiddenLineRenderer.prepareGeneration(
            bodies,
            camera,
            frame.collectDiagnostics,
        );
        // The caller's debugging edge, not the one of this realm
        generation.setDebugEdgeIndex(frame.debugEdgeIndex);
        if (!generation.isOnlyPolyhedralBoundedSolids() || generation.getCache().size() !== frame.numberOfEdges) {
            throw new IllegalStateException(
                "The worker prepared " +
                    generation.getCache().size() +
                    " edges where the caller prepared " +
                    frame.numberOfEdges,
            );
        }
        this.querySolids = HiddenLineRenderer.beginVisibilityQueries(generation, this);
        this.generation = generation;
        this.frameVersion = request.frameVersion;
    }

    private endFrame(): void {
        if (this.querySolids !== null) {
            const querySolids: ArrayList<PolyhedralBoundedSolid> = this.querySolids;
            this.querySolids = null;
            HiddenLineRenderer.endVisibilityQueries(querySolids, this);
        }
        this.generation = null;
        this.frameVersion = -1;
    }

    private renderFreeLines(
        generation: _AppelRenderGeneration,
        freeLines: readonly Float64Array[],
        startTime: number,
    ): ParallelHiddenLineResult {
        const inFreeLineSets: ArrayList<Calligraphic3DBuffer> = new ArrayList<Calligraphic3DBuffer>();
        const outVisible: ArrayList<Calligraphic2DBuffer> = new ArrayList<Calligraphic2DBuffer>();
        const outHidden: ArrayList<Calligraphic2DBuffer> = new ArrayList<Calligraphic2DBuffer>();

        for (const packed of freeLines) {
            const lines = new Calligraphic3DBuffer();
            for (let j = 0; j + 5 < packed.length; j += 6) {
                lines.add3DLine(
                    packed[j]!,
                    packed[j + 1]!,
                    packed[j + 2]!,
                    packed[j + 3]!,
                    packed[j + 4]!,
                    packed[j + 5]!,
                );
            }
            inFreeLineSets.add(lines);
            outVisible.add(new Calligraphic2DBuffer());
            outHidden.add(new Calligraphic2DBuffer());
        }
        HiddenLineRenderer.processFreeLineSets(generation, inFreeLineSets, outVisible, outHidden);

        const visibleFreeLines: Float64Array[] = [];
        const hiddenFreeLines: Float64Array[] = [];
        for (let i = 0; i < freeLines.length; i++) {
            visibleFreeLines.push(packHiddenLineLines(outVisible.get(i)));
            hiddenFreeLines.push(packHiddenLineLines(outHidden.get(i)));
        }
        return {
            visibleContourLines: NO_LINES,
            visibleNonContourLines: NO_LINES,
            hiddenLines: NO_LINES,
            edgeDumps: null,
            debugMessages: [],
            visibleFreeLines,
            hiddenFreeLines,
            nanoseconds: System.nanoTime() - startTime,
        };
    }
}
