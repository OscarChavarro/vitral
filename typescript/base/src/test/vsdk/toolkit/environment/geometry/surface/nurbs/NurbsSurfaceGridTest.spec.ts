import { afterEach, describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { StringBuilder } from "java/lang/StringBuilder.js";
import { ArrayList } from "java/util/ArrayList.js";
import { RangedArray2D } from "vsdk/toolkit/common/dataStructures/RangedArray2D.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { GeometryCalligraphicExporter } from "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryCalligraphicExporter.js";
import { Surface } from "vsdk/toolkit/environment/geometry/surface/Surface.js";
import { NurbsSurface } from "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.js";
import { NurbsSurfaceGrid } from "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurfaceGrid.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Calligraphic2DBuffer } from "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.js";
import { GeometryTessellator } from "vsdk/toolkit/render/GeometryTessellator.js";
import { HiddenLineRenderer } from "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.js";
import { NurbsRevolutionSamples } from "../../NurbsRevolutionSamples.js";
import { NurbsTestDirection } from "../../NurbsTestDirection.js";

/** A surface with its grid of the default deflections, and the solid of it. */
class Sample {
    private solid: PolyhedralBoundedSolid | null = null;
    public readonly grid: NurbsSurfaceGrid;

    public constructor(public readonly surface: NurbsSurface) {
        this.grid = new NurbsSurfaceGrid(surface);
    }

    public getSolid(): PolyhedralBoundedSolid {
        this.solid ??= this.grid.createPolyhedralBoundedSolid();
        expect(this.solid).not.toBeNull();
        return this.solid!;
    }
}

// The tests share them because they are slow to make, and do not change them
const SPHERE = new Sample(NurbsRevolutionSamples.createSphere(2));
const TORUS = new Sample(NurbsRevolutionSamples.createTorus(3, 1));
const CYLINDER = new Sample(NurbsRevolutionSamples.createOpenCylinder(1, 4));
const WAVES = new Sample(NurbsRevolutionSamples.createWaves());

function diagonalOf(surface: NurbsSurface): number {
    const box = surface.getMinMax();
    return new Vector3Dd(box[3]! - box[0]!, box[4]! - box[1]!, box[5]! - box[2]!).length();
}

/** Distance from a point to the surface, or a little more: the closest one that the method of Gauss-Newton finds. */
function distanceTo(surface: NurbsSurface, point: Vector3Dd, uStart: number, vStart: number): number {
    const uFirst = new Float64Array(1);
    const uLast = new Float64Array(1);
    const vFirst = new Float64Array(1);
    const vLast = new Float64Array(1);
    surface.computeBounds(uFirst, uLast, vFirst, vLast);
    let u = uStart;
    let v = vStart;
    let best = surface.evaluatePoint(u, v).distance(point);
    for (let step = 0; step < 6; step++) {
        const values = surface.computeUpToFirstDerivative(u, v);
        const alongU = values.getFirstDerivativeU();
        const alongV = values.getFirstDerivativeV();
        const toPoint = point.subtract(values.getPoint());
        const uu = alongU.dotProduct(alongU);
        const uv = alongU.dotProduct(alongV);
        const vv = alongV.dotProduct(alongV);
        const determinant = uu * vv - uv * uv;
        best = Math.min(best, toPoint.length());
        if (!(determinant > 1e-12 * uu * vv)) {
            break;
        }
        const uRight = alongU.dotProduct(toPoint);
        const vRight = alongV.dotProduct(toPoint);
        u = Math.min(uLast[0]!, Math.max(uFirst[0]!, u + (uRight * vv - vRight * uv) / determinant));
        v = Math.min(vLast[0]!, Math.max(vFirst[0]!, v + (vRight * uu - uRight * uv) / determinant));
    }
    return best;
}

/** Largest distance to the surface from points of the triangles of a grid. */
function deflectionOf(surface: NurbsSurface, grid: NurbsSurfaceGrid): number {
    const barycentric = [
        [1 / 3, 1 / 3, 1 / 3],
        [0.5, 0.5, 0],
        [0.5, 0, 0.5],
        [0, 0.5, 0.5],
    ] as const;
    let worst = 0;
    for (let i = 0; i + 1 < grid.getUCount(); i++) {
        for (let j = 0; j + 1 < grid.getVCount(); j++) {
            for (const [iThird, jThird] of [
                [i + 1, j],
                [i, j + 1],
            ] as const) {
                const a = grid.getPoint(i, j);
                const b = grid.getPoint(i + 1, j + 1);
                const c = grid.getPoint(iThird, jThird);
                for (const [ka, kb, kc] of barycentric) {
                    const point = a.multiply(ka).add(b.multiply(kb)).add(c.multiply(kc));
                    const u =
                        ka * grid.getUParameter(i) + kb * grid.getUParameter(i + 1) + kc * grid.getUParameter(iThird);
                    const v =
                        ka * grid.getVParameter(j) + kb * grid.getVParameter(j + 1) + kc * grid.getVParameter(jThird);
                    worst = Math.max(worst, distanceTo(surface, point, u, v));
                }
            }
        }
    }
    return worst;
}

function expectStrictlyValid(solid: PolyhedralBoundedSolid): void {
    const message = new StringBuilder();
    expect(PolyhedralBoundedSolidValidationEngine.validateStrict(solid, message), message.toString()).toBe(true);
}

/** V - E + F = 2 - 2 * genus */
function eulerCharacteristicOf(solid: PolyhedralBoundedSolid): number {
    return solid.getVerticesList().size() - solid.getEdgesList().size() + solid.getPolygonsList().size();
}

describe("NurbsSurfaceGrid", { timeout: 60_000 }, () => {
    // vitest needs the event loop between tests that take long
    afterEach(() => new Promise<void>((resolve) => setTimeout(resolve)));

    it("has triangles as close as asked", () => {
        for (const { surface, grid } of [SPHERE, TORUS, CYLINDER, WAVES]) {
            const limit = NurbsSurfaceGrid.RELATIVE_DEFLECTION * diagonalOf(surface);
            expect(deflectionOf(surface, grid)).toBeLessThanOrEqual(1.05 * limit);
            expect(grid.getUCount() * grid.getVCount()).toBeLessThan(6000);
        }
    });

    it("has the sizes of the cpp port", () => {
        for (const [sample, uCount, vCount, vertices, faces, lines] of [
            [SPHERE, 65, 33, 1986, 3968, 4192],
            [TORUS, 65, 65, 4096, 8192, 8320],
            [CYLINDER, 65, 12, 1408, 2816, 1483],
            [WAVES, 65, 65, 8196, 16384, 8320],
        ] as const) {
            expect([sample.grid.getUCount(), sample.grid.getVCount()]).toEqual([uCount, vCount]);
            const solid = sample.getSolid();
            expect([solid.getVerticesList().size(), solid.getPolygonsList().size()]).toEqual([vertices, faces]);
            const buffer = GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(sample.surface)!;
            expect(buffer.getNumLines()).toBe(lines);
        }
    });

    it("has the normals of a sphere", () => {
        const grid = SPHERE.grid;
        for (let i = 0; i < grid.getUCount(); i++) {
            for (let j = 0; j < grid.getVCount(); j++) {
                expect(Math.abs(grid.getNormal(i, j).dotProduct(grid.getPoint(i, j)) / 2)).toBeGreaterThan(0.99999);
            }
        }
    });

    it("needs no more lines for a flat corner", () => {
        // Degree 1, so it has a corner in each knot and planes between them
        const poles = new RangedArray2D<Vector3Dd>(1, 3, 1, 2);
        for (let j = 1; j <= 2; j++) {
            poles.setValue(1, j, new Vector3Dd(0, j, 0));
            poles.setValue(2, j, new Vector3Dd(1, j, 1));
            poles.setValue(3, j, new Vector3Dd(2, j, 0));
        }
        const u = new NurbsTestDirection(1, [0, 0.3, 1], [2, 1, 2], false);
        const v = new NurbsTestDirection(1, [0, 1], [2, 2], false);
        const grid = new NurbsSurfaceGrid(
            new NurbsSurface(poles, u.getKnots(), v.getKnots(), u.getMultiplicities(), v.getMultiplicities(), 1, 1),
        );
        expect(grid.getUCount()).toBe(3);
        expect(grid.getVCount()).toBe(2);
        expect(grid.getUParameter(1)).toBe(0.3);
    });

    it("needs positive deflections", () => {
        expect(() => new NurbsSurfaceGrid(WAVES.surface, 0, 0.1)).toThrow(IllegalArgumentException);
        expect(() => new NurbsSurfaceGrid(WAVES.surface, 0.1, NaN)).toThrow(IllegalArgumentException);
    });

    it("makes solids of a sphere and a torus", () => {
        const ball = SPHERE.getSolid();
        expectStrictlyValid(ball);
        expect(eulerCharacteristicOf(ball)).toBe(2);

        const ring = TORUS.getSolid();
        expectStrictlyValid(ring);
        expect(eulerCharacteristicOf(ring)).toBe(0);
    });

    it("makes faces that look out, whatever the parameters", () => {
        for (const reversed of [false, true]) {
            const sphere = NurbsRevolutionSamples.createSphere(1);
            if (reversed) {
                sphere.reverseU();
            }
            const ball = sphere.exportToPolyhedralBoundedSolid(0.3, 0.01)!;
            const camera = new Camera();
            camera.setPosition(new Vector3Dd(5, 0, 0));
            camera.setFocusedPositionDirect(new Vector3Dd(0, 0, 0));
            camera.updateVectors();
            let visible = 0;
            for (let f = 0; f < ball.getPolygonsList().size(); f++) {
                visible +=
                    HiddenLineRenderer.isFaceVisibleFromCamera(ball.getPolygonsList().get(f)!, camera) > 0 ? 1 : 0;
            }
            // From a distance of 5 radius, 40% of a sphere is visible
            expect(Math.abs(visible / ball.getPolygonsList().size() - 0.4)).toBeLessThanOrEqual(0.1);
        }
    });

    it("makes a lamina of two sheets of an open surface", () => {
        const grid = WAVES.grid;
        const lamina = WAVES.getSolid();
        expect(lamina.getPolygonsList().size()).toBe(2 * 2 * (grid.getUCount() - 1) * (grid.getVCount() - 1));

        const tube = CYLINDER.surface.exportToPolyhedralBoundedSolid()!;
        expect(eulerCharacteristicOf(tube)).toBe(0);
    });

    it("gives what the algorithm of Appel draws", () => {
        for (const closed of [true, false]) {
            const surface = closed ? NurbsRevolutionSamples.createSphere(1) : NurbsRevolutionSamples.createWaves();
            const body = new SimpleBody();
            body.setGeometry(surface.exportToPolyhedralBoundedSolid(0.5, closed ? 0.02 : 0.05));
            const bodies = new ArrayList<SimpleBody>();
            bodies.add(body);
            const camera = new Camera();
            camera.setPosition(closed ? new Vector3Dd(4, 3, 2) : new Vector3Dd(3, -2, 2));
            camera.setFocusedPositionDirect(closed ? new Vector3Dd(0, 0, 0) : new Vector3Dd(0.5, 0.5, 0));
            camera.updateVectors();
            camera.updateViewportResize(640, 480);
            const contours = new Calligraphic2DBuffer();
            const visible = new Calligraphic2DBuffer();
            const hidden = new Calligraphic2DBuffer();
            HiddenLineRenderer.executeAppelAlgorithm(bodies, camera, contours, visible, hidden);
            expect(contours.getNumLines()).toBeGreaterThan(0);
            expect(visible.getNumLines()).toBeGreaterThan(0);
            if (closed) {
                expect(hidden.getNumLines()).toBeGreaterThan(visible.getNumLines() / 2);
            }
        }
    });

    it("is what the lines of the surface are", () => {
        const { surface, grid } = CYLINDER;
        const lines = GeometryCalligraphicExporter.exportToCalligraphic3DBuffer(surface)!;
        const u = grid.getUCount();
        const v = grid.getVCount();
        expect(lines.getNumLines()).toBe((u - 1) * v + u * (v - 1));
    });

    it("has a mesh whose key changes with the surface", () => {
        const waves = NurbsRevolutionSamples.createWaves();
        expect(waves).toBeInstanceOf(Surface);
        const key = GeometryTessellator.meshKey(waves);
        expect(key).toBeTruthy();
        expect(GeometryTessellator.meshKey(waves)).toBe(key);

        const grid = WAVES.grid;
        const arrays = GeometryTessellator.tessellate(waves, true)!;
        // Two triangles for each side of a cell
        expect(arrays.getVertexCount()).toBe(2 * 6 * (grid.getUCount() - 1) * (grid.getVCount() - 1));

        const keys = new Set([key]);
        waves.setPole(3, 3, new Vector3Dd(0.3, 0.3, 0.7));
        keys.add(GeometryTessellator.meshKey(waves));
        waves.setWeight(3, 3, 2);
        keys.add(GeometryTessellator.meshKey(waves));
        waves.setUKnot(3, 2.1);
        keys.add(GeometryTessellator.meshKey(waves));
        expect(keys.size).toBe(4);
    });
});
