// TypeScript counterpart of Java's
// `vsdk.toolkit.render.hiddenLine.ParallelHiddenLineRendererTest`: the parallel
// Appel renderer draws exactly the lines of the serial one (the same lines, in
// the same order, with the same bits, and the same diagnostics), whatever the
// number of workers, the size of the blocks and the order in which the
// workers take them, and keeps working through failures, cancellations,
// concurrent calls and the disposal of its workers.
//
// The workers are `node:worker_threads` running the compiled
// `ParallelHiddenLineWorker` of `@vitral/fs` (`npm run build` first, as
// `npm run verify` does): they can not use the aliases of this test runner.
// Differences with Java, forced by the platform:
//   - The failing solid of Java's failure case can not travel to a worker
//     (a worker rebuilds plain solids from their descriptors), so the failure
//     is injected by a worker module that fails the blocks past an edge of
//     the first call of a renderer (its first frame).
//   - Java interrupts the caller's thread; here the call is aborted with an
//     `AbortSignal`.
//   - Java's concurrent requests are threads; here they are concurrent
//     promises (the calls of one renderer run one after the other).
import { existsSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { describe, expect, it } from "vitest";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { ArrayList } from "java/util/ArrayList.js";
import type { WorkerExecutor } from "@vitral/base/java/concurrent/WorkerProtocol";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { SimpleTestGeometryLibrary } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { StepReader } from "vsdk/toolkit/io/geometry/stepCad/reader/StepReader.js";
import { Calligraphic2DBuffer } from "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.js";
import { Calligraphic3DBuffer } from "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.js";
import { HiddenLineRenderer } from "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.js";
import {
    ParallelHiddenLineRenderer,
    type ParallelHiddenLineRequest,
    type ParallelHiddenLineResult,
    type ParallelHiddenLineWorkerFactory,
} from "vsdk/toolkit/render/hiddenLine/ParallelHiddenLineRenderer.js";
import { NodeWorkerExecutor } from "../../../../../main/java/concurrent/NodeWorkerExecutor.js";
import { File } from "../../../../../main/java/io/File.js";
import { FileInputStream } from "../../../../../main/java/io/FileInputStream.js";
import { VITRAL_REPOSITORY_ROOT } from "../../ReaderTestPaths.js";

const baseDist: URL = new URL("../../../../../../../base/dist/", import.meta.url);

const fsDist: URL = new URL("../../../../../../dist/", import.meta.url);

/** Worker entry module of `@vitral/fs` */
const workerModule: URL = new URL("vsdk/toolkit/render/hiddenLine/ParallelHiddenLineWorker.js", fsDist);

/** A worker whose blocks of the first call fail past the 40th edge */
const failingWorkerModule: URL = new URL(
    "data:text/javascript," +
        encodeURIComponent(`
import { installNodeWorkerRuntime } from "${new URL("java/concurrent/NodeWorkerRuntime.js", fsDist).href}";
import { ParallelHiddenLineBlockRenderer } from "${new URL("vsdk/toolkit/render/hiddenLine/ParallelHiddenLineBlockRenderer.js", baseDist).href}";
const renderer = new ParallelHiddenLineBlockRenderer();
installNodeWorkerRuntime((request) => {
    if (request.frameVersion === 1 && request.freeLines === null && request.endEdge > 40) {
        throw new Error("Injected failure");
    }
    return renderer.renderBlock(request);
});
`),
);

const BUILT: boolean = existsSync(fileURLToPath(workerModule));

const NODE_WORKERS: ParallelHiddenLineWorkerFactory = (): WorkerExecutor<
    ParallelHiddenLineRequest,
    ParallelHiddenLineResult
> => new NodeWorkerExecutor<ParallelHiddenLineRequest, ParallelHiddenLineResult>(workerModule);

const FAILING_WORKERS: ParallelHiddenLineWorkerFactory = (): WorkerExecutor<
    ParallelHiddenLineRequest,
    ParallelHiddenLineResult
> => new NodeWorkerExecutor<ParallelHiddenLineRequest, ParallelHiddenLineResult>(failingWorkerModule);

// threads (0: one per processor), edges per block, scheduling seed
const CONFIGURATIONS: number[][] = [
    [1, 0, 0],
    [2, 1, 0],
    [4, 7, 99],
    [0, 0, 0],
    [0, 3, 12345],
];

const TIMEOUT = 600_000;

describe.skipIf(!BUILT)("ParallelHiddenLineRendererTest", () => {
    it(
        "given_rotatedKurlanderBowl_when_renderingInParallel_then_linesAreTheSerialOnes",
        async () => {
            // 1. Arrange
            const bowl: PolyhedralBoundedSolid = readKurlanderBowl();
            const rotations: number[][] = [
                [0, 0, 0],
                [45, 30, 10],
            ];

            for (const angles of rotations) {
                const scene: SimpleBody[] = [
                    createBody(bowl, rotation(angles[0]!, angles[1]!, angles[2]!), new Vector3Dd(), null),
                ];
                const expected: Calligraphic2DBuffer[] = newLineSets();
                HiddenLineRenderer.executeAppelAlgorithm(
                    scene,
                    createFeaturedCamera(),
                    expected[0]!,
                    expected[1]!,
                    expected[2]!,
                );

                for (const configuration of CONFIGURATIONS) {
                    const renderer: ParallelHiddenLineRenderer = createRenderer(configuration);
                    const lines: Calligraphic2DBuffer[] = newLineSets();

                    // Action
                    await renderer.executeAppelAlgorithm(
                        scene,
                        createFeaturedCamera(),
                        lines[0]!,
                        lines[1]!,
                        lines[2]!,
                    );
                    renderer.dispose();

                    // Assert
                    assertSameLineSets(
                        "bowl " + angles.join(" ") + ", configuration " + configuration.join(" "),
                        expected,
                        lines,
                    );
                }
            }
        },
        TIMEOUT,
    );

    it(
        "given_bodiesSharingGeometry_when_renderingInParallel_then_linesFreeLinesAndDiagnosticsAreTheSerialOnes",
        async () => {
            // 1. Arrange
            const scene: SimpleBody[] = createOccludingBodies();
            const cameras: Camera[] = [createFarCamera(false), createFarCamera(true)];
            const freeLines: ArrayList<Calligraphic3DBuffer> = createGrid();

            for (const camera of cameras) {
                const expected: Calligraphic2DBuffer[] = newLineSets();
                const expectedFreeVisible: ArrayList<Calligraphic2DBuffer> = newFreeLineSets(2);
                const expectedFreeHidden: ArrayList<Calligraphic2DBuffer> = newFreeLineSets(2);
                HiddenLineRenderer.executeAppelAlgorithm(
                    scene,
                    camera,
                    expected[0]!,
                    expected[1]!,
                    expected[2]!,
                    freeLines,
                    expectedFreeVisible,
                    expectedFreeHidden,
                );
                const expectedDump: HiddenLineRenderer.AppelAlgorithmDump =
                    HiddenLineRenderer.executeAppelAlgorithmWithDiagnostics(
                        scene,
                        camera,
                        new Calligraphic2DBuffer(),
                        new Calligraphic2DBuffer(),
                        new Calligraphic2DBuffer(),
                    );

                for (const configuration of CONFIGURATIONS) {
                    const renderer: ParallelHiddenLineRenderer = createRenderer(configuration);
                    const lines: Calligraphic2DBuffer[] = newLineSets();
                    const freeVisible: ArrayList<Calligraphic2DBuffer> = newFreeLineSets(2);
                    const freeHidden: ArrayList<Calligraphic2DBuffer> = newFreeLineSets(2);

                    // Action
                    await renderer.executeAppelAlgorithm(
                        scene,
                        camera,
                        lines[0]!,
                        lines[1]!,
                        lines[2]!,
                        freeLines,
                        freeVisible,
                        freeHidden,
                    );
                    const dump: HiddenLineRenderer.AppelAlgorithmDump =
                        await renderer.executeAppelAlgorithmWithDiagnostics(
                            scene,
                            camera,
                            new Calligraphic2DBuffer(),
                            new Calligraphic2DBuffer(),
                            new Calligraphic2DBuffer(),
                        );
                    renderer.dispose();

                    // Assert
                    const what: string = "configuration " + configuration.join(" ");
                    assertSameLineSets(what, expected, lines);
                    for (let i = 0; i < 2; i++) {
                        assertSameLines(
                            what + ", visible free lines " + i,
                            expectedFreeVisible.get(i),
                            freeVisible.get(i),
                        );
                        assertSameLines(
                            what + ", hidden free lines " + i,
                            expectedFreeHidden.get(i),
                            freeHidden.get(i),
                        );
                    }
                    assertSameDump(what, expectedDump, dump);
                }
            }
        },
        TIMEOUT,
    );

    it(
        "given_oneLargeSolid_when_renderingInParallel_then_itsEdgesAreDividedInBlocks",
        async () => {
            // 1. Arrange
            const sphere: PolyhedralBoundedSolid = new Sphere(1.0).exportToPolyhedralBoundedSolid(64, 32);
            const scene: SimpleBody[] = [
                createBody(sphere, rotation(15, 20, 0), new Vector3Dd(), new Vector3Dd(1.0, 0.8, 1.2)),
            ];
            const expected: Calligraphic2DBuffer[] = newLineSets();
            HiddenLineRenderer.executeAppelAlgorithm(
                scene,
                createFarCamera(false),
                expected[0]!,
                expected[1]!,
                expected[2]!,
            );
            const renderer = new ParallelHiddenLineRenderer(NODE_WORKERS, 4);
            const lines: Calligraphic2DBuffer[] = newLineSets();

            // Action
            await renderer.executeAppelAlgorithm(scene, createFarCamera(false), lines[0]!, lines[1]!, lines[2]!);
            renderer.dispose();

            // Assert
            assertSameLineSets("sphere", expected, lines);
            expect(renderer.getLastTimings().getNumberOfBlocks()).toBeGreaterThan(1);
            expect(renderer.getLastTimings().getNumberOfWorkers()).toBe(4);
            expect(renderer.getLastTimings().getNumberOfEdges()).toBe(sphere.getEdgesList().size());
        },
        TIMEOUT,
    );

    it("given_emptySceneAndFilledBuffers_when_renderingInParallel_then_buffersKeepTheirLines", async () => {
        // 1. Arrange
        const renderer = new ParallelHiddenLineRenderer(NODE_WORKERS, 2);
        const lines: Calligraphic2DBuffer[] = newLineSets();
        lines[0]!.add2DLine(0.5, 0.25, -0.5, -0.25);

        // Action
        await renderer.executeAppelAlgorithm(
            new ArrayList<SimpleBody>(),
            createFeaturedCamera(),
            lines[0]!,
            lines[1]!,
            lines[2]!,
        );
        renderer.dispose();

        // Assert
        expect(lines[0]!.getNumLines()).toBe(1);
        expect(lines[1]!.getNumLines()).toBe(0);
        expect(lines[2]!.getNumLines()).toBe(0);
        expect(renderer.getLastTimings().getNumberOfEdges()).toBe(0);
    });

    it(
        "given_bodyWithoutBoundaryRepresentation_when_renderingInParallel_then_itIsProcessedOnTheCallerThread",
        async () => {
            // 1. Arrange
            const box = new SimpleBody();
            box.setGeometry(new Box(new Vector3Dd(0.6, 0.4, 0.3)));
            box.setPosition(new Vector3Dd(0.2, 0.1, 0.0));
            box.setRotation(rotation(20, 0, 0));
            box.setRotationInverse(rotation(20, 0, 0).inverse());
            const scene: SimpleBody[] = [
                box,
                createBody(
                    SimpleTestGeometryLibrary.createTestObjectAPPE1967_1(),
                    new Matrix4x4d(),
                    new Vector3Dd(-0.5, 0.3, -0.2),
                    null,
                ),
            ];
            const expected: Calligraphic2DBuffer[] = newLineSets();
            HiddenLineRenderer.executeAppelAlgorithm(
                scene,
                createFarCamera(false),
                expected[0]!,
                expected[1]!,
                expected[2]!,
            );
            const renderer = new ParallelHiddenLineRenderer(NODE_WORKERS, 4);
            renderer.setEdgesPerBlock(1);
            const lines: Calligraphic2DBuffer[] = newLineSets();

            // Action
            await renderer.executeAppelAlgorithm(scene, createFarCamera(false), lines[0]!, lines[1]!, lines[2]!);
            renderer.dispose();

            // Assert
            assertSameLineSets("mixed geometry", expected, lines);
            expect(renderer.getLastTimings().getNumberOfBlocks()).toBe(0);
        },
        TIMEOUT,
    );

    it(
        "given_repeatedFramesAndDisposal_when_renderingAgain_then_linesStayTheSameAndCachesAreReleased",
        async () => {
            // 1. Arrange
            const scene: SimpleBody[] = createOccludingBodies();
            const expected: Calligraphic2DBuffer[] = newLineSets();
            HiddenLineRenderer.executeAppelAlgorithm(
                scene,
                createFarCamera(false),
                expected[0]!,
                expected[1]!,
                expected[2]!,
            );
            const renderer = new ParallelHiddenLineRenderer(NODE_WORKERS, 3);
            renderer.setEdgesPerBlock(4);

            for (let frame = 0; frame < 4; frame++) {
                const lines: Calligraphic2DBuffer[] = newLineSets();

                // Action
                await renderer.executeAppelAlgorithm(scene, createFarCamera(false), lines[0]!, lines[1]!, lines[2]!);
                if (frame === 1) {
                    renderer.dispose();
                }

                // Assert
                assertSameLineSets("frame " + frame, expected, lines);
                assertNoSolidIsQueried(scene);
            }
            renderer.dispose();
        },
        TIMEOUT,
    );

    it(
        "given_concurrentRequestsSharingASolid_when_rendering_then_eachOneGetsTheSerialLines",
        async () => {
            // 1. Arrange
            const scene: SimpleBody[] = createOccludingBodies();
            const expected: Calligraphic2DBuffer[] = newLineSets();
            HiddenLineRenderer.executeAppelAlgorithm(
                scene,
                createFarCamera(false),
                expected[0]!,
                expected[1]!,
                expected[2]!,
            );
            const renderer = new ParallelHiddenLineRenderer(NODE_WORKERS, 4);
            renderer.setEdgesPerBlock(2);
            const numberOfRequests = 6;
            const lines: Calligraphic2DBuffer[][] = [];
            const requests: Promise<void>[] = [];

            // Action
            for (let i = 0; i < numberOfRequests; i++) {
                const request: number = i;
                lines.push(newLineSets());
                requests.push(
                    (async (): Promise<void> => {
                        for (let repetition = 0; repetition < 3; repetition++) {
                            const own: Calligraphic2DBuffer[] = newLineSets();
                            if (request % 3 === 0) {
                                // Serial requests share the solids too
                                HiddenLineRenderer.executeAppelAlgorithm(
                                    scene,
                                    createFarCamera(false),
                                    own[0]!,
                                    own[1]!,
                                    own[2]!,
                                );
                            } else {
                                await renderer.executeAppelAlgorithm(
                                    scene,
                                    createFarCamera(false),
                                    own[0]!,
                                    own[1]!,
                                    own[2]!,
                                );
                            }
                            lines[request] = own;
                        }
                    })(),
                );
            }
            const outcomes = await Promise.allSettled(requests);
            renderer.dispose();

            // Assert
            expect(outcomes.filter((outcome) => outcome.status === "rejected")).toEqual([]);
            for (let i = 0; i < numberOfRequests; i++) {
                assertSameLineSets("request " + i, expected, lines[i]!);
            }
            assertNoSolidIsQueried(scene);
        },
        TIMEOUT,
    );

    it(
        "given_failingBlock_when_renderingInParallel_then_callFailsWithoutPartialLinesAndReleasesCaches",
        async () => {
            // 1. Arrange
            const scene: SimpleBody[] = createOccludingBodies();
            const renderer = new ParallelHiddenLineRenderer(FAILING_WORKERS, 4);
            renderer.setEdgesPerBlock(2);
            const lines: Calligraphic2DBuffer[] = newLineSets();
            lines[1]!.add2DLine(0.1, 0.2, 0.3, 0.4);

            // Action and assert
            await expect(
                renderer.executeAppelAlgorithm(scene, createFarCamera(false), lines[0]!, lines[1]!, lines[2]!),
            ).rejects.toBeInstanceOf(IllegalStateException);
            expect(lines[0]!.getNumLines()).toBe(0);
            expect(lines[1]!.getNumLines()).toBe(1);
            expect(lines[2]!.getNumLines()).toBe(0);
            assertNoSolidIsQueried(scene);

            // The renderer keeps working after the failure
            const healthy: SimpleBody[] = createOccludingBodies();
            const expected: Calligraphic2DBuffer[] = newLineSets();
            HiddenLineRenderer.executeAppelAlgorithm(
                healthy,
                createFarCamera(false),
                expected[0]!,
                expected[1]!,
                expected[2]!,
            );
            const after: Calligraphic2DBuffer[] = newLineSets();
            await renderer.executeAppelAlgorithm(healthy, createFarCamera(false), after[0]!, after[1]!, after[2]!);
            renderer.dispose();
            assertSameLineSets("after a failure", expected, after);
        },
        TIMEOUT,
    );

    it(
        "given_abortedCaller_when_renderingInParallel_then_callFailsAfterTheWorkersAndKeepsTheBuffers",
        async () => {
            // 1. Arrange
            const scene: SimpleBody[] = createOccludingBodies();
            const renderer = new ParallelHiddenLineRenderer(NODE_WORKERS, 4);
            renderer.setEdgesPerBlock(2);
            const lines: Calligraphic2DBuffer[] = newLineSets();
            const controller = new AbortController();

            // Action
            const call: Promise<void> = renderer.executeAppelAlgorithm(
                scene,
                createFarCamera(false),
                lines[0]!,
                lines[1]!,
                lines[2]!,
                controller.signal,
            );
            controller.abort();

            // Assert
            await expect(call).rejects.toBeInstanceOf(IllegalStateException);
            renderer.dispose();
            expect(lines[0]!.getNumLines()).toBe(0);
            expect(lines[1]!.getNumLines()).toBe(0);
            expect(lines[2]!.getNumLines()).toBe(0);
            assertNoSolidIsQueried(scene);
        },
        TIMEOUT,
    );

    it(
        "given_disposalDuringARendering_when_itEnds_then_itIsCompleteOrFailedAndCachesAreReleased",
        async () => {
            // 1. Arrange
            const sphere: PolyhedralBoundedSolid = new Sphere(1.0).exportToPolyhedralBoundedSolid(48, 24);
            const scene: SimpleBody[] = [createBody(sphere, rotation(15, 20, 0), new Vector3Dd(), null)];
            const expected: Calligraphic2DBuffer[] = newLineSets();
            HiddenLineRenderer.executeAppelAlgorithm(
                scene,
                createFarCamera(false),
                expected[0]!,
                expected[1]!,
                expected[2]!,
            );
            const renderer = new ParallelHiddenLineRenderer(NODE_WORKERS, 2);
            renderer.setEdgesPerBlock(8);
            const lines: Calligraphic2DBuffer[] = newLineSets();
            let failure: unknown = null;

            // Action
            const rendering: Promise<void> = renderer
                .executeAppelAlgorithm(scene, createFarCamera(false), lines[0]!, lines[1]!, lines[2]!)
                .catch((error: unknown) => {
                    failure = error;
                });
            await new Promise((resolve) => setTimeout(resolve, 20));
            renderer.dispose();
            await rendering;

            // Assert
            if (failure === null) {
                assertSameLineSets("completed", expected, lines);
            } else {
                expect(failure).toBeInstanceOf(IllegalStateException);
                expect(lines[0]!.getNumLines()).toBe(0);
                expect(lines[1]!.getNumLines()).toBe(0);
                expect(lines[2]!.getNumLines()).toBe(0);
            }
            assertNoSolidIsQueried(scene);
            const again: Calligraphic2DBuffer[] = newLineSets();
            await renderer.executeAppelAlgorithm(scene, createFarCamera(false), again[0]!, again[1]!, again[2]!);
            renderer.dispose();
            assertSameLineSets("after the disposal", expected, again);
        },
        TIMEOUT,
    );
});

//= Fixtures ===============================================================

function createRenderer(configuration: number[]): ParallelHiddenLineRenderer {
    const renderer: ParallelHiddenLineRenderer =
        configuration[0]! > 0
            ? new ParallelHiddenLineRenderer(NODE_WORKERS, configuration[0]!)
            : new ParallelHiddenLineRenderer(NODE_WORKERS);
    renderer.setEdgesPerBlock(configuration[1]!);
    renderer.setSchedulingSeed(configuration[2]!);
    return renderer;
}

/**
Two bodies sharing one solid, with distinct rotations, positions and a
nonuniform scale, and a third solid; they occlude each other.
*/
function createOccludingBodies(): SimpleBody[] {
    const shared: PolyhedralBoundedSolid = SimpleTestGeometryLibrary.createTestObjectMANT1986_1();
    const other: PolyhedralBoundedSolid = SimpleTestGeometryLibrary.createTestObjectAPPE1967_1();
    return [
        createBody(shared, rotation(10, 5, 0), new Vector3Dd(), null),
        createBody(shared, rotation(-35, 0, 20), new Vector3Dd(0.4, 0.6, 0.1), new Vector3Dd(0.7, 1.3, 0.5)),
        createBody(other, new Matrix4x4d(), new Vector3Dd(-0.5, 0.3, -0.2), new Vector3Dd(0.5, 0.5, 0.5)),
    ];
}

/** A grid of free lines through the bodies, and its axes */
function createGrid(): ArrayList<Calligraphic3DBuffer> {
    const grid = new Calligraphic3DBuffer();
    const axes = new Calligraphic3DBuffer();

    for (let i = 0; i <= 14; i++) {
        const c: number = -1.4 + 0.2 * i;
        const target: Calligraphic3DBuffer = i === 7 ? axes : grid;
        target.add3DLine(new Vector3Dd(c, -1.4, 0.05), new Vector3Dd(c, 1.4, 0.05));
        target.add3DLine(new Vector3Dd(-1.4, c, 0.05), new Vector3Dd(1.4, c, 0.05));
    }
    return new ArrayList<Calligraphic3DBuffer>([grid, axes]);
}

function createBody(
    solid: PolyhedralBoundedSolid,
    rotationMatrix: Matrix4x4d,
    position: Vector3Dd,
    scale: Vector3Dd | null,
): SimpleBody {
    const body = new SimpleBody();
    body.setGeometry(solid);
    body.setPosition(position);
    body.setRotation(rotationMatrix);
    body.setRotationInverse(rotationMatrix.inverse());
    if (scale !== null) {
        body.setScale(scale);
    }
    return body;
}

function toRadians(degrees: number): number {
    return (degrees * Math.PI) / 180.0;
}

/** The rotation Rz * Rx * Ry of the angles about z, x and y, in degrees. */
function rotation(z: number, x: number, y: number): Matrix4x4d {
    return new Matrix4x4d()
        .axisRotation(toRadians(z), 0, 0, 1)
        .multiply(new Matrix4x4d().axisRotation(toRadians(x), 1, 0, 0))
        .multiply(new Matrix4x4d().axisRotation(toRadians(y), 0, 1, 0));
}

function createFeaturedCamera(): Camera {
    const camera = new Camera();
    camera.setPosition(new Vector3Dd(2.0, -1.0, 2.0));
    camera.setRotation(new Matrix4x4d().eulerAnglesRotation(toRadians(135.0), toRadians(-35.0), 0.0));
    camera.updateVectors();
    return camera;
}

/**
A perspective camera, or an orthogonal one moved far back along its viewing
direction, with its planes, for the lines of sight of the quantitative
invisibility (as the scene editor does).
*/
function createFarCamera(orthogonal: boolean): Camera {
    const camera = new Camera();
    camera.setPosition(new Vector3Dd(4.0, -2.4, 3.2));
    camera.setRotation(new Matrix4x4d().eulerAnglesRotation(toRadians(149.0), toRadians(-38.0), 0.0));
    camera.updateVectors();
    if (!orthogonal) {
        return camera;
    }
    const distance = 1000.0;
    camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
    const eye = new Camera(camera);
    const front: Vector3Dd = camera.getFront().normalized();
    eye.setPosition(camera.getPosition().subtract(front.multiply(distance)));
    eye.setNearPlaneDistance(camera.getNearPlaneDistance() + distance);
    eye.setFarPlaneDistance(camera.getFarPlaneDistance() + distance);
    return eye;
}

function readKurlanderBowl(): PolyhedralBoundedSolid {
    const in_ = new FileInputStream(new File(VITRAL_REPOSITORY_ROOT + "/etc/solids/kurlanderBowl.step"));
    try {
        return StepReader.readSolid(in_);
    } finally {
        in_.close();
    }
}

function newLineSets(): Calligraphic2DBuffer[] {
    return [new Calligraphic2DBuffer(), new Calligraphic2DBuffer(), new Calligraphic2DBuffer()];
}

function newFreeLineSets(n: number): ArrayList<Calligraphic2DBuffer> {
    const sets = new ArrayList<Calligraphic2DBuffer>();
    for (let i = 0; i < n; i++) {
        sets.add(new Calligraphic2DBuffer());
    }
    return sets;
}

function assertNoSolidIsQueried(scene: SimpleBody[]): void {
    for (const body of scene) {
        const geometry = body.getGeometry();
        if (geometry instanceof PolyhedralBoundedSolid) {
            expect(HiddenLineRenderer.isQueryingSolid(geometry)).toBe(false);
        }
    }
}

function assertSameLineSets(what: string, expected: Calligraphic2DBuffer[], actual: Calligraphic2DBuffer[]): void {
    const names: string[] = ["contour", "visible", "hidden"];
    for (let i = 0; i < 3; i++) {
        assertSameLines(what + ", " + names[i] + " lines", expected[i]!, actual[i]!);
    }
}

/** Same number of lines, and the same bits in each coordinate. */
function assertSameLines(what: string, expected: Calligraphic2DBuffer, actual: Calligraphic2DBuffer): void {
    expect(actual.getNumLines(), what).toBe(expected.getNumLines());
    expect(lineBits(actual), what).toEqual(lineBits(expected));
}

/** The bits of the coordinates of the lines, in order */
function lineBits(lines: Calligraphic2DBuffer): bigint[] {
    const values = new Float64Array(4 * lines.getNumLines());
    for (let i = 0; i < lines.getNumLines(); i++) {
        const ends: [Vector3Dd, Vector3Dd] = lines.get2DLine(i);
        values[4 * i] = ends[0].x();
        values[4 * i + 1] = ends[0].y();
        values[4 * i + 2] = ends[1].x();
        values[4 * i + 3] = ends[1].y();
    }
    return Array.from(new BigInt64Array(values.buffer));
}

function vectorBits(v: Vector3Dd | null): bigint[] | null {
    return v === null ? null : Array.from(new BigInt64Array(new Float64Array([v.x(), v.y(), v.z()]).buffer));
}

function assertSameDump(
    what: string,
    expected: HiddenLineRenderer.AppelAlgorithmDump,
    actual: HiddenLineRenderer.AppelAlgorithmDump,
): void {
    expect(actual.getEdges().size(), what).toBe(expected.getEdges().size());
    for (let i = 0; i < expected.getEdges().size(); i++) {
        const e: HiddenLineRenderer.AppelEdgeDump = expected.getEdges().get(i);
        const a: HiddenLineRenderer.AppelEdgeDump = actual.getEdges().get(i);
        const edge: string = what + ", edge dump " + i;
        expect(a.getEdgeIndex(), edge).toBe(e.getEdgeIndex());
        expect(a.getEdgeTypeName(), edge).toBe(e.getEdgeTypeName());
        expect(a.getFace1Id(), edge).toBe(e.getFace1Id());
        expect(a.getFace2Id(), edge).toBe(e.getFace2Id());
        expect(vectorBits(a.getStart()), edge).toEqual(vectorBits(e.getStart()));
        expect(vectorBits(a.getEnd()), edge).toEqual(vectorBits(e.getEnd()));
        expect(a.getSegments().size(), edge).toBe(e.getSegments().size());
        for (let j = 0; j < e.getSegments().size(); j++) {
            const es: HiddenLineRenderer.AppelSegmentDump = e.getSegments().get(j);
            const as: HiddenLineRenderer.AppelSegmentDump = a.getSegments().get(j);
            expect(Object.is(as.getTStart(), es.getTStart()), edge).toBe(true);
            expect(Object.is(as.getTEnd(), es.getTEnd()), edge).toBe(true);
            expect(vectorBits(as.getMidpoint()), edge).toEqual(vectorBits(es.getMidpoint()));
            expect(as.getMidpointQuantitativeInvisibility(), edge).toBe(es.getMidpointQuantitativeInvisibility());
            expect(as.getClassification(), edge).toBe(es.getClassification());
        }
    }
}
