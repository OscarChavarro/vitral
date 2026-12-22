import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "../../../../java/lang/IllegalStateException.js";
import { platformPrintln } from "../../../../java/lang/_PlatformConsole.js";
import { SharedMemorySupport } from "../../../../java/concurrent/SharedMemorySupport.js";
import type { WorkerExecutor, WorkerTransferValue } from "../../../../java/concurrent/WorkerProtocol.js";
import type { ArrayList } from "../../../../java/util/ArrayList.js";
import { ConcurrentLinkedQueue } from "../../../../java/util/concurrent/ConcurrentLinkedQueue.js";
import { RaytraceStatistics } from "../../common/statistics/RaytraceStatistics.js";
import { RenderRayStatistics } from "../../common/statistics/RenderRayStatistics.js";
import type { RendererConfiguration } from "../../environment/material/RendererConfiguration.js";
import { ParallelProgressMonitorConsumer } from "../../gui/feedback/parallel/ParallelProgressMonitorConsumer.js";
import { ParallelProgressMonitorEvent } from "../../gui/feedback/parallel/ParallelProgressMonitorEvent.js";
import { ParallelProgressMonitorProducer } from "../../gui/feedback/parallel/ParallelProgressMonitorProducer.js";
import { SharedArrayAllocator } from "../../common/memoryManagement/SharedArrayAllocator.js";
import { SharedRegion } from "../../common/memoryManagement/SharedRegion.js";
import { RGBImageUncompressed } from "../../media/image/RGBImageUncompressed.js";
import { ZBuffer } from "../../media/image/ZBuffer.js";
import { DepthBufferMode } from "./DepthBufferMode.js";
import type { RasterTileArea } from "./RasterTileArea.js";
import { RasterTileGenerationStrategy } from "./RasterTileGenerationStrategy.js";
import { RasterTileGenerator } from "./RasterTileGenerator.js";
import {
    encodeParallelRaytracerSharedOutput,
    PARALLEL_RAYTRACER_BAND_FIELDS,
    ParallelRaytracerBandControl,
} from "./ParallelRaytracerSharedOutput.js";

/**
One band of the image, as the owner asks a worker to render it (see
`ParallelRaytracerTileRenderer`).
*/
export interface ParallelRaytracerTileRequest {
    /**
    Whatever the worker needs to rebuild the scene (i.e. a scene file name),
    sent only with the first request a worker gets for a scene version; null
    in the following ones, since the worker keeps the scene of that version
    */
    readonly sceneDescriptor: WorkerTransferValue;
    /**
    Changes when `execute` gets another scene descriptor or image size: a
    worker rebuilds the scene when it changes
    */
    readonly sceneVersion: number;
    /** False to render without sending progress notices */
    readonly reportProgress: boolean;
    readonly xSize: number;
    readonly ySize: number;
    /** The only `RendererConfiguration` bits `SimpleRaytracer` reads */
    readonly shadingType: number;
    readonly texture: boolean;
    readonly bumpMap: boolean;
    /**
    `RendererConfiguration.getMeshAccelerationMethod` (a
    `TriangleMeshAccelerationMethod`). C++ builds the acceleration structures
    once before starting its threads; a worker has its own copy of the scene,
    so it builds them on its first band (see `SimpleRaytracer.execute`).
    */
    readonly meshAccelerationMethod: number;
    /**
    `RendererConfiguration.getIndirectIlluminationModels`: the bits of the
    indirect illumination schemes the shaders of the worker add
    */
    readonly indirectIlluminationModels: number;
    readonly startX: number;
    readonly startY: number;
    readonly width: number;
    readonly height: number;
    /** Kind of depth to return with the band (a `DepthBufferMode`) */
    readonly depthMode: string;
    /** `depthRange` of `DepthBufferMode.OPENGL_DEPTH` */
    readonly openGlDepthRangeNear: number;
    readonly openGlDepthRangeFar: number;
    /**
    Shared memory mode: the image and depth buffer the worker writes in place
    (see `ParallelRaytracerSharedOutput`), sent when `sharedOutputVersion`
    changes for the worker, null otherwise and in band mode
    */
    readonly sharedOutput: WorkerTransferValue;
    /** Changes when the shared output changes: the worker decodes it again */
    readonly sharedOutputVersion: number;
    /**
    Shared memory mode: the bands of the image, `PARALLEL_RAYTRACER_BAND_FIELDS`
    integers each (`startX`, `startY`, `width`, `height`); null in band mode,
    where the band is `startX`, `startY`, `width` and `height` above
    */
    readonly bands: Int32Array | null;
    /**
    Shared memory mode: the words of `ParallelRaytracerBandControl` (the next
    band to take, the rows done); null in band mode
    */
    readonly bandControl: Int32Array | null;
    /** True when the owner counts `RaytraceStatistics`: the worker returns its counts */
    readonly statistics: boolean;
    readonly [key: string]: WorkerTransferValue;
}

/**
The pixels of one rendered band, returned by a worker; in shared memory mode
the pixels are already in place, and it only counts the bands rendered.
*/
export interface ParallelRaytracerTileResult {
    readonly startY: number;
    readonly height: number;
    /** The band (empty in shared memory mode) */
    readonly bytes: Uint8Array;
    /** Depth of the rows of the band, top row first, or null without depth mode or in shared memory mode */
    readonly depth: Float32Array | null;
    /** Bands the worker rendered for the request */
    readonly bandsRendered: number;
    /**
    What the request added to the `RaytraceStatistics` of the worker
    (`exportTotals` order), or null when the statistics are not counted
    */
    readonly statistics: Float64Array | null;
    /** `RaytraceStatistics.getRealmId()` of the worker: counts of this realm are already here */
    readonly statisticsRealm: number;
    /**
    Rays the worker traced for the request (`RenderRayStatistics.exportCounters`
    order), always counted: the owner adds them to the slot of the worker
    */
    readonly rayStatistics: Float64Array;
    readonly [key: string]: WorkerTransferValue;
}

/** Creates one worker; the platform decides how (Web Worker, Node worker...). */
export type ParallelRaytracerWorkerFactory = () => WorkerExecutor<
    ParallelRaytracerTileRequest,
    ParallelRaytracerTileResult
>;

/**
TypeScript counterpart of Java's `vsdk.toolkit.render.raytracing.ParallelRaytracer`.

As in Java, it raytraces an image with as many threads as processors are
available: the image is split in horizontal bands (see `RasterTileGenerator`),
several per thread, and each thread takes the next pending band when it
finishes one, so threads stay busy even if some areas of the image are much
more expensive than others. The threads are created once and reused by every
call, so it suits interactive use; `dispose` stops them.

Differences forced by the platform, where threads are workers without a
shared heap and without a blocking join:
  - The workers come from a `ParallelRaytracerWorkerFactory`, since
    `@vitral/base` does not know which platform it runs on. Each worker module
    installs a `ParallelRaytracerTileRenderer`.
  - The scene snapshot is not shared as an object, so `execute` receives a
    `sceneDescriptor` from which each worker rebuilds the scene once per scene
    version (and reuses it for all its bands) instead of the snapshot itself.
    The version changes when the descriptor (compared with `===`) or the
    image size changes, so passing the same descriptor again reuses the
    workers' scene. The descriptor travels once per worker and version: it may
    be a large encoded object graph (see `SimpleSceneSnapshotTransfer`, whose
    arrays are shared, not copied, when the scene was built with a
    `SharedArrayAllocator`).
  - With shared memory (`SharedMemorySupport.isAvailable()`, a cross-origin
    isolated page in a browser; see `setSharedMemoryEnabled`), each worker
    gets one request per `execute`: it takes bands from a shared counter, as
    the Java threads poll their queue, and writes each one in place into the
    image (and depth buffer), which are in shared memory; progress is a shared
    counter of rows that the owner reads (`Atomics.waitAsync`, or polling).
    When the caller's image or depth buffer is not in shared memory (it was
    not allocated with a `SharedArrayAllocator`), the workers write into a
    shared one kept here, copied into the caller's once complete.
  - Without shared memory, the owner polls the queue for each worker, sends it
    one band per message and splices the bytes of each band the worker
    returns; progress arrives as notices. Bands never overlap, so in both
    modes the image is the one Java builds in place.
  - `execute` answers a promise where Java blocks.
  - Each worker returns the rays it traced for a request with its result
    (`ParallelRaytracerTileResult.rayStatistics`); the owner adds them to the
    slot of the worker, as C++ threads write their own slot.

Optionally (see `setDepthBufferMode`), each call also exports the depth of
the primary ray of every pixel into a `ZBuffer` of the size of the image:
native ray distances, or depth values normalized as OpenGL / WebGL would
store them for the same camera (with its near and far planes and the
configured depth range), so the raytraced image can be composited with
rasterized geometry (see `DepthBufferMode`). Rows of the depth buffer follow
the rows of the image: row 0 is the top one. Each worker returns the depth of
its band along with its pixels.
*/
export class ParallelRaytracer {
    /** Bands per thread: more bands balance the load better */
    private static readonly BANDS_PER_THREAD = 8;
    /** Longest wait between two reads of the progress of the workers */
    private static readonly PROGRESS_POLL_MILLISECONDS = 50;

    private readonly numberOfThreads: number;
    private workers: WorkerExecutor<ParallelRaytracerTileRequest, ParallelRaytracerTileResult>[] | null = null;
    private sceneVersion = 0;
    private depthBufferMode: DepthBufferMode = DepthBufferMode.NONE;
    private openGlDepthRangeNear = 0.0;
    private openGlDepthRangeFar = 1.0;
    /** Depth buffer of the last `execute` call, reused while its size fits */
    private depthBuffer: ZBuffer | null = null;
    private sharedMemoryEnabled = true;
    /** What gave the current scene version: descriptor and image size */
    private versionDescriptor: WorkerTransferValue = null;
    private versionXSize = -1;
    private versionYSize = -1;
    /** Scene version each worker holds (-1: none) */
    private workerSceneVersions: number[] = [];
    /** Shared image and depth buffer the workers write when the caller's are not shared */
    private sharedImage: RGBImageUncompressed | null = null;
    private sharedDepth: ZBuffer | null = null;
    /** The shared output last encoded, its descriptor and version, and the version each worker holds */
    private sharedOutputImage: Uint8Array | null = null;
    private sharedOutputDepth: Float32Array | null = null;
    private sharedOutputDescriptor: WorkerTransferValue = null;
    private sharedOutputVersion = 0;
    private workerOutputVersions: number[] = [];
    /** Rays of the last `execute` call, summed over the threads */
    private readonly rayStatistics: RenderRayStatistics = new RenderRayStatistics();

    /**
    @param workerFactory creates each of the workers
    @param numberOfThreads number of workers to render with (at least 1); by
    default, one per available processor
    */
    public constructor(
        private readonly workerFactory: ParallelRaytracerWorkerFactory,
        numberOfThreads: number = ParallelRaytracer.availableProcessors(),
    ) {
        if (!Number.isInteger(numberOfThreads) || numberOfThreads <= 0) {
            throw new IllegalArgumentException("numberOfThreads must be > 0");
        }
        this.numberOfThreads = numberOfThreads;
    }

    /**
    @return the number of processors the platform reports (`hardwareConcurrency`,
    available both in browsers and in Node), or 1 if it reports none
    */
    public static availableProcessors(): number {
        const count: number | undefined = typeof navigator !== "undefined" ? navigator.hardwareConcurrency : undefined;
        return count !== undefined && count > 0 ? count : 1;
    }

    /** @return number of workers used to render */
    public getNumberOfThreads(): number {
        return this.numberOfThreads;
    }

    /**
    @return rays traced by the last `execute` call, summed over its threads
    (see `SimpleRaytracer.getRayStatistics`)
    */
    public getRayStatistics(): RenderRayStatistics {
        return this.rayStatistics;
    }

    /**
    Selects whether `execute` uses shared memory when the platform has it
    (the default) or the band per message path.
    @param enabled false to always send one band per message
    */
    public setSharedMemoryEnabled(enabled: boolean): void {
        this.sharedMemoryEnabled = enabled;
    }

    /** @return true when the next `execute` writes the image in place, in shared memory */
    public isSharedMemoryUsed(): boolean {
        return this.sharedMemoryEnabled && SharedMemorySupport.isAvailable();
    }

    /**
    Selects whether (and how) the next `execute` calls export a depth buffer.
    @param mode kind of depth buffer; null is taken as `NONE`
    */
    public setDepthBufferMode(mode: DepthBufferMode | null): void {
        this.depthBufferMode = mode === null ? DepthBufferMode.NONE : mode;
        if (this.depthBufferMode === DepthBufferMode.NONE) {
            this.depthBuffer = null;
        }
    }

    /** @return kind of depth buffer exported by `execute` */
    public getDepthBufferMode(): DepthBufferMode {
        return this.depthBufferMode;
    }

    /**
    Sets the mapping from normalized device depth to window depth used by
    `DepthBufferMode.OPENGL_DEPTH`, as `depthRange`. By default [0, 1].
    @param near window depth of the near plane
    @param far window depth of the far plane
    */
    public setOpenGlDepthRange(near: number, far: number): void {
        this.openGlDepthRangeNear = near;
        this.openGlDepthRangeFar = far;
    }

    /** @return window depth of the near plane for `DepthBufferMode.OPENGL_DEPTH` */
    public getOpenGlDepthRangeNear(): number {
        return this.openGlDepthRangeNear;
    }

    /** @return window depth of the far plane for `DepthBufferMode.OPENGL_DEPTH` */
    public getOpenGlDepthRangeFar(): number {
        return this.openGlDepthRangeFar;
    }

    /**
    @return depth buffer filled by the last `execute` call, of the size of
    its image, or null if the depth buffer mode is `NONE` or nothing was
    rendered yet. It is reused (overwritten) by the next calls.
    */
    public getDepthBuffer(): ZBuffer | null {
        return this.depthBuffer;
    }

    private getWorkers(): WorkerExecutor<ParallelRaytracerTileRequest, ParallelRaytracerTileResult>[] {
        if (this.workers === null) {
            this.workers = [];
            this.workerSceneVersions = [];
            this.workerOutputVersions = [];
            for (let i = 0; i < this.numberOfThreads; i++) {
                this.workers.push(this.workerFactory());
                this.workerSceneVersions.push(-1);
                this.workerOutputVersions.push(-1);
            }
        }
        return this.workers;
    }

    /**
    Raytraces the scene into the whole image, resolving when it is complete.
    @param resultingImage image to fill; its size gives the resolution
    @param rendererConfiguration quality settings
    @param sceneDescriptor what each worker needs to rebuild the scene
    @param reportProgress true to report in the console the number of
    threads and the progress
    */
    public async execute(
        resultingImage: RGBImageUncompressed,
        rendererConfiguration: RendererConfiguration,
        sceneDescriptor: WorkerTransferValue,
        reportProgress: boolean,
    ): Promise<void>;
    /**
    Raytraces the scene into the whole image and into a depth buffer given by
    the caller, independently of the configured depth buffer mode.
    @param resultingImage image to fill; its size gives the resolution
    @param outDepth depth buffer of the size of the image to fill
    @param depthMode kind of depth values to write; `NONE` leaves `outDepth`
    untouched
    @param rendererConfiguration quality settings
    @param sceneDescriptor what each worker needs to rebuild the scene
    @param reportProgress true to report in the console the number of
    threads and the progress
    */
    public async execute(
        resultingImage: RGBImageUncompressed,
        outDepth: ZBuffer | null,
        depthMode: DepthBufferMode,
        rendererConfiguration: RendererConfiguration,
        sceneDescriptor: WorkerTransferValue,
        reportProgress: boolean,
    ): Promise<void>;
    public async execute(
        resultingImage: RGBImageUncompressed,
        ...args: (ZBuffer | null | DepthBufferMode | RendererConfiguration | WorkerTransferValue | boolean)[]
    ): Promise<void> {
        let outDepth: ZBuffer | null;
        let depthMode: DepthBufferMode;
        let rendererConfiguration: RendererConfiguration;
        let sceneDescriptor: WorkerTransferValue;
        let reportProgress: boolean;

        if (args.length === 5) {
            outDepth = args[0] as ZBuffer | null;
            depthMode = args[1] as DepthBufferMode;
            rendererConfiguration = args[2] as RendererConfiguration;
            sceneDescriptor = args[3] as WorkerTransferValue;
            reportProgress = args[4] as boolean;
            if (outDepth === null) {
                depthMode = DepthBufferMode.NONE;
            }
            if (
                depthMode !== DepthBufferMode.NONE &&
                outDepth !== null &&
                (outDepth.getXSize() !== resultingImage.getXSize() || outDepth.getYSize() !== resultingImage.getYSize())
            ) {
                throw new IllegalArgumentException("Depth buffer size must match the image size");
            }
        } else {
            rendererConfiguration = args[0] as RendererConfiguration;
            sceneDescriptor = args[1] as WorkerTransferValue;
            reportProgress = args[2] as boolean;
            depthMode = this.depthBufferMode;
            outDepth = null;
            if (depthMode !== DepthBufferMode.NONE && resultingImage.getXSize() > 0 && resultingImage.getYSize() > 0) {
                if (
                    this.depthBuffer === null ||
                    this.depthBuffer.getXSize() !== resultingImage.getXSize() ||
                    this.depthBuffer.getYSize() !== resultingImage.getYSize()
                ) {
                    this.depthBuffer = new ZBuffer(resultingImage.getXSize(), resultingImage.getYSize());
                    if (this.isSharedMemoryUsed()) {
                        // The workers write it in place
                        this.depthBuffer.setArrayAllocator(
                            ParallelRaytracer.sharedAllocator(this.depthBuffer.getZBuffer().byteLength),
                        );
                    }
                }
                outDepth = this.depthBuffer;
            }
        }
        await this.executeWithDepth(
            resultingImage,
            depthMode === DepthBufferMode.NONE ? null : outDepth,
            depthMode,
            rendererConfiguration,
            sceneDescriptor,
            reportProgress,
        );
    }

    private async executeWithDepth(
        resultingImage: RGBImageUncompressed,
        outDepth: ZBuffer | null,
        depthMode: DepthBufferMode,
        rendererConfiguration: RendererConfiguration,
        sceneDescriptor: WorkerTransferValue,
        reportProgress: boolean,
    ): Promise<void> {
        if (resultingImage.getXSize() <= 0 || resultingImage.getYSize() <= 0) {
            return;
        }
        const tileGenerator: RasterTileGenerator = new RasterTileGenerator(
            RasterTileGenerationStrategy.LINEAR,
            resultingImage,
            resultingImage.getXSize(),
            resultingImage.getYSize(),
            this.numberOfThreads * ParallelRaytracer.BANDS_PER_THREAD,
        );
        const generatedTiles: ArrayList<RasterTileArea> = tileGenerator.getTiles();
        const pendingTiles: ConcurrentLinkedQueue<RasterTileArea> = new ConcurrentLinkedQueue<RasterTileArea>(
            generatedTiles,
        );

        let producer: ParallelProgressMonitorProducer | null = null;
        let consumerThread: Promise<void> | null = null;
        // Another descriptor, or another size (the camera is exported for it)
        if (
            this.versionXSize < 0 ||
            sceneDescriptor !== this.versionDescriptor ||
            resultingImage.getXSize() !== this.versionXSize ||
            resultingImage.getYSize() !== this.versionYSize
        ) {
            this.sceneVersion++;
            this.versionDescriptor = sceneDescriptor;
            this.versionXSize = resultingImage.getXSize();
            this.versionYSize = resultingImage.getYSize();
        }

        if (reportProgress) {
            platformPrintln("Starting parallel raytracing with " + this.numberOfThreads + " threads.");
            const progressEvents: ConcurrentLinkedQueue<ParallelProgressMonitorEvent> =
                new ConcurrentLinkedQueue<ParallelProgressMonitorEvent>();
            producer = new ParallelProgressMonitorProducer(progressEvents);
            producer.init(ParallelRaytracer.calculateTotalProgressElements(generatedTiles));
            consumerThread = new ParallelProgressMonitorConsumer(progressEvents).run();
        }

        this.rayStatistics.clear();
        const workerRayStatistics: RenderRayStatistics[] = [];
        for (let i = 0; i < this.numberOfThreads; i++) {
            workerRayStatistics.push(new RenderRayStatistics());
        }

        try {
            if (this.isSharedMemoryUsed()) {
                await this.renderInSharedMemory(
                    generatedTiles,
                    resultingImage,
                    outDepth,
                    outDepth === null ? DepthBufferMode.NONE : depthMode,
                    rendererConfiguration,
                    sceneDescriptor,
                    producer,
                    workerRayStatistics,
                );
                return;
            }
            await Promise.all(
                this.getWorkers().map((worker, index) =>
                    this.drainTiles(
                        worker,
                        index,
                        pendingTiles,
                        resultingImage,
                        outDepth,
                        outDepth === null ? DepthBufferMode.NONE : depthMode,
                        rendererConfiguration,
                        sceneDescriptor,
                        producer,
                        workerRayStatistics[index]!,
                    ),
                ),
            );
            if (!pendingTiles.isEmpty()) {
                throw new IllegalStateException("Parallel raytracing finished with pending tiles");
            }
        } finally {
            for (let i = 0; i < this.numberOfThreads; i++) {
                this.rayStatistics.add(workerRayStatistics[i]!);
            }
            if (producer !== null && consumerThread !== null) {
                producer.finish();
                await consumerThread;
            }
        }
    }

    /** Stops the workers. The next `execute` creates them again. */
    public dispose(): void {
        if (this.workers !== null) {
            for (const worker of this.workers) {
                worker.terminate();
            }
            this.workers = null;
            this.workerSceneVersions = [];
            this.workerOutputVersions = [];
        }
    }

    /** A region that holds just one array of the given size */
    private static sharedAllocator(byteLength: number): SharedArrayAllocator {
        return new SharedArrayAllocator(new SharedRegion(Math.max(SharedRegion.ALIGNMENT, byteLength)));
    }

    private static isShared(view: ArrayBufferView): boolean {
        return typeof SharedArrayBuffer !== "undefined" && view.buffer instanceof SharedArrayBuffer;
    }

    /** @return the caller's image if it is in shared memory, or the shared one of this raytracer */
    private sharedImageFor(resultingImage: RGBImageUncompressed): RGBImageUncompressed {
        if (ParallelRaytracer.isShared(resultingImage.getRawImageDirectBuffer())) {
            return resultingImage;
        }
        const xSize: number = resultingImage.getXSize();
        const ySize: number = resultingImage.getYSize();
        if (
            this.sharedImage === null ||
            this.sharedImage.getXSize() !== xSize ||
            this.sharedImage.getYSize() !== ySize
        ) {
            const image: RGBImageUncompressed = new RGBImageUncompressed();
            image.setArrayAllocator(ParallelRaytracer.sharedAllocator(xSize * ySize * 3));
            image.initNoFill(xSize, ySize);
            this.sharedImage = image;
        }
        return this.sharedImage;
    }

    /** @return the caller's depth buffer if it is in shared memory, or the shared one of this raytracer */
    private sharedDepthFor(outDepth: ZBuffer): ZBuffer {
        if (ParallelRaytracer.isShared(outDepth.getZBuffer())) {
            return outDepth;
        }
        if (
            this.sharedDepth === null ||
            this.sharedDepth.getXSize() !== outDepth.getXSize() ||
            this.sharedDepth.getYSize() !== outDepth.getYSize()
        ) {
            const depth: ZBuffer = new ZBuffer(outDepth.getXSize(), outDepth.getYSize());
            depth.setArrayAllocator(ParallelRaytracer.sharedAllocator(depth.getZBuffer().byteLength));
            this.sharedDepth = depth;
        }
        return this.sharedDepth;
    }

    /**
    Shared memory mode (main step 6 of the shared memory plan of RenderPark):
    one request per worker, which takes bands from the shared counter of
    `bandControl` and writes them in place; the owner reads the rows done
    to report progress.
    */
    private async renderInSharedMemory(
        generatedTiles: ArrayList<RasterTileArea>,
        resultingImage: RGBImageUncompressed,
        outDepth: ZBuffer | null,
        depthMode: DepthBufferMode,
        rendererConfiguration: RendererConfiguration,
        sceneDescriptor: WorkerTransferValue,
        progressReporter: ParallelProgressMonitorProducer | null,
        workerRayStatistics: RenderRayStatistics[],
    ): Promise<void> {
        const image: RGBImageUncompressed = this.sharedImageFor(resultingImage);
        const depth: ZBuffer | null = outDepth === null ? null : this.sharedDepthFor(outDepth);
        if (
            image.getRawImageDirectBuffer() !== this.sharedOutputImage ||
            depth?.getZBuffer() !== this.sharedOutputDepth
        ) {
            this.sharedOutputDescriptor = encodeParallelRaytracerSharedOutput({ image, depth });
            this.sharedOutputImage = image.getRawImageDirectBuffer();
            this.sharedOutputDepth = depth === null ? null : depth.getZBuffer();
            this.sharedOutputVersion++;
        }
        const numberOfBands: number = generatedTiles.size();
        const bands: Int32Array = new Int32Array(numberOfBands * PARALLEL_RAYTRACER_BAND_FIELDS);
        for (let i = 0; i < numberOfBands; i++) {
            const tile: RasterTileArea = generatedTiles.get(i);
            bands.set(
                [tile.getStartX(), tile.getStartY(), tile.getWidth(), tile.getHeight()],
                i * PARALLEL_RAYTRACER_BAND_FIELDS,
            );
        }
        const bandControl: Int32Array = SharedMemorySupport.newWords(ParallelRaytracerBandControl.WORDS);
        let finished = false;
        const progress: Promise<void> | null =
            progressReporter === null
                ? null
                : ParallelRaytracer.reportSharedProgress(bandControl, progressReporter, () => finished);

        let renderedBands = 0;
        try {
            const workers = this.getWorkers();
            const results: ParallelRaytracerTileResult[] = await Promise.all(
                workers.map(async (worker, index): Promise<ParallelRaytracerTileResult> => {
                    const sendScene: boolean = this.workerSceneVersions[index] !== this.sceneVersion;
                    const sendOutput: boolean = this.workerOutputVersions[index] !== this.sharedOutputVersion;
                    const result: ParallelRaytracerTileResult = await worker.execute({
                        ...this.requestFields(resultingImage, rendererConfiguration, depthMode, progressReporter),
                        sceneDescriptor: sendScene ? sceneDescriptor : null,
                        startX: 0,
                        startY: 0,
                        width: 0,
                        height: 0,
                        sharedOutput: sendOutput ? this.sharedOutputDescriptor : null,
                        sharedOutputVersion: this.sharedOutputVersion,
                        bands: bands,
                        bandControl: bandControl,
                    });
                    this.workerSceneVersions[index] = this.sceneVersion;
                    this.workerOutputVersions[index] = this.sharedOutputVersion;
                    ParallelRaytracer.addStatistics(result);
                    workerRayStatistics[index]!.addCounters(result.rayStatistics);
                    return result;
                }),
            );
            for (const result of results) {
                renderedBands += result.bandsRendered;
            }
        } finally {
            finished = true;
            Atomics.notify(bandControl, ParallelRaytracerBandControl.ROWS_DONE);
            if (progress !== null) {
                await progress;
            }
        }
        if (renderedBands !== numberOfBands) {
            throw new IllegalStateException(
                "Parallel raytracing finished with " + (numberOfBands - renderedBands) + " pending tiles",
            );
        }
        if (image !== resultingImage) {
            resultingImage.getRawImageDirectBuffer().set(image.getRawImageDirectBuffer());
        }
        if (outDepth !== null && depth !== null && depth !== outDepth) {
            outDepth.getZBuffer().set(depth.getZBuffer());
        }
    }

    /**
    Reports the rows the workers count in `bandControl` until `isFinished`
    (and every counted row is reported).
    */
    private static async reportSharedProgress(
        bandControl: Int32Array,
        progressReporter: ParallelProgressMonitorProducer,
        isFinished: () => boolean,
    ): Promise<void> {
        let reported = 0;
        for (;;) {
            const finished: boolean = isFinished();
            const done: number = Atomics.load(bandControl, ParallelRaytracerBandControl.ROWS_DONE);
            for (; reported < done; reported++) {
                progressReporter.update(0, 0, 0);
            }
            if (finished) {
                return;
            }
            await ParallelRaytracer.waitForChange(bandControl, ParallelRaytracerBandControl.ROWS_DONE, done);
        }
    }

    /** Resolves when the word no longer holds the value, or after a short time */
    private static waitForChange(words: Int32Array, index: number, value: number): Promise<void> {
        const waitAsync = (
            Atomics as unknown as {
                waitAsync?: (
                    array: Int32Array,
                    index: number,
                    value: number,
                    timeout: number,
                ) => { async: boolean; value: Promise<string> | string };
            }
        ).waitAsync;
        if (typeof waitAsync === "function") {
            const wait = waitAsync(words, index, value, ParallelRaytracer.PROGRESS_POLL_MILLISECONDS);
            return wait.async ? (wait.value as Promise<string>).then(() => undefined) : Promise.resolve();
        }
        return new Promise<void>((resolve) => setTimeout(resolve, ParallelRaytracer.PROGRESS_POLL_MILLISECONDS));
    }

    /** The fields of a request that do not depend on the band nor on the mode */
    private requestFields(
        resultingImage: RGBImageUncompressed,
        rendererConfiguration: RendererConfiguration,
        depthMode: DepthBufferMode,
        progressReporter: ParallelProgressMonitorProducer | null,
    ) {
        return {
            sceneVersion: this.sceneVersion,
            reportProgress: progressReporter !== null,
            xSize: resultingImage.getXSize(),
            ySize: resultingImage.getYSize(),
            shadingType: rendererConfiguration.getShadingType(),
            texture: rendererConfiguration.isTextureSet(),
            bumpMap: rendererConfiguration.isBumpMapSet(),
            meshAccelerationMethod: rendererConfiguration.getMeshAccelerationMethod(),
            indirectIlluminationModels: rendererConfiguration.getIndirectIlluminationModels(),
            depthMode: depthMode,
            openGlDepthRangeNear: this.openGlDepthRangeNear,
            openGlDepthRangeFar: this.openGlDepthRangeFar,
            statistics: RaytraceStatistics.isEnabled(),
        };
    }

    /** Adds what a worker of another realm counted to the statistics here */
    private static addStatistics(result: ParallelRaytracerTileResult): void {
        if (result.statistics !== null && result.statisticsRealm !== RaytraceStatistics.getRealmId()) {
            RaytraceStatistics.addTotals(result.statistics);
        }
    }

    private static calculateTotalProgressElements(generatedTiles: ArrayList<RasterTileArea>): bigint {
        let totalElements = 0n;

        for (let i = 0; i < generatedTiles.size(); i++) {
            totalElements += BigInt(generatedTiles.get(i).getHeight());
        }
        return totalElements;
    }

    /**
    Counterpart of Java's `TileWorker.call()`: keep taking bands off the shared
    queue until it runs dry. The polling happens here rather than inside the
    worker because the queue lives in this heap.
    */
    private async drainTiles(
        worker: WorkerExecutor<ParallelRaytracerTileRequest, ParallelRaytracerTileResult>,
        workerIndex: number,
        pendingTiles: ConcurrentLinkedQueue<RasterTileArea>,
        resultingImage: RGBImageUncompressed,
        outDepth: ZBuffer | null,
        depthMode: DepthBufferMode,
        rendererConfiguration: RendererConfiguration,
        sceneDescriptor: WorkerTransferValue,
        progressReporter: ParallelProgressMonitorProducer | null,
        rayStatistics: RenderRayStatistics,
    ): Promise<void> {
        let tile: RasterTileArea | undefined;
        // The worker keeps the scene of a version after its first band
        let sceneSent: boolean = this.workerSceneVersions[workerIndex] === this.sceneVersion;

        while ((tile = pendingTiles.poll()) !== undefined) {
            if (tile.getStartX() !== 0 || tile.getWidth() !== resultingImage.getXSize()) {
                throw new IllegalStateException(
                    "The worker band transfer only supports full-width tiles, which is what " +
                        "RasterTileGenerationStrategy.LINEAR produces",
                );
            }
            const result: ParallelRaytracerTileResult = await worker.execute(
                {
                    ...this.requestFields(resultingImage, rendererConfiguration, depthMode, progressReporter),
                    sceneDescriptor: sceneSent ? null : sceneDescriptor,
                    startX: tile.getStartX(),
                    startY: tile.getStartY(),
                    width: tile.getWidth(),
                    height: tile.getHeight(),
                    sharedOutput: null,
                    sharedOutputVersion: 0,
                    bands: null,
                    bandControl: null,
                },
                progressReporter === null ? undefined : { onNotice: () => progressReporter.update(0, 0, 0) },
            );
            sceneSent = true;
            this.workerSceneVersions[workerIndex] = this.sceneVersion;
            ParallelRaytracer.addStatistics(result);
            rayStatistics.addCounters(result.rayStatistics);
            ParallelRaytracer.spliceBand(resultingImage, result);
            if (outDepth !== null && result.depth !== null) {
                outDepth.getZBuffer().set(result.depth, result.startY * outDepth.getXSize());
            }
        }
    }

    /** Copies a rendered band back into the shared result image. */
    private static spliceBand(resultingImage: RGBImageUncompressed, result: ParallelRaytracerTileResult): void {
        const ySize: number = resultingImage.getYSize();
        const rowStride: number = resultingImage.getXSize() * 3;
        const raw: Uint8Array = resultingImage.getRawImageDirectBuffer();
        const start: number = (ySize - (result.startY + result.height)) * rowStride;
        raw.set(result.bytes, start);
    }
}
