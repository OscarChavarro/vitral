import { Double } from "../../../../java/lang/Double.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { List } from "../../../../java/util/List.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { RayQueryWorkspace } from "../geometry/RayQueryWorkspace.js";
import { GeometryBounds } from "../geometry/element/GeometryBounds.js";
import type { Ray } from "../geometry/element/Ray.js";
import { RayCrossingQuery } from "../geometry/element/RayCrossingQuery.js";
import { RayHit } from "../geometry/element/RayHit.js";
import type { BinnedSahSpatialIndex } from "../geometry/spatialIndex/BinnedSahSpatialIndex.js";
import { Sphere } from "../geometry/volume/Sphere.js";
import { PreparedScene } from "./PreparedScene.js";
import { SceneIndexMethod } from "./SceneIndexMethod.js";
import { SceneRayQuery } from "./SceneRayQuery.js";
import type { SimpleBody } from "./SimpleBody.js";
import type { SurfaceAppearance } from "./SurfaceAppearance.js";

/** Test of a primitive of a known type (cpp: a member template on the type) */
interface _TypedBodyTest {
    /// BORROW: `hitTRef`: valid during the call
    testPrimitive(type: number, primitive: number, minimumT: number, maximumT: number, hitTRef: number[]): boolean;
}

/**
Ray test of a primitive of a known type: only the bodies without a table are
asked themselves.
*/
/// BORROW: `candidateHitRef`: valid during the call
/// BORROW: `workspaceRef`: storage of the calling thread; valid during this call
function hitBody(
    type: number,
    scene: PreparedSimpleScene,
    primitive: number,
    ray: Ray,
    candidateHitRef: RayHit,
    workspaceRef: RayQueryWorkspace,
    t: number[],
): boolean {
    if (type === PreparedSimpleScene.SPHERE) {
        return scene.hitSphere(primitive, ray, t);
    }
    candidateHitRef.resetForDistanceOnly();
    if (!scene.getBody(primitive).doIntersectionFirstHit(ray, candidateHitRef, workspaceRef)) {
        return false;
    }
    t[0] = candidateHitRef.getHitDistance();
    return true;
}

/**
The primitives of a run of one type, in order.
@param hitT scratch
*/
function testRun<TEST extends _TypedBodyTest>(
    type: number,
    scene: PreparedScene,
    test: TEST,
    first: number,
    end: number,
    minimumT: number,
    inOutBestT: number[],
    anyHit: boolean,
    position: number[],
    hitT: number[],
): boolean {
    let found = false;
    for (let i = first; i < end; i++) {
        if (test.testPrimitive(type, scene.getPrimitiveAt(i), minimumT, inOutBestT[0]!, hitT)) {
            found = true;
            inOutBestT[0] = hitT[0]!;
            position[0] = i;
            if (anyHit) {
                break;
            }
        }
    }
    return found;
}

/** The range test of the bodies: one switch per run of bodies of the same type */
function testRuns<TEST extends _TypedBodyTest>(
    bodies: PreparedSimpleScene,
    test: TEST,
    first: number,
    count: number,
    minimumT: number,
    inOutBestT: number[],
    anyHit: boolean,
    position: number[],
    hitT: number[],
): boolean {
    const scene = bodies.getScene();
    const end = first + count;
    let found = false;
    for (let i = first; i < end && !(anyHit && found);) {
        const runEnd = scene.getRunEnd(i) < end ? scene.getRunEnd(i) : end;
        // cpp: a switch to the instance of testRun of the type
        const type = scene.getType(scene.getPrimitiveAt(i));
        if (testRun(type, scene, test, i, runEnd, minimumT, inOutBestT, anyHit, position, hitT)) {
            found = true;
        }
        i = runEnd;
    }
    return found;
}

/**
Nearest body: of several at the same distance, the first one of the scene

TypeScript adaptation of the two tests: a scene keeps one object of each,
set to every query (cpp: a local of the query), so that a ray allocates
none. A realm ends a query before it starts the next one.
*/
class _ClosestBodyTest implements BinnedSahSpatialIndex.RangeTest, _TypedBodyTest {
    private readonly scene: PreparedSimpleScene;
    private ray: Ray | null = null;
    /// BORROW: hit record of the caller; valid during the query
    private candidateHitRef: RayHit | null = null;
    /// BORROW: workspace of the calling thread; valid during the query
    private workspaceRef: RayQueryWorkspace | null = null;
    private readonly bodyT: number[] = [0];
    private readonly hitT: number[] = [0];

    private body = -1;
    private meshIndex = -1;
    private triangleIndex = -1;

    public constructor(inScene: PreparedSimpleScene) {
        this.scene = inScene;
    }

    /// BORROW: `inCandidateHitRef`: kept in attribute `candidateHitRef`
    /// BORROW: `inWorkspaceRef`: kept in attribute `workspaceRef`
    public set(inRay: Ray, inCandidateHitRef: RayHit, inWorkspaceRef: RayQueryWorkspace): void {
        this.ray = inRay;
        this.candidateHitRef = inCandidateHitRef;
        this.workspaceRef = inWorkspaceRef;
        this.body = -1;
        this.meshIndex = -1;
        this.triangleIndex = -1;
    }

    public getBody(): number {
        return this.body;
    }

    public getMeshIndex(): number {
        return this.meshIndex;
    }

    public getTriangleIndex(): number {
        return this.triangleIndex;
    }

    public testRange(
        first: number,
        count: number,
        minimumT: number,
        inOutBestT: number[],
        anyHit: boolean,
        position: number[],
    ): boolean {
        return testRuns(this.scene, this, first, count, minimumT, inOutBestT, anyHit, position, this.hitT);
    }

    /// BORROW: `hitTRef`: valid during the call
    public testPrimitive(
        type: number,
        primitive: number,
        minimumT: number,
        maximumT: number,
        hitTRef: number[],
    ): boolean {
        /// BORROW: attribute `candidateHitRef`; valid in this function
        const candidateHitRef = this.candidateHitRef!;
        this.workspaceRef!.getStatistics().recordObjectIntersectionTest();
        if (!hitBody(type, this.scene, primitive, this.ray!, candidateHitRef, this.workspaceRef!, this.bodyT)) {
            return false;
        }
        const t = this.bodyT[0]!;
        if (!(t > minimumT) || !(t < maximumT || (t === maximumT && primitive < this.body))) {
            return false;
        }
        this.body = primitive;
        const isBody = type === PreparedSimpleScene.BODY;
        this.meshIndex = isBody ? candidateHitRef.getMeshIndex() : -1;
        this.triangleIndex = isBody ? candidateHitRef.getTriangleIndex() : -1;
        hitTRef[0] = t;
        return true;
    }
}

/**
Accepts the first opaque body, and accumulates the transmission coefficients
of the other ones
*/
class _OpaqueBodyTest implements BinnedSahSpatialIndex.RangeTest, _TypedBodyTest {
    private readonly scene: PreparedSimpleScene;
    private ray: Ray | null = null;
    /// BORROW: hit record of the caller; valid during the query
    private candidateHitRef: RayHit | null = null;
    /// BORROW: workspace of the calling thread; valid during the query
    private workspaceRef: RayQueryWorkspace | null = null;
    private recordStatistics = false;
    private readonly bodyT: number[] = [0];
    private readonly hitT: number[] = [0];

    private factor = 1.0;

    public constructor(inScene: PreparedSimpleScene) {
        this.scene = inScene;
    }

    /// BORROW: `inCandidateHitRef`: kept in attribute `candidateHitRef`
    /// BORROW: `inWorkspaceRef`: kept in attribute `workspaceRef`
    public set(
        inRay: Ray,
        inCandidateHitRef: RayHit,
        inWorkspaceRef: RayQueryWorkspace,
        inRecordStatistics: boolean,
    ): void {
        this.ray = inRay;
        this.candidateHitRef = inCandidateHitRef;
        this.workspaceRef = inWorkspaceRef;
        this.recordStatistics = inRecordStatistics;
        this.factor = 1.0;
    }

    public getFactor(): number {
        return this.factor;
    }

    public testRange(
        first: number,
        count: number,
        minimumT: number,
        inOutBestT: number[],
        anyHit: boolean,
        position: number[],
    ): boolean {
        return testRuns(this.scene, this, first, count, minimumT, inOutBestT, anyHit, position, this.hitT);
    }

    /// BORROW: `hitTRef`: valid during the call
    public testPrimitive(
        type: number,
        primitive: number,
        minimumT: number,
        maximumT: number,
        hitTRef: number[],
    ): boolean {
        if (this.recordStatistics) {
            this.workspaceRef!.getStatistics().recordShadowRay();
        }
        if (!hitBody(type, this.scene, primitive, this.ray!, this.candidateHitRef!, this.workspaceRef!, this.bodyT)) {
            return false;
        }
        const t = this.bodyT[0]!;
        if (t <= minimumT || t >= maximumT) {
            return false;
        }
        /// BORROW: result of `SurfaceAppearance.getMaterial`; valid in this function
        const materialRef = this.scene.getBodyAppearance(primitive).getMaterial();
        const kt = materialRef !== null ? materialRef.getRefractionCoefficient() : 0.0;
        if (kt <= 0.0) {
            this.factor = 0.0;
            hitTRef[0] = t;
            return true;
        }
        this.factor *= kt;
        return false;
    }
}

/**
@return true if the body has finite bounds, copied to `boxRef`
*/
/// BORROW: `bodyRef`, `boxRef`: valid during the call
function finiteBounds(bodyRef: SimpleBody, boxRef: number[]): boolean {
    const bounds = new GeometryBounds();
    bodyRef.getWorldBounds(bounds);
    if (bounds.getKind() !== GeometryBounds.Kind.Finite) {
        return false;
    }
    boxRef[0] = bounds.getMinimum().x();
    boxRef[1] = bounds.getMinimum().y();
    boxRef[2] = bounds.getMinimum().z();
    boxRef[3] = bounds.getMaximum().x();
    boxRef[4] = bounds.getMaximum().y();
    boxRef[5] = bounds.getMaximum().z();
    return true;
}

/**
The bodies of a `SimpleScene` as a `PreparedScene`, primitive i being body i,
with the table that gives the appearance of each material index.

With `VOXEL_GRID`, `transmittance` needs a workspace of the size of the scene,
that `RayQueryWorkspace` does not have: use the other methods for bodies.

Immutable: it holds the state of the bodies when it was built, and
`isUpToDate` tells whether they are still the same. The bodies are borrowed.

TypeScript adaptation: every worker prepares its own copy of the scene, so
the cpp padding against false sharing of these tables has no counterpart.
*/
export class PreparedSimpleScene {
    /** Types of the primitives: how the ray test of the body is answered */
    public static readonly BODY = 0; // By the body itself
    public static readonly SPHERE = 1; // With the table of spheres

    private readonly scene: PreparedScene;
    /// ARENA: bodies of the list given to the constructor, owned by the scene; they must outlive this table
    private readonly bodies: ArrayList<SimpleBody>;
    private readonly bodyVersions: ArrayList<number>;
    private readonly appearances: ArrayList<SurfaceAppearance>;
    private readonly spheres: Float64Array; // Center and radius of each body of type SPHERE

    // The query objects this realm reuses (see _ClosestBodyTest)
    /// OWN: part of this object; released with it
    private readonly closestBodyTest: _ClosestBodyTest;
    /// OWN: part of this object; released with it
    private readonly opaqueBodyTest: _OpaqueBodyTest;
    private readonly farT: number[] = [0];

    public constructor(
        inBodies: List<SimpleBody | null>,
        indexMethod: SceneIndexMethod = SceneIndexMethod.BRUTE_FORCE,
    ) {
        this.scene = new PreparedScene();
        this.bodies = new ArrayList<SimpleBody>();
        this.bodyVersions = new ArrayList<number>();
        this.appearances = new ArrayList<SurfaceAppearance>();
        const spheres = new ArrayList<number>();
        // Only the bodies that exist are primitives; a list may have null entries
        for (let i = 0; i < inBodies.size(); i++) {
            /// BORROW: element of `inBodies`; valid in this function
            const bodyRef = inBodies.get(i);
            if (bodyRef === null) {
                continue;
            }
            const box: number[] = [0, 0, 0, 0, 0, 0];
            const hasBox = indexMethod !== SceneIndexMethod.BRUTE_FORCE && finiteBounds(bodyRef, box);
            const sphere: number[] = [0, 0, 0, 0];
            const type = bodyRef.queryTranslatedSphere(sphere) ? PreparedSimpleScene.SPHERE : PreparedSimpleScene.BODY;
            for (let j = 0; j < 4; j++) {
                spheres.add(sphere[j]!);
            }
            this.scene.addPrimitive(type, hasBox ? box : null, this.appearances.size());
            this.bodies.add(bodyRef);
            this.bodyVersions.add(bodyRef.getModificationVersion());
            for (let j = 0; j < bodyRef.getNumberOfAppearances(); j++) {
                this.appearances.add(bodyRef.getAppearance(j));
            }
        }
        this.spheres = new Float64Array(spheres.size());
        for (let i = 0; i < spheres.size(); i++) {
            this.spheres[i] = spheres.get(i);
        }
        this.scene.buildIndex(indexMethod);
        this.closestBodyTest = new _ClosestBodyTest(this);
        this.opaqueBodyTest = new _OpaqueBodyTest(this);
    }

    public getScene(): PreparedScene {
        return this.scene;
    }

    public getNumberOfBodies(): number {
        return this.bodies.size();
    }

    /// BORROW (return): element of `bodies`
    public getBody(i: number): SimpleBody {
        return this.bodies.get(i);
    }

    /**
    @param t one-element holder: receives the parameter of the hit
    @return true if a body of type SPHERE is hit in [0, infinity), at `t`
    */
    public hitSphere(body: number, ray: Ray, t: number[]): boolean {
        const spheres = this.spheres;
        return (
            Sphere.intersectionRoots(
                ray
                    .getOrigin()
                    .subtract(new Vector3Dd(spheres[4 * body]!, spheres[4 * body + 1]!, spheres[4 * body + 2]!)),
                ray.getDirection(),
                spheres[4 * body + 3]!,
                new RayCrossingQuery(0, Double.POSITIVE_INFINITY),
                t,
                this.farT,
            ) !== 0
        );
    }

    public getNumberOfAppearances(): number {
        return this.appearances.size();
    }

    /** @return the appearance of a material index of this scene */
    public getAppearance(materialIndex: number): SurfaceAppearance {
        return this.appearances.get(materialIndex);
    }

    /** @return the appearance of the body itself (not of its CSG leaves) */
    public getBodyAppearance(body: number): SurfaceAppearance {
        return this.appearances.get(this.scene.getFirstMaterialIndex(body));
    }

    /** @return true if `currentBodies` are these bodies, unmodified */
    public isUpToDate(currentBodies: List<SimpleBody | null>): boolean {
        let n = 0;
        const sphere: number[] = [0, 0, 0, 0];
        for (let i = 0; i < currentBodies.size(); i++) {
            /// BORROW: element of `currentBodies`; valid in this function
            const bodyRef = currentBodies.get(i);
            if (bodyRef === null) {
                continue;
            }
            if (
                n >= this.bodies.size() ||
                this.bodies.get(n) !== bodyRef ||
                this.bodyVersions.get(n) !== bodyRef.getModificationVersion()
            ) {
                return false;
            }
            // An edited radius does not change the version of the body
            if (
                this.scene.getType(n) === PreparedSimpleScene.SPHERE &&
                (!bodyRef.queryTranslatedSphere(sphere) || sphere[3] !== this.spheres[4 * n + 3])
            ) {
                return false;
            }
            n++;
        }
        return n === this.bodies.size();
    }

    /**
    Nearest body along a ray.
    @param minimumDistance hits up to this distance are ignored: the
    tolerance of the integrator against self intersections
    @param outHitRef receives the distance and the body, mesh and triangle
    indices of the hit (see `resolveSurface` for its surface data)
    @param candidateHitRef scratch
    @return true if there is a hit
    */
    /// BORROW: `outHitRef`: valid during the call
    /// BORROW: `candidateHitRef`, `workspaceRef`: storage of the calling thread; valid during this call
    public closestHit(
        ray: Ray,
        minimumDistance: number,
        outHitRef: RayHit,
        candidateHitRef: RayHit,
        workspaceRef: RayQueryWorkspace,
    ): boolean {
        candidateHitRef.setStoreRay(false);
        workspaceRef.getStatistics().recordSceneTraversal();
        const test = this.closestBodyTest;
        test.set(ray, candidateHitRef, workspaceRef);
        const result = SceneRayQuery.closestHitInRanges(
            this.scene,
            ray,
            minimumDistance,
            1e308,
            test,
            workspaceRef.getSpatialIndex(),
        );
        if (!result.hasHit()) {
            return false;
        }
        outHitRef.resetForDistanceOnly();
        outHitRef.setHitDistance(result.getParameter());
        outHitRef.setInstanceIndex(test.getBody());
        outHitRef.setMeshIndex(test.getMeshIndex());
        outHitRef.setTriangleIndex(test.getTriangleIndex());
        return true;
    }

    /**
    Computes the surface data of a hit of `closestHit`.
    @param hitRay the traced ray, with the distance of the hit
    @param detailMask data to compute (`RayHit.DETAIL_*`)
    @param outHitRef receives the data, with a material index of this scene
    */
    /// BORROW: `outHitRef`: valid during the call
    public resolveSurface(hitRay: Ray, firstHit: RayHit, detailMask: number, outHitRef: RayHit): void {
        const body = firstHit.getInstanceIndex();
        outHitRef.reset(detailMask);
        outHitRef.setRay(hitRay);
        // The primitive of the first-hit query, so the geometry need not search it again
        outHitRef.setMeshIndex(firstHit.getMeshIndex());
        outHitRef.setTriangleIndex(firstHit.getTriangleIndex());
        if (detailMask !== RayHit.DETAIL_NONE) {
            this.bodies.get(body).doExtraInformation(hitRay, hitRay.getT(), outHitRef);
            outHitRef.setRay(hitRay);
        }
        outHitRef.setInstanceIndex(body);
        // The body counts its material indices from 0
        const bodyMaterial = outHitRef.getMaterialIndex() > 0 ? outHitRef.getMaterialIndex() : 0;
        outHitRef.setMaterialIndex(this.scene.getFirstMaterialIndex(body) + bodyMaterial);
    }

    /**
    Fraction of the light that crosses the bodies found between two distances
    of a ray: 0 as soon as one is opaque, and otherwise the product of the
    transmission coefficients of the bodies.
    */
    /// BORROW: `candidateHitRef`, `workspaceRef`: storage of the calling thread; valid during this call
    public transmittance(
        ray: Ray,
        minimumDistance: number,
        maximumDistance: number,
        candidateHitRef: RayHit,
        workspaceRef: RayQueryWorkspace,
        recordStatistics: boolean,
    ): number {
        candidateHitRef.setStoreRay(false);
        const test = this.opaqueBodyTest;
        test.set(ray, candidateHitRef, workspaceRef, recordStatistics);
        SceneRayQuery.anyHitInRanges(
            this.scene,
            ray,
            minimumDistance,
            maximumDistance,
            test,
            workspaceRef.getSpatialIndex(),
        );
        return test.getFactor();
    }
}
