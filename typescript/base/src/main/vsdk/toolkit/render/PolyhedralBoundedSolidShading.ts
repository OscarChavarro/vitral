import { VSDK } from "../common/VSDK.js";
import { ColorRgb } from "../common/color/ColorRgb.js";
import type { Matrix4x4d } from "../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../mathCore/linealAlgebra/Vector3Dd.js";
import { Vector4Dd } from "../mathCore/linealAlgebra/Vector4Dd.js";
import { _PolyhedralBoundedSolidFaceValidator } from "../environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/validation/_PolyhedralBoundedSolidFaceValidator.js";
import type { InfinitePlane } from "../environment/geometry/surface/InfinitePlane.js";
import type { PolyhedralBoundedSolid } from "../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import type { _PolyhedralBoundedSolidFace } from "../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import type { Light } from "../environment/light/Light.js";
import type { SimpleMaterial } from "../environment/material/SimpleMaterial.js";

/**
Port of `vsdk.toolkit.render.PolyhedralBoundedSolidShading.FlatShadedTriangles`:
triangles with one color each.
*/
export class PolyhedralBoundedSolidShadingFlatShadedTriangles {
    private readonly positions: Float32Array;
    private readonly colors: Float32Array;

    public constructor(positions: Float32Array, colors: Float32Array) {
        this.positions = positions;
        this.colors = colors;
    }

    /** @return x, y, z of each vertex */
    public getPositions(): Float32Array {
        return this.positions;
    }

    /** @return r, g, b of each vertex */
    public getColors(): Float32Array {
        return this.colors;
    }
}

/**
Port of `vsdk.toolkit.render.PolyhedralBoundedSolidShading`.

Normals and colors of the triangles that present the faces of a
`PolyhedralBoundedSolid` (the adapters tessellate each face into
triangles, i.e. with the GLU polygon tessellator):

- `isShadedFace`/`calculateFaceNormal`: the faces drawn as surfaces (not
  degenerate, with a containing plane) and their unit normals.
- `buildSmoothedVertexNormals`/`resolveVertexNormal`: smooth (Gouraud and
  Phong) shading averages, at each vertex, the normals of the faces around it
  that are within a threshold angle of the face being drawn; vertices are
  identified by their coordinates, quantized by `VERTEX_KEY_QUANTIZATION`.
- `buildFlatShadedTriangles`/`evaluateFlatColor`: flat shading gives each
  triangle one color, lit at its centroid by the Phong model (ambient,
  diffuse and specular terms, the normal turned to the viewer, the result
  clamped to [0, 1]).

Java's `HashMap<String, ArrayList<Vector3Dd>>` is a `Map<string,
Vector3Dd[]>` here; Java's `Math.round` to a `long` is `Math.round` (both
round half up).
*/
export class PolyhedralBoundedSolidShading {
    /// Coordinates are rounded to multiples of 1 / VERTEX_KEY_QUANTIZATION
    public static readonly VERTEX_KEY_QUANTIZATION: number = 1.0e6;

    private constructor() {}

    /**
    @return true if the face is drawn as a surface: it is not degenerate (see
    `_PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate`) and has a
    containing plane
    */
    /// BORROW: `faceRef`: valid during the call
    public static isShadedFace(faceRef: _PolyhedralBoundedSolidFace | null): boolean {
        return (
            faceRef !== null &&
            !_PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate(faceRef) &&
            faceRef.getContainingPlane() !== null
        );
    }

    /**
    @return the unit normal of the containing plane of a shaded face
    */
    /// BORROW: `faceRef`: valid during the call
    public static calculateFaceNormal(faceRef: _PolyhedralBoundedSolidFace): Vector3Dd {
        /// OWN: released at the end of this function
        const plane: InfinitePlane = faceRef.getContainingPlane()!;
        return plane.getNormal().normalized();
    }

    /**
    @return the key of a vertex: its quantized coordinates, as "x,y,z"
    */
    public static vertexKey(x: number, y: number, z: number): string {
        const q: number = PolyhedralBoundedSolidShading.VERTEX_KEY_QUANTIZATION;
        // `+ 0` turns a -0 into 0, as a Java long has no negative zero
        return Math.round(x * q) + 0 + "," + (Math.round(y * q) + 0) + "," + (Math.round(z * q) + 0);
    }

    /**
    @param solidRef a solid
    @return for each vertex key (see `vertexKey`), the unit normals of the
    shaded faces with a non null normal whose loops pass through the vertex,
    once per pass, in the order of the faces
    */
    /// BORROW: `solidRef`: valid during the call
    public static buildSmoothedVertexNormals(solidRef: PolyhedralBoundedSolid | null): Map<string, Vector3Dd[]> {
        const incidentNormals: Map<string, Vector3Dd[]> = new Map<string, Vector3Dd[]>();

        if (solidRef === null || solidRef.getPolygonsList() === null) {
            return incidentNormals;
        }
        for (let i: number = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef: _PolyhedralBoundedSolidFace | null = solidRef.getPolygonsList().get(i);
            if (!PolyhedralBoundedSolidShading.isShadedFace(faceRef)) {
                continue;
            }
            let faceNormal: Vector3Dd | null = faceRef!.getContainingPlane()!.getNormal();
            if (faceNormal === null || faceNormal.length() <= VSDK.EPSILON) {
                continue;
            }
            faceNormal = faceNormal.normalized();

            for (let j: number = 0; j < faceRef!.getBoundariesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const loopRef: _PolyhedralBoundedSolidLoop | null = faceRef!.getBoundariesList().get(j);
                if (loopRef === null || loopRef.getBoundaryStartHalfEdge() === null) {
                    continue;
                }
                /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
                const startRef: _PolyhedralBoundedSolidHalfEdge = loopRef.getBoundaryStartHalfEdge()!;
                /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
                let heRef: _PolyhedralBoundedSolidHalfEdge | null = startRef;
                do {
                    if (heRef.getStartingVertex() !== null && heRef.getStartingVertex().getPosition() !== null) {
                        const p: Vector3Dd = heRef.getStartingVertex().getPosition();
                        const key: string = PolyhedralBoundedSolidShading.vertexKey(p.x(), p.y(), p.z());
                        /// BORROW: result of `HashMap.get`; valid in this function
                        let currentRef: Vector3Dd[] | undefined = incidentNormals.get(key);
                        if (currentRef === undefined) {
                            currentRef = [];
                            incidentNormals.set(key, currentRef);
                        }
                        currentRef.push(faceNormal);
                    }
                    heRef = heRef.next();
                } while (heRef !== null && heRef !== startRef);
            }
        }
        return incidentNormals;
    }

    /**
    @param vertexNormalsRef normals of `buildSmoothedVertexNormals`, or null for
    flat normals
    @param fallback unit normal of the face being drawn
    @param smoothingThresholdDegrees largest angle between the face and the
    faces averaged with it (clamped to [0, 180])
    @return the normalized sum of the normals at the vertex within the
    threshold of the fallback, or the fallback if there are none
    */
    /// BORROW: `vertexNormalsRef`: valid during the call
    public static resolveVertexNormal(
        vertexNormalsRef: Map<string, Vector3Dd[]> | null,
        x: number,
        y: number,
        z: number,
        fallback: Vector3Dd,
        smoothingThresholdDegrees: number,
    ): Vector3Dd {
        if (vertexNormalsRef === null || vertexNormalsRef.size === 0) {
            return fallback;
        }
        /// BORROW: element of `vertexNormalsRef`; valid in this function
        const incidentNormalsRef: Vector3Dd[] | undefined = vertexNormalsRef.get(
            PolyhedralBoundedSolidShading.vertexKey(x, y, z),
        );
        if (incidentNormalsRef === undefined || incidentNormalsRef.length === 0) {
            return fallback;
        }
        const clampedThreshold: number = Math.max(0.0, Math.min(180.0, smoothingThresholdDegrees));
        // Java's Math.toRadians: angdeg * DEGREES_TO_RADIANS
        const cosineThreshold: number = Math.cos(clampedThreshold * 0.017453292519943295);
        let sum: Vector3Dd = new Vector3Dd(0, 0, 0);
        let count: number = 0;

        for (let i: number = 0; i < incidentNormalsRef.length; i++) {
            const candidate: Vector3Dd | null = incidentNormalsRef[i] ?? null;
            if (candidate === null || candidate.length() <= VSDK.EPSILON) {
                continue;
            }
            const normalizedCandidate: Vector3Dd = candidate.normalized();
            if (fallback.dotProduct(normalizedCandidate) >= cosineThreshold) {
                sum = sum.add(normalizedCandidate);
                count++;
            }
        }
        if (count === 0 || sum.length() <= VSDK.EPSILON) {
            return fallback;
        }
        return sum.normalized();
    }

    /**
    @param positions x, y, z, w of each vertex, three per triangle
    @param normals x, y, z of each vertex (the first one of each triangle is
    used)
    @param modelMatrix transformation from solid space to world space
    @param modelMatrixInverseTranspose transformation of the normals
    @param material material of the solid
    @param lightsRef lights of the scene, or null
    @param cameraPosition viewer position, or null to look along -z
    @return the triangles, each with the color of `evaluateFlatColor` at its
    centroid; none if an argument is missing or there is not a triangle
    */
    /// BORROW: `lightsRef`: valid during the call
    public static buildFlatShadedTriangles(
        positions: ArrayLike<number> | null,
        normals: ArrayLike<number> | null,
        modelMatrix: Matrix4x4d | null,
        modelMatrixInverseTranspose: Matrix4x4d | null,
        material: SimpleMaterial,
        lightsRef: readonly Light[] | null,
        cameraPosition: Vector3Dd | null,
    ): PolyhedralBoundedSolidShading.FlatShadedTriangles {
        if (
            positions === null ||
            normals === null ||
            modelMatrix === null ||
            modelMatrixInverseTranspose === null ||
            positions.length < 12 ||
            normals.length < 9
        ) {
            return new PolyhedralBoundedSolidShadingFlatShadedTriangles(new Float32Array(0), new Float32Array(0));
        }
        const count: number = Math.min(Math.trunc(positions.length / 12), Math.trunc(normals.length / 9));
        const outPositions: Float32Array = new Float32Array(count * 9);
        const outColors: Float32Array = new Float32Array(count * 9);

        for (let t: number = 0; t < count; t++) {
            const pos: number = t * 12;
            const normal: number = t * 9;
            const p0: Vector3Dd = new Vector3Dd(positions[pos]!, positions[pos + 1]!, positions[pos + 2]!);
            const p1: Vector3Dd = new Vector3Dd(positions[pos + 4]!, positions[pos + 5]!, positions[pos + 6]!);
            const p2: Vector3Dd = new Vector3Dd(positions[pos + 8]!, positions[pos + 9]!, positions[pos + 10]!);
            const centroidLocal: Vector3Dd = p0
                .add(p1)
                .add(p2)
                .multiply(1.0 / 3.0);
            const centroidGlobal: Vector3Dd = modelMatrix.multiply(centroidLocal);
            const normalLocal: Vector3Dd = new Vector3Dd(
                normals[normal]!,
                normals[normal + 1]!,
                normals[normal + 2]!,
            ).normalized();
            const normalGlobal4: Vector4Dd = modelMatrixInverseTranspose.multiply(
                new Vector4Dd(normalLocal.x(), normalLocal.y(), normalLocal.z(), 0.0),
            );
            const normalGlobal: Vector3Dd = new Vector3Dd(
                normalGlobal4.x(),
                normalGlobal4.y(),
                normalGlobal4.z(),
            ).normalized();
            const color: ColorRgb = PolyhedralBoundedSolidShading.evaluateFlatColor(
                centroidGlobal,
                normalGlobal,
                material,
                lightsRef,
                cameraPosition,
            );
            const corners: Vector3Dd[] = [p0, p1, p2];

            for (let k: number = 0; k < 3; k++) {
                const at: number = t * 9 + k * 3;
                outPositions[at] = corners[k]!.x();
                outPositions[at + 1] = corners[k]!.y();
                outPositions[at + 2] = corners[k]!.z();
                outColors[at] = color.r();
                outColors[at + 1] = color.g();
                outColors[at + 2] = color.b();
            }
        }
        return new PolyhedralBoundedSolidShadingFlatShadedTriangles(outPositions, outColors);
    }

    /**
    @return the Phong color of a point: the ambient color of the material
    plus, for each light, its emission times the diffuse color times n.l and
    times the specular color times (r.v)^phongExponent, with the normal n
    turned to the viewer; each channel clamped to [0, 1]
    */
    /// BORROW: `lightsRef`: valid during the call
    public static evaluateFlatColor(
        pointGlobal: Vector3Dd,
        normalGlobal: Vector3Dd,
        material: SimpleMaterial,
        lightsRef: readonly Light[] | null,
        cameraPosition: Vector3Dd | null,
    ): ColorRgb {
        let normal: Vector3Dd = normalGlobal;
        let viewDir: Vector3Dd =
            cameraPosition !== null ? cameraPosition.subtract(pointGlobal) : new Vector3Dd(0, 0, 1);
        if (viewDir.length() > VSDK.EPSILON) {
            viewDir = viewDir.normalized();
            if (normal.dotProduct(viewDir) < 0.0) {
                normal = normal.multiply(-1.0);
            }
        }

        const ambient: ColorRgb = material.getAmbient();
        const diffuse: ColorRgb = material.getDiffuse();
        const specular: ColorRgb = material.getSpecular();
        let r: number = ambient.r();
        let g: number = ambient.g();
        let b: number = ambient.b();

        if (lightsRef !== null) {
            for (let i: number = 0; i < lightsRef.length; i++) {
                /// BORROW: element of `lightsRef`; valid in this function
                const lightRef: Light = lightsRef[i]!;
                let lightDir: Vector3Dd = lightRef.getPosition().subtract(pointGlobal);
                if (lightDir.length() <= VSDK.EPSILON) {
                    continue;
                }
                lightDir = lightDir.normalized();
                const ndotl: number = Math.max(normal.dotProduct(lightDir), 0.0);
                const reflection: Vector3Dd = normal.multiply(2.0 * ndotl).subtract(lightDir);
                let spec: number = 0.0;
                if (ndotl > 0.0 && viewDir.length() > VSDK.EPSILON && reflection.length() > VSDK.EPSILON) {
                    spec = Math.pow(
                        Math.max(reflection.normalized().dotProduct(viewDir), 0.0),
                        material.getPhongExponent(),
                    );
                }
                const lightColor: ColorRgb = lightRef.getEmission();
                r += lightColor.r() * diffuse.r() * ndotl + lightColor.r() * specular.r() * spec;
                g += lightColor.g() * diffuse.g() * ndotl + lightColor.g() * specular.g() * spec;
                b += lightColor.b() * diffuse.b() * ndotl + lightColor.b() * specular.b() * spec;
            }
        }
        return new ColorRgb(
            PolyhedralBoundedSolidShading.clamp01(r),
            PolyhedralBoundedSolidShading.clamp01(g),
            PolyhedralBoundedSolidShading.clamp01(b),
        );
    }

    private static clamp01(value: number): number {
        if (value < 0.0) {
            return 0.0;
        }
        if (value > 1.0) {
            return 1.0;
        }
        return value;
    }
}

// Java nested type: `PolyhedralBoundedSolidShading.FlatShadedTriangles`
export namespace PolyhedralBoundedSolidShading {
    export const FlatShadedTriangles = PolyhedralBoundedSolidShadingFlatShadedTriangles;
    export type FlatShadedTriangles = PolyhedralBoundedSolidShadingFlatShadedTriangles;
}
