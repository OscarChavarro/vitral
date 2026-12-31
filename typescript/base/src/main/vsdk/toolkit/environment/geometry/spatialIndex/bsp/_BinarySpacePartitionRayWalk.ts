import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Ray } from "../../element/Ray.js";
import type { PrimitiveRayTest } from "../PrimitiveRayTest.js";
import type { SpatialIndexWorkspace } from "../SpatialIndexWorkspace.js";
import { SpatialQueryMode } from "../SpatialQueryMode.js";
import { SpatialQueryResult } from "../SpatialQueryResult.js";
import { BinarySpacePartitionElement } from "./BinarySpacePartitionElement.js";
import { BinarySpacePartitionLeafObjects } from "./BinarySpacePartitionLeafObjects.js";
import type { BinarySpacePartitionTree } from "./BinarySpacePartitionTree.js";

function sumOfSizes(a: Vector3Dd, b: Vector3Dd): number {
    return JavaMath.abs(a.x() * b.x()) + JavaMath.abs(a.y() * b.y()) + JavaMath.abs(a.z() * b.z());
}

/**
One query of a `BinarySpacePartitionSpatialIndex`: the way of a ray through the
leaves of its tree, and the hit accepted so far.

The planes are not exact for a ray, because its points and their distances are
rounded: near a plane, the ray is at both sides.
Mutable: it lives as long as its query.
*/
export class _BinarySpacePartitionRayWalk {
    /// BORROW: tree of the index; must outlive this object
    private readonly tree: BinarySpacePartitionTree;
    /// BORROW: lists of the index; must outlive this object
    private readonly objects: BinarySpacePartitionLeafObjects;
    /// BORROW: ray of the caller of the query; must outlive this object
    private readonly ray: Ray;
    /// BORROW: exact test of the caller of the query; must outlive this object
    private readonly test: PrimitiveRayTest;
    /// BORROW: workspace of the caller of the query; must outlive this object
    private readonly workspace: SpatialIndexWorkspace;
    private readonly mode: SpatialQueryMode;
    private readonly minimumT: number;
    private nearestT: number;
    private result: SpatialQueryResult;
    private readonly hitT: number[] = [0];

    public constructor(
        tree: BinarySpacePartitionTree,
        objects: BinarySpacePartitionLeafObjects,
        ray: Ray,
        minimumT: number,
        maximumT: number,
        mode: SpatialQueryMode,
        test: PrimitiveRayTest,
        workspace: SpatialIndexWorkspace,
    ) {
        this.tree = tree;
        this.objects = objects;
        this.ray = ray;
        this.test = test;
        this.workspace = workspace;
        this.mode = mode;
        this.minimumT = minimumT;
        this.nearestT = maximumT;
        this.result = new SpatialQueryResult();
    }

    /** @return true if the query ends: any hit is good, and there is one */
    public testPrimitive(primitive: number): boolean {
        this.workspace.addPrimitiveTests(1);
        if (!this.test.test(primitive, this.minimumT, this.nearestT, this.hitT)) {
            return false;
        }
        this.nearestT = this.hitT[0]!;
        this.result = new SpatialQueryResult(primitive, this.hitT[0]!);
        return this.mode === SpatialQueryMode.ANY_HIT;
    }

    private testList(list: number): boolean {
        const count = this.objects.getCount(list);
        for (let i = 0; i < count; i++) {
            const primitive = this.objects.getObject(list, i);
            if (this.workspace.firstVisit(primitive) && this.testPrimitive(primitive)) {
                return true;
            }
        }
        return false;
    }

    /** The part of the ray from `entry` to `exit`, in the whole tree */
    public walk(entry: number, exit: number): void {
        exit = JavaMath.min(exit, this.nearestT);
        if (exit < entry) {
            return;
        }
        const root = this.tree.getRoot();
        if (root.isNode()) {
            this.walkNode(root.getIndex(), entry, exit);
        } else {
            this.testList(0);
        }
    }

    /**
    What is at a side of a node
    */
    private walkSide(node: number, side: number, entry: number, exit: number): boolean {
        const list = this.objects.getList(node, side);
        return list === BinarySpacePartitionLeafObjects.NO_LIST
            ? this.walkNode(this.tree.getChild(BinarySpacePartitionElement.ofNode(node), side).getIndex(), entry, exit)
            : this.testList(list);
    }

    /**
    The part of the ray from `entry` to `exit`, in the branch of a node
    @return as `testPrimitive`
    */
    private walkNode(node: number, entry: number, exit: number): boolean {
        const ROUNDING = 1e-14;
        this.workspace.addNodeVisits(1);

        // The height over the plane is `atOrigin + slope*t`, and its error, `error + errorSlope*t`
        const plane = this.tree.getPlaneOf(BinarySpacePartitionElement.ofNode(node));
        const normal = plane.getCoefficients();
        const atOrigin = normal.dotProduct(this.ray.getOrigin()) + plane.getConstantCoefficient();
        const slope = normal.dotProduct(this.ray.getDirection());
        const error =
            ROUNDING * (sumOfSizes(normal, this.ray.getOrigin()) + JavaMath.abs(plane.getConstantCoefficient()));
        const errorSlope = ROUNDING * sumOfSizes(normal, this.ray.getDirection());
        const first = atOrigin + slope * entry;
        const last = atOrigin + slope * exit;
        const firstError = error + errorSlope * entry;
        const lastError = error + errorSlope * exit;
        if (first > firstError && last > lastError) {
            return this.walkSide(node, 0, entry, exit);
        }
        if (first < -firstError && last < -lastError) {
            return this.walkSide(node, 1, entry, exit);
        }

        // Without a number for the crossing, as in a ray along the plane, each side has all the part
        const crossing = -atOrigin / slope;
        const margin = (error + errorSlope * JavaMath.abs(crossing)) / JavaMath.abs(slope);
        const nearExit = crossing + margin < exit ? JavaMath.max(crossing + margin, entry) : exit;
        const farEntry = crossing - margin > entry ? JavaMath.min(crossing - margin, exit) : entry;
        const nearSide = slope < 0 ? 0 : 1;
        if (this.walkSide(node, nearSide, entry, nearExit)) {
            return true;
        }
        // A hit at the entry can still be the one that the test prefers
        const farExit = JavaMath.min(exit, this.nearestT);
        return farEntry <= farExit && this.walkSide(node, 1 - nearSide, farEntry, farExit);
    }

    public getResult(): SpatialQueryResult {
        return this.result;
    }
}
