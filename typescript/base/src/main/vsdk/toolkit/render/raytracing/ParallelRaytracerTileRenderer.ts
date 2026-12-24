import { SharedCounter } from "../../../../java/concurrent/SharedCounter.js";
import type { WorkerTransferValue } from "../../../../java/concurrent/WorkerProtocol.js";
import { IllegalStateException } from "../../../../java/lang/IllegalStateException.js";
import { RaytraceStatistics } from "../../common/statistics/RaytraceStatistics.js";
import { RendererConfiguration } from "../../environment/material/RendererConfiguration.js";
import type { TriangleMeshAccelerationMethod } from "../../environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.js";
import type { SimpleSceneSnapshot } from "../../environment/scene/SimpleSceneSnapshot.js";
import { ProgressMonitor } from "../../gui/feedback/ProgressMonitor.js";
import { RGBImageUncompressed } from "../../media/image/RGBImageUncompressed.js";
import { ZBuffer } from "../../media/image/ZBuffer.js";
import { DepthBufferEncoder } from "./DepthBufferEncoder.js";
import { DepthBufferMode } from "./DepthBufferMode.js";
import type { ParallelRaytracerTileRequest, ParallelRaytracerTileResult } from "./ParallelRaytracer.js";
import {
    decodeParallelRaytracerSharedOutput,
    PARALLEL_RAYTRACER_BAND_FIELDS,
    ParallelRaytracerBandControl,
    type ParallelRaytracerSharedOutput,
} from "./ParallelRaytracerSharedOutput.js";
import { SimpleRaytracer } from "./SimpleRaytracer.js";

/**
Rebuilds, inside a worker, the scene named by a scene descriptor, seen from a
camera exported for an image of the given size.
*/
export type ParallelRaytracerSceneLoader = (
    sceneDescriptor: WorkerTransferValue,
    xSize: number,
    ySize: number,
) => SimpleSceneSnapshot;

/** Forwards every `update` of the raytracer as one progress notice. */
class NotifyingProgressMonitor extends ProgressMonitor {
    public constructor(private readonly notify: (value: WorkerTransferValue) => void) {
        super();
    }
    public begin(): void {}
    public end(): void {}
    public update(_minValue: number, _maxValue: number, _currentValue: number): void {
        this.notify(1);
    }
    public getCurrentPercent(): number {
        return 0;
    }
}

/** Counts every `update` of the raytracer (a row) in the shared progress word */
class SharedRowsProgressMonitor extends ProgressMonitor {
    public constructor(private readonly bandControl: Int32Array) {
        super();
    }
    public begin(): void {}
    public end(): void {}
    public update(_minValue: number, _maxValue: number, _currentValue: number): void {
        Atomics.add(this.bandControl, ParallelRaytracerBandControl.ROWS_DONE, 1);
        Atomics.notify(this.bandControl, ParallelRaytracerBandControl.ROWS_DONE);
    }
    public getCurrentPercent(): number {
        return 0;
    }
}

const NO_BYTES: Uint8Array = new Uint8Array(0);
/** Placeholder of `render`, replaced by `renderTile` with the counters of the request */
const NO_RAY_STATISTICS: Float64Array = new Float64Array(0);

/**
Worker-side half of `ParallelRaytracer`. Java has no counterpart: its
`TileWorker` is a `Callable` on a thread of the same JVM that shares the scene
snapshot and writes straight into the one result image. A worker shares
nothing, so this renders each band into its own copy of the image and returns
just the bytes of that band; the owner splices them into the result. The
pixels are identical either way, because a band only reads the scene and only
writes its own rows.

The scene is rebuilt (through the loader) once per scene version, and reused
for every band of that version: only the first request a worker gets for a
version carries the scene descriptor.

In shared memory mode (a request with `bandControl`), one request renders
many bands: the worker takes them from the shared counter and writes each one
in place into the owner's image and depth buffer, which it rebuilds from the
`sharedOutput` descriptor (objects over the owner's shared memory), counting
the rows done in the shared progress word. Then nothing is copied back.

A worker module installs it with the runtime of its platform, i.e. in Node:
`installNodeWorkerRuntime((request, _signal, notify) => renderer.renderTile(request, notify))`.

Each result carries the rays its request traced (`rayStatistics`, the
counters of the raytracer of this worker, cleared at each request), which the
owner adds to the slot of the worker.
Worker modules should import it by its deep specifier, not the barrel, to keep
their start-up fast.
*/
export class ParallelRaytracerTileRenderer {
    private sceneVersion: number | null = null;
    private snapshot: SimpleSceneSnapshot | null = null;
    private image: RGBImageUncompressed | null = null;
    private depth: ZBuffer | null = null;
    private sharedOutputVersion: number | null = null;
    private sharedOutput: ParallelRaytracerSharedOutput | null = null;
    private readonly raytracer: SimpleRaytracer = new SimpleRaytracer();

    /**
    @param loadScene rebuilds the scene of a descriptor
    */
    public constructor(private readonly loadScene: ParallelRaytracerSceneLoader) {}

    /**
    Renders one band.
    @param request the band and the scene to render
    @param notify sends a progress notice to the owner
    @return the bytes of the rendered band
    */
    public renderTile(
        request: ParallelRaytracerTileRequest,
        notify: (value: WorkerTransferValue) => void,
    ): ParallelRaytracerTileResult {
        // The counts of this request: the difference of the totals of this realm
        if (request.statistics) {
            RaytraceStatistics.setEnabled(true);
        }
        const before: Float64Array | null = request.statistics ? RaytraceStatistics.exportTotals() : null;
        // The rays of this request alone: the raytracer is kept between requests
        this.raytracer.clearRayStatistics();
        const result: ParallelRaytracerTileResult = this.render(request, notify);
        const rayStatistics: Float64Array = this.raytracer.getRayStatistics().exportCounters();
        if (before === null) {
            return { ...result, rayStatistics };
        }
        const totals: Float64Array = RaytraceStatistics.exportTotals();
        for (let i = 0; i < totals.length; i++) {
            totals[i] = totals[i]! - before[i]!;
        }
        return { ...result, statistics: totals, rayStatistics };
    }

    private render(
        request: ParallelRaytracerTileRequest,
        notify: (value: WorkerTransferValue) => void,
    ): ParallelRaytracerTileResult {
        if (this.sceneVersion !== request.sceneVersion || this.snapshot === null) {
            if (request.sceneDescriptor === null) {
                throw new IllegalStateException(
                    "The first band of scene version " + request.sceneVersion + " carries no scene descriptor",
                );
            }
            this.snapshot = this.loadScene(request.sceneDescriptor, request.xSize, request.ySize);
            this.sceneVersion = request.sceneVersion;
        }
        const configuration: RendererConfiguration = ParallelRaytracerTileRenderer.configurationOf(request);
        // The snapshot of this worker, prepared before its bands (cpp and Java:
        // `ParallelRaytracer`, once for all the threads)
        SimpleRaytracer.prepareAccelerationStructures(this.snapshot.getSimpleBodies(), configuration);
        this.snapshot.prepare();
        if (request.bandControl !== null) {
            return this.renderSharedBands(request, request.bandControl, configuration, this.snapshot);
        }
        if (this.image === null || this.image.getXSize() !== request.xSize || this.image.getYSize() !== request.ySize) {
            this.image = new RGBImageUncompressed();
            this.image.initNoFill(request.xSize, request.ySize);
        }

        let depthEncoder: DepthBufferEncoder | null = null;
        if (request.depthMode !== DepthBufferMode.NONE) {
            depthEncoder = new DepthBufferEncoder(
                request.depthMode as DepthBufferMode,
                this.snapshot.getCameraSnapshot(),
                request.openGlDepthRangeNear,
                request.openGlDepthRangeFar,
            );
            if (
                this.depth === null ||
                this.depth.getXSize() !== request.xSize ||
                this.depth.getYSize() !== request.ySize
            ) {
                this.depth = new ZBuffer(request.xSize, request.ySize);
            }
        }

        this.raytracer.execute(
            this.image,
            configuration,
            this.snapshot,
            request.reportProgress ? new NotifyingProgressMonitor(notify) : null,
            depthEncoder !== null ? this.depth : null,
            depthEncoder,
            request.startX,
            request.startY,
            request.startX + request.width,
            request.startY + request.height,
        );

        // `RGBImageUncompressed` stores row `y` at `(ySize - 1 - y) * rowStride`,
        // so a full-width band is one contiguous byte range. `RasterTileGenerator`
        // in LINEAR mode only ever produces full-width bands, which the owner
        // checks before handing a band over.
        const rowStride: number = request.xSize * 3;
        const raw: Uint8Array = this.image.getRawImageDirectBuffer();
        const start: number = (request.ySize - (request.startY + request.height)) * rowStride;
        const end: number = (request.ySize - request.startY) * rowStride;

        // The depth buffer stores row `y` at `y * xSize`, top row first
        const depth: Float32Array | null =
            depthEncoder !== null && this.depth !== null
                ? this.depth
                      .getZBuffer()
                      .slice(request.startY * request.xSize, (request.startY + request.height) * request.xSize)
                : null;

        return {
            startY: request.startY,
            height: request.height,
            bytes: raw.slice(start, end),
            depth,
            bandsRendered: 1,
            statistics: null,
            statisticsRealm: RaytraceStatistics.getRealmId(),
            rayStatistics: NO_RAY_STATISTICS,
        };
    }

    private static configurationOf(request: ParallelRaytracerTileRequest): RendererConfiguration {
        const configuration: RendererConfiguration = new RendererConfiguration();
        configuration.setShadingType(request.shadingType);
        configuration.setTexture(request.texture);
        configuration.setBumpMap(request.bumpMap);
        configuration.setMeshAccelerationMethod(request.meshAccelerationMethod as TriangleMeshAccelerationMethod);
        configuration.setIndirectIlluminationModels(request.indirectIlluminationModels);
        return configuration;
    }

    /**
    Shared memory mode: renders bands taken from the shared counter, in place,
    until none is left.
    */
    private renderSharedBands(
        request: ParallelRaytracerTileRequest,
        bandControl: Int32Array,
        configuration: RendererConfiguration,
        snapshot: SimpleSceneSnapshot,
    ): ParallelRaytracerTileResult {
        if (this.sharedOutputVersion !== request.sharedOutputVersion || this.sharedOutput === null) {
            if (request.sharedOutput === null) {
                throw new IllegalStateException(
                    "The first request of shared output version " +
                        request.sharedOutputVersion +
                        " carries no shared output",
                );
            }
            this.sharedOutput = decodeParallelRaytracerSharedOutput(request.sharedOutput);
            this.sharedOutputVersion = request.sharedOutputVersion;
        }
        const image: RGBImageUncompressed = this.sharedOutput.image;
        const depth: ZBuffer | null = this.sharedOutput.depth;
        const bands: Int32Array | null = request.bands;
        if (bands === null || image.getXSize() !== request.xSize || image.getYSize() !== request.ySize) {
            throw new IllegalStateException("The shared output does not match the request");
        }
        let depthEncoder: DepthBufferEncoder | null = null;
        if (request.depthMode !== DepthBufferMode.NONE && depth !== null) {
            depthEncoder = new DepthBufferEncoder(
                request.depthMode as DepthBufferMode,
                snapshot.getCameraSnapshot(),
                request.openGlDepthRangeNear,
                request.openGlDepthRangeFar,
            );
        }
        const monitor: ProgressMonitor | null = request.reportProgress
            ? new SharedRowsProgressMonitor(bandControl)
            : null;
        const nextBand: SharedCounter = new SharedCounter(bandControl, ParallelRaytracerBandControl.NEXT_BAND);
        const numberOfBands: number = Math.trunc(bands.length / PARALLEL_RAYTRACER_BAND_FIELDS);
        let rendered = 0;
        let band: number;

        while ((band = nextBand.getAndAdd(1)) < numberOfBands) {
            const field: number = band * PARALLEL_RAYTRACER_BAND_FIELDS;
            const startX: number = bands[field]!;
            const startY: number = bands[field + 1]!;
            this.raytracer.execute(
                image,
                configuration,
                snapshot,
                monitor,
                depthEncoder !== null ? depth : null,
                depthEncoder,
                startX,
                startY,
                startX + bands[field + 2]!,
                startY + bands[field + 3]!,
            );
            rendered++;
        }
        return {
            startY: 0,
            height: 0,
            bytes: NO_BYTES,
            depth: null,
            bandsRendered: rendered,
            statistics: null,
            statisticsRealm: RaytraceStatistics.getRealmId(),
            rayStatistics: NO_RAY_STATISTICS,
        };
    }
}
