// Java classes
import { platformPrintln } from "@vitral/base";
import type { ArrayList } from "@vitral/base";

// Vitral classes
import { RendererConfiguration } from "@vitral/base";
import { StopWatch } from "@vitral/base";
import { VSDK } from "@vitral/base";
import { RaytraceStatistics } from "@vitral/base";
import { RenderRayStatistics } from "@vitral/base";
import { RGBImageUncompressed } from "@vitral/base";
import { RGBPixel } from "@vitral/base";
import type { Camera } from "@vitral/base";
import type { CameraSnapshot } from "@vitral/base";
import type { SimpleBody } from "@vitral/base";
import { SimpleScene } from "@vitral/base";
import type { SimpleSceneSnapshot } from "@vitral/base";
import { ProgressMonitorConsole } from "@vitral/base";
import { SimpleRaytracer } from "@vitral/base";
import { TriangleMeshAccelerationMethodUtil } from "@vitral/base";
import type { TriangleMeshAccelerationMethod } from "@vitral/base";
import { ParallelRaytracer } from "@vitral/base";
import type { ParallelRaytracerTileRequest, ParallelRaytracerTileResult } from "@vitral/base";
import { SharedMemorySupport } from "@vitral/base";
import { SharedArrayAllocator } from "@vitral/base";
import { SharedRegion } from "@vitral/base";
import { allocateSimpleSceneSnapshotIn } from "@vitral/base";
import { encodeSimpleSceneSnapshot } from "@vitral/base";
import type { WorkerTransferValue } from "@vitral/base";
import { File } from "@vitral/fs";
import { ImagePersistence } from "@vitral/fs";
import { NodeWorkerExecutor } from "@vitral/fs";
import { ReaderMitScene } from "@vitral/fs";

import { CommandLineParser } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParser";

import { ImageExporter } from "./ImageExporter.js";
import { RaytracingOfflineOptions } from "./RaytracingOfflineOptions.js";

export class RaytracerSimple {
    private static readonly SCENE_SAMPLES_PATH = "../../../../etc/geometry/mitscenes/";
    private static readonly ELAPSED_TIME_DECIMALS = 3;
    private static readonly EXIT_CODE_READ_ERROR = -1;
    private static readonly EXIT_CODE_IMAGE_ERROR = 1;
    private static readonly EXIT_CODE_REFERENCE_MISMATCH = 2;
    /** Strict mode of the scene transfer: arrays from this size must be shared */
    private static readonly SHARED_ARRAYS_FROM_BYTES = 64 * 1024;

    private readonly scene: SimpleScene;

    public constructor() {
        this.scene = new SimpleScene();
    }

    /**
    Compares `image` with the image of `referenceFileName`, pixel by pixel.
    @return true when both have the same size and the same pixels
    */
    private static matchesReference(image: RGBImageUncompressed, referenceFileName: string): boolean {
        let reference: RGBImageUncompressed | null = null;
        try {
            reference = ImagePersistence.importRGB<RGBImageUncompressed>(new File(referenceFileName));
        } catch (e) {
            console.error(
                "Error reading the reference " +
                    referenceFileName +
                    ": " +
                    (e instanceof Error ? e.message : String(e)),
            );
            process.exit(RaytracerSimple.EXIT_CODE_IMAGE_ERROR);
        }
        if (reference === null) {
            console.error("Error reading the reference " + referenceFileName);
            process.exit(RaytracerSimple.EXIT_CODE_IMAGE_ERROR);
        }
        if (reference.getXSize() !== image.getXSize() || reference.getYSize() !== image.getYSize()) {
            platformPrintln(
                "Reference " +
                    referenceFileName +
                    ": size " +
                    reference.getXSize() +
                    "x" +
                    reference.getYSize() +
                    ", the image is " +
                    image.getXSize() +
                    "x" +
                    image.getYSize(),
            );
            return false;
        }
        let differentPixels = 0;
        let maximumDifference = 0;
        const expected: RGBPixel = new RGBPixel();
        const actual: RGBPixel = new RGBPixel();
        for (let y = 0; y < image.getYSize(); y++) {
            for (let x = 0; x < image.getXSize(); x++) {
                reference.getPixelRgb(x, y, expected);
                image.getPixelRgb(x, y, actual);
                // The channels are signed bytes, read as C++'s unsigned char
                const differences: number[] = [
                    (expected.getR() & 0xff) - (actual.getR() & 0xff),
                    (expected.getG() & 0xff) - (actual.getG() & 0xff),
                    (expected.getB() & 0xff) - (actual.getB() & 0xff),
                ];
                let different = false;
                for (let i = 0; i < 3; i++) {
                    const difference: number = differences[i]! < 0 ? -differences[i]! : differences[i]!;
                    if (difference > 0) {
                        different = true;
                    }
                    if (difference > maximumDifference) {
                        maximumDifference = difference;
                    }
                }
                if (different) {
                    differentPixels++;
                }
            }
        }
        platformPrintln(
            "Reference " +
                referenceFileName +
                ": " +
                differentPixels +
                " of " +
                image.getXSize() * image.getYSize() +
                " pixels differ (maximum channel difference " +
                maximumDifference +
                ")",
        );
        return differentPixels === 0;
    }

    private static printRayStatistics(statistics: RenderRayStatistics): void {
        const counter = (value: number): string => String(value).padStart(12, " ");
        platformPrintln("Ray statistics:");
        platformPrintln("  Nearest-hit rays: " + counter(statistics.getRays()));
        platformPrintln("  Shadow rays:      " + counter(statistics.getShadowRays()));
        platformPrintln("  Reflected rays:   " + counter(statistics.getReflectedRays()));
        platformPrintln("  Refracted rays:   " + counter(statistics.getRefractedRays()));
        platformPrintln("  Transmitted rays: " + counter(statistics.getTransmittedRays()));
    }

    private optimizeRendererConfigurationForScene(rendererConfiguration: RendererConfiguration): void {
        let hasTextures = false;
        let hasNormalMaps = false;
        const bodies: ArrayList<SimpleBody> = this.scene.getSimpleBodies();

        for (let i = 0; i < bodies.size(); i++) {
            const body: SimpleBody = bodies.get(i);
            if (body.getTexture() !== null) {
                hasTextures = true;
            }
            if (body.getNormalMap() !== null) {
                hasNormalMaps = true;
            }
            if (hasTextures && hasNormalMaps) {
                break;
            }
        }

        rendererConfiguration.setTexture(hasTextures);
        rendererConfiguration.setBumpMap(hasNormalMaps);
        // The default Gouraud selection shades without normal perturbation; the
        // Phong shaders apply the same per-pixel lighting plus the bump map.
        if (hasNormalMaps) {
            rendererConfiguration.setShadingType(RendererConfiguration.SHADING_TYPE_PHONG);
        }
    }

    private async offlineExecution(
        fileName: string,
        save: boolean,
        outputFileName: string,
        parallel: boolean,
        meshAccelerationMethod: TriangleMeshAccelerationMethod,
        indirectIlluminationModels: number,
        referenceFileName: string,
    ): Promise<void> {
        let resultingImage: RGBImageUncompressed;

        //- 1. Import the scene from scene description file to RAM -----
        console.log("Loading scene from " + fileName + ": ");
        try {
            const readerMitScene: ReaderMitScene = new ReaderMitScene();
            readerMitScene.importEnvironment(fileName, this.scene);
        } catch (e) {
            console.error("Error reading " + fileName + ": " + (e instanceof Error ? e.message : String(e)));
            console.error("There are scene samples on " + RaytracerSimple.SCENE_SAMPLES_PATH);
            process.exit(RaytracerSimple.EXIT_CODE_READ_ERROR);
        }
        console.log("Scene loaded OK!");

        //- 2. Create an empty image --------------------------------------
        resultingImage = new RGBImageUncompressed();
        const activeCamera: Camera = this.scene.getActiveCamera();
        if (
            !resultingImage.initNoFill(
                Math.trunc(activeCamera.getViewportXSize()),
                Math.trunc(activeCamera.getViewportYSize()),
            )
        ) {
            console.error("Error creating image!");
            process.exit(RaytracerSimple.EXIT_CODE_IMAGE_ERROR);
        }

        //- 3. Process the image from the scene data structure -----------
        const reporter: ProgressMonitorConsole = new ProgressMonitorConsole();
        const rendererConfiguration: RendererConfiguration = new RendererConfiguration();
        this.optimizeRendererConfigurationForScene(rendererConfiguration);
        rendererConfiguration.setMeshAccelerationMethod(meshAccelerationMethod);
        rendererConfiguration.setIndirectIlluminationModels(indirectIlluminationModels);

        const visualizationEngine: SimpleRaytracer = new SimpleRaytracer();
        const cameraSnapshot: CameraSnapshot = activeCamera.exportToCameraSnapshot(
            resultingImage.getXSize(),
            resultingImage.getYSize(),
        );
        const sceneSnapshot: SimpleSceneSnapshot = this.scene.exportToSimpleSceneSnapshot(
            cameraSnapshot,
            this.scene.getActiveBackground(),
        );

        // In parallel, the workers share the scene of this thread: its bulk
        // arrays, and those of the acceleration structures built next, go to
        // shared memory, and each worker decodes the snapshot instead of
        // reading the file and building the structures again
        const sharedScene: boolean = parallel && SharedMemorySupport.isAvailable();
        if (sharedScene) {
            allocateSimpleSceneSnapshotIn(sceneSnapshot, new SharedArrayAllocator(new SharedRegion()));
        }

        // Acceleration structures are built here so their time is reported
        // apart; the raytracers find them built and do not rebuild them.
        const buildClock: StopWatch = new StopWatch();
        buildClock.start();
        SimpleRaytracer.prepareAccelerationStructures(sceneSnapshot.getSimpleBodies(), rendererConfiguration);
        buildClock.stop();
        platformPrintln(
            'Mesh acceleration "' +
                TriangleMeshAccelerationMethodUtil.name(meshAccelerationMethod) +
                '" prepared in ' +
                VSDK.formatDouble(buildClock.getElapsedRealTime(), RaytracerSimple.ELAPSED_TIME_DECIMALS) +
                " seconds.",
        );

        const clock: StopWatch = new StopWatch();
        const rayStatistics: RenderRayStatistics = new RenderRayStatistics();

        clock.start();
        if (parallel) {
            // The snapshot itself with shared memory; otherwise each worker
            // rebuilds the scene from its file (see RaytracerTileWorker)
            const sceneDescriptor: WorkerTransferValue = sharedScene
                ? RaytracerSimple.encodeSharedScene(sceneSnapshot)
                : fileName;
            const parallelRaytracer: ParallelRaytracer = new ParallelRaytracer(
                () =>
                    new NodeWorkerExecutor<ParallelRaytracerTileRequest, ParallelRaytracerTileResult>(
                        new URL("./RaytracerTileWorker.js", import.meta.url),
                    ),
            );
            await parallelRaytracer.execute(resultingImage, rendererConfiguration, sceneDescriptor, true);
            rayStatistics.add(parallelRaytracer.getRayStatistics());
            parallelRaytracer.dispose();
        } else {
            visualizationEngine.execute(resultingImage, rendererConfiguration, sceneSnapshot, reporter, null);
            rayStatistics.add(visualizationEngine.getRayStatistics());
        }
        clock.stop();

        platformPrintln(
            "Image generated in " +
                VSDK.formatDouble(clock.getElapsedRealTime(), RaytracerSimple.ELAPSED_TIME_DECIMALS) +
                " seconds.",
        );
        if (RaytraceStatistics.isEnabled()) {
            RaytraceStatistics.printSummary();
        }

        //- 4. Export resulting image to an image file --------------------
        if (save) {
            const imageExporter: ImageExporter = new ImageExporter();
            if (!imageExporter.export(outputFileName, resultingImage)) {
                console.error("Error saving output image!");
                process.exit(RaytracerSimple.EXIT_CODE_IMAGE_ERROR);
            }
        }

        RaytracerSimple.printRayStatistics(rayStatistics);

        if (referenceFileName.length > 0 && !RaytracerSimple.matchesReference(resultingImage, referenceFileName)) {
            process.exit(RaytracerSimple.EXIT_CODE_REFERENCE_MISMATCH);
        }
    }

    /**
    Encodes the snapshot for the workers, checking that its large arrays are
    shared (strict mode); if one is not, it warns and carries a copy of it
    */
    private static encodeSharedScene(sceneSnapshot: SimpleSceneSnapshot): WorkerTransferValue {
        try {
            return encodeSimpleSceneSnapshot(sceneSnapshot, RaytracerSimple.SHARED_ARRAYS_FROM_BYTES);
        } catch (e) {
            console.error("Warning: " + (e instanceof Error ? e.message : String(e)) + "; copying it to each worker");
            return encodeSimpleSceneSnapshot(sceneSnapshot);
        }
    }

    public static async main(args: string[]): Promise<void> {
        const options: RaytracingOfflineOptions = new RaytracingOfflineOptions();
        const parser: CommandLineParser = new CommandLineParser("RaytracingOfflineExample", "[options] [SCENE.ray]");
        options.configure(parser);
        const result = parser.parse(args);
        const exitCode = CommandLineParser.reportOutcome(parser, result);
        if (exitCode !== null) {
            process.exit(exitCode);
        }
        options.takeOperands(result);

        const instance: RaytracerSimple = new RaytracerSimple();
        if (options.shouldPrintStatistics()) {
            RaytraceStatistics.setEnabled(true);
        }
        await instance.offlineExecution(
            options.getSceneFile(),
            options.shouldSave(),
            options.getOutputFile(),
            options.shouldUseParallelExecutor(),
            options.getMeshAccelerationMethod(),
            options.getIndirectIlluminationModels(),
            options.getReferenceFile(),
        );
    }
}

await RaytracerSimple.main(process.argv.slice(2));
