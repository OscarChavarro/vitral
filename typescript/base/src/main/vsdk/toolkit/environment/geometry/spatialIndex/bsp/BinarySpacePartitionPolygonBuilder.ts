//= References:                                                             =
//= [FUCH1980] Fuchs, Henry; Kedem, Zvi M.; Naylor, Bruce F. "On Visible   =
//=     Surface Generation by a Priori Tree Structures", Computer Graphics  =
//=     14(3) (SIGGRAPH '80), 124-133, 1980. DOI: 10.1145/800250.807481.    =
//= [FUNK1998] Funkhouser, Thomas; Carlbom, Ingrid; Elko, Gary; Pingali,    =
//=     Gopal; Sondhi, Mohan; West, Jim. "A Beam Tracing Approach to        =
//=     Acoustic Modeling for Interactive Virtual Environments", SIGGRAPH   =
//=     98, 21-32, 1998. DOI: 10.1145/280814.280818.                        =

import { Double } from "../../../../../../java/lang/Double.js";
import { IllegalArgumentException } from "../../../../../../java/lang/IllegalArgumentException.js";
import { Integer } from "../../../../../../java/lang/Integer.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { String as JavaString } from "../../../../../../java/lang/String.js";
import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { AxisAlignedBoundingBox } from "../../boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { ReentrantPolygonClipper } from "../../geometricProcessing/polygonClippers/convexPolygonClipper/ReentrantPolygonClipper.js";
import { InfinitePlane } from "../../surface/InfinitePlane.js";
import { BinarySpacePartitionCell } from "./BinarySpacePartitionCell.js";
import { BinarySpacePartitionElement } from "./BinarySpacePartitionElement.js";
import { BinarySpacePartitionSubdivision } from "./BinarySpacePartitionSubdivision.js";
import { BinarySpacePartitionTree } from "./BinarySpacePartitionTree.js";

/** A polygon, or the part of it that is in a part of space */
class Fragment {
    private readonly polygon: number;
    /// OWN
    private readonly corners: ArrayList<Vector3Dd>;

    public constructor(polygon: number, corners: ArrayList<Vector3Dd>) {
        this.polygon = polygon;
        this.corners = corners;
    }

    public getPolygon(): number {
        return this.polygon;
    }

    public getCorners(): ArrayList<Vector3Dd> {
        return this.corners;
    }
}

/** A part of space that is or will be an element of the tree */
class Part {
    private readonly cell: BinarySpacePartitionCell;
    private readonly parentNode: number;
    private readonly side: number;
    /** The ones that cross it */
    private readonly inner: ArrayList<Fragment>;
    /** The ones on its walls */
    private readonly border: ArrayList<Fragment>;

    /** @param parentNode -1 for the whole box */
    public constructor(cell: BinarySpacePartitionCell, parentNode: number, side: number) {
        this.cell = cell;
        this.parentNode = parentNode;
        this.side = side;
        this.inner = new ArrayList<Fragment>();
        this.border = new ArrayList<Fragment>();
    }

    public getCell(): BinarySpacePartitionCell {
        return this.cell;
    }

    public getParentNode(): number {
        return this.parentNode;
    }

    public getSide(): number {
        return this.side;
    }

    public getInner(): ArrayList<Fragment> {
        return this.inner;
    }

    public getBorder(): ArrayList<Fragment> {
        return this.border;
    }
}

/**
Divides a box with the planes of some convex polygons, until no polygon crosses
the inside of a cell ([FUCH1980]). The cells are all the space of the box: the
air, what is inside of the walls and what is out of them, as the spatial
subdivision of [FUNK1998].

Each part is divided by the plane of one of the polygons that cross it, the one
with the lowest cost: how many polygons it cuts, each one `splitWeight` times,
and how different are the counts of its two sides, less the polygons that are on
it, which are done. With the same cost, the plane of the first polygon wins, so
the same list gives always the same tree.

The tolerance is the one of `BinarySpacePartitionCell`. Polygons nearer than it
to one plane have the same one, and it is the plane of the largest of them,
because the one of a small polygon is less exact.
*/
export class BinarySpacePartitionPolygonBuilder {
    /** The cost of a cut that makes few cells in buildings */
    public static readonly DEFAULT_SPLIT_WEIGHT = 16;

    private static readonly ON = 0;
    private static readonly FRONT = 1;
    private static readonly BACK = 2;
    private static readonly BOTH = 3;
    /** Two normals are the same one when the sine of their angle is less than this */
    private static readonly ANGLE_TOLERANCE = 1.0e-3;

    private readonly domain: AxisAlignedBoundingBox;
    private readonly tolerance: number;
    private readonly splitWeight: number;
    private readonly planes: ArrayList<InfinitePlane>;
    private readonly polygonPlanes: ArrayList<number>;
    // For each node, in the order of their index
    private readonly nodePlanes: ArrayList<number>;
    private readonly nodeChildren: ArrayList<BinarySpacePartitionElement[]>;
    private readonly nodeBounds: ArrayList<AxisAlignedBoundingBox>;
    private readonly leafBounds: ArrayList<AxisAlignedBoundingBox>;
    private readonly leafPolygons: ArrayList<ArrayList<number>>;

    private constructor(domain: AxisAlignedBoundingBox, tolerance: number, splitWeight: number) {
        this.domain = domain;
        this.tolerance = tolerance;
        this.splitWeight = splitWeight;
        this.planes = new ArrayList<InfinitePlane>();
        this.polygonPlanes = new ArrayList<number>();
        this.nodePlanes = new ArrayList<number>();
        this.nodeChildren = new ArrayList<BinarySpacePartitionElement[]>();
        this.nodeBounds = new ArrayList<AxisAlignedBoundingBox>();
        this.leafBounds = new ArrayList<AxisAlignedBoundingBox>();
        this.leafPolygons = new ArrayList<ArrayList<number>>();
    }

    /**
    @param polygons convex and plane, inside of the domain; they can cross each
    other, and be one over the other
    @param domain the space that is divided, with its border out of all of them
    when what is around them has to be a cell
    @param tolerance a positive length
    @param splitWeight the cost of cutting a polygon; `DEFAULT_SPLIT_WEIGHT`
    @throws IllegalArgumentException if the tolerance is not positive, if the
    domain is thinner than it, or with the index of a polygon that has no area,
    is not plane, or goes out of the domain
    */
    /// BORROW: `polygons`: valid during the call.
    public static build(
        polygons: ArrayList<ArrayList<Vector3Dd>>,
        domain: AxisAlignedBoundingBox,
        tolerance: number,
        splitWeight: number,
    ): BinarySpacePartitionSubdivision {
        return new BinarySpacePartitionPolygonBuilder(domain, tolerance, splitWeight).build(polygons);
    }

    private build(polygons: ArrayList<ArrayList<Vector3Dd>>): BinarySpacePartitionSubdivision {
        const whole = new Part(BinarySpacePartitionCell.ofBox(this.domain, this.tolerance), -1, 0);
        if (whole.getCell().isEmpty()) {
            throw new IllegalArgumentException("The domain of a subdivision is thinner than its tolerance");
        }
        this.findPlanes(polygons);
        for (let i = 0; i < polygons.size(); i++) {
            whole.getInner().add(new Fragment(i, polygons.get(i)));
        }

        // The front of each node goes first, and then the nodes have the order of a walk
        const pending = new ArrayList<Part>();
        pending.add(whole);
        while (!pending.isEmpty()) {
            this.divide(pending.remove(pending.size() - 1), pending);
        }
        return new BinarySpacePartitionSubdivision(
            this.makeTree(),
            this.tolerance,
            this.polygonPlanes,
            this.leafPolygons,
        );
    }

    private makeTree(): BinarySpacePartitionTree {
        const tree = new BinarySpacePartitionTree();
        for (let i = 0; i < this.planes.size(); i++) {
            tree.addPlane(this.planes.get(i));
        }
        for (let i = 0; i < this.nodePlanes.size(); i++) {
            tree.addNode(
                this.nodePlanes.get(i),
                this.nodeChildren.get(i)[0]!,
                this.nodeChildren.get(i)[1]!,
                this.nodeBounds.get(i),
            );
        }
        for (let i = 0; i < this.leafBounds.size(); i++) {
            tree.addLeaf(this.leafBounds.get(i));
        }
        tree.finish();
        return tree;
    }

    // Planes
    private static doubleAreaOf(polygon: ArrayList<Vector3Dd>): Vector3Dd {
        let sum = new Vector3Dd();
        for (let i = 2; i < polygon.size(); i++) {
            const first = polygon.get(i - 1).subtract(polygon.get(0));
            sum = sum.add(first.crossProduct(polygon.get(i).subtract(polygon.get(0))));
        }
        return sum;
    }

    /** The plane through the middle of a polygon. Its first component that is not zero is positive */
    private static planeOf(polygon: ArrayList<Vector3Dd>, doubleArea: Vector3Dd): InfinitePlane {
        let normal = doubleArea.normalized();
        for (let i = 0; i < 3; i++) {
            if (JavaMath.abs(normal.component(i)) > BinarySpacePartitionPolygonBuilder.ANGLE_TOLERANCE) {
                normal = normal.component(i) > 0 ? normal : normal.multiply(-1);
                break;
            }
        }
        let middle = new Vector3Dd();
        for (let i = 0; i < polygon.size(); i++) {
            middle = middle.add(polygon.get(i));
        }
        return new InfinitePlane(normal, middle.multiply(1.0 / polygon.size()));
    }

    private findPlanes(polygons: ArrayList<ArrayList<Vector3Dd>>): void {
        const order = new ArrayList<number>();
        const doubleAreas = new ArrayList<Vector3Dd>();
        for (let i = 0; i < polygons.size(); i++) {
            const doubleArea = BinarySpacePartitionPolygonBuilder.doubleAreaOf(polygons.get(i));
            if (!(doubleArea.length() > this.tolerance * this.tolerance)) {
                throw new IllegalArgumentException(JavaString.format("The polygon %d has no area", i).toString());
            }
            doubleAreas.add(doubleArea);
            order.add(i);
            this.polygonPlanes.add(-1);
        }
        // Stable: of the ones with the same area, the first one
        order.sort({
            compare: (first, second) =>
                Double.compare(doubleAreas.get(second).length(), doubleAreas.get(first).length()),
        });
        for (let i = 0; i < order.size(); i++) {
            const polygon = order.get(i);
            this.polygonPlanes.set(polygon, this.findPlane(polygon, polygons.get(polygon), doubleAreas.get(polygon)));
        }
    }

    private findPlane(polygon: number, corners: ArrayList<Vector3Dd>, doubleArea: Vector3Dd): number {
        const normal = doubleArea.normalized();
        for (let i = 0; i < this.planes.size(); i++) {
            if (
                this.planes.get(i).getCoefficients().crossProduct(normal).length() <
                    BinarySpacePartitionPolygonBuilder.ANGLE_TOLERANCE &&
                this.sideOf(corners, this.planes.get(i)) === BinarySpacePartitionPolygonBuilder.ON
            ) {
                return i;
            }
        }
        const plane = BinarySpacePartitionPolygonBuilder.planeOf(corners, doubleArea);
        if (this.sideOf(corners, plane) !== BinarySpacePartitionPolygonBuilder.ON) {
            throw new IllegalArgumentException(JavaString.format("The polygon %d is not plane", polygon).toString());
        }
        for (let i = 0; i < corners.size(); i++) {
            for (let axis = 0; axis < 3; axis++) {
                if (
                    corners.get(i).component(axis) < this.domain.getMin().component(axis) - this.tolerance ||
                    corners.get(i).component(axis) > this.domain.getMax().component(axis) + this.tolerance
                ) {
                    throw new IllegalArgumentException(
                        JavaString.format("The polygon %d goes out of the domain", polygon).toString(),
                    );
                }
            }
        }
        this.planes.add(plane);
        return this.planes.size() - 1;
    }

    /** `ON`, `FRONT` or `BACK` when all the corners are there, or `BOTH` */
    private sideOf(corners: ArrayList<Vector3Dd>, plane: InfinitePlane): number {
        const normal = plane.getCoefficients();
        const constant = plane.getConstantCoefficient();
        let sides = BinarySpacePartitionPolygonBuilder.ON;
        for (let i = 0; i < corners.size(); i++) {
            const height = corners.get(i).dotProduct(normal) + constant;
            if (height > this.tolerance) {
                sides |= BinarySpacePartitionPolygonBuilder.FRONT;
            } else if (height < -this.tolerance) {
                sides |= BinarySpacePartitionPolygonBuilder.BACK;
            }
        }
        return sides;
    }

    // Division
    private divide(part: Part, pending: ArrayList<Part>): void {
        const candidates = new ArrayList<number>();
        for (let i = 0; i < part.getInner().size(); i++) {
            const plane = this.polygonPlanes.get(part.getInner().get(i).getPolygon());
            if (!candidates.contains(plane)) {
                candidates.add(plane);
            }
        }
        while (!candidates.isEmpty()) {
            const plane = this.takeBest(part, candidates);
            if (!this.crosses(part.getCell(), this.planes.get(plane))) {
                continue;
            }
            const front = part.getCell().cut(this.planes.get(plane), plane, 0);
            const back = part.getCell().cut(this.planes.get(plane), plane, 1);
            if (!front.isEmpty() && !back.isEmpty()) {
                this.split(part, plane, front, back, pending);
                return;
            }
        }
        this.addLeaf(part);
    }

    /** The candidate of the lowest cost, which is not a candidate anymore */
    private takeBest(part: Part, candidates: ArrayList<number>): number {
        let best = 0;
        let leastCost = Double.MAX_VALUE;
        for (let i = 0; i < candidates.size(); i++) {
            const cost = this.costOf(part, candidates.get(i));
            if (cost < leastCost) {
                leastCost = cost;
                best = i;
            }
        }
        return candidates.remove(best);
    }

    private costOf(part: Part, plane: number): number {
        let cuts = 0;
        let done = 0;
        let difference = 0;
        for (let i = 0; i < part.getInner().size(); i++) {
            const fragment = part.getInner().get(i);
            const side =
                this.polygonPlanes.get(fragment.getPolygon()) === plane
                    ? BinarySpacePartitionPolygonBuilder.ON
                    : this.sideOf(fragment.getCorners(), this.planes.get(plane));
            if (side === BinarySpacePartitionPolygonBuilder.ON) {
                done++;
            } else if (side === BinarySpacePartitionPolygonBuilder.BOTH) {
                cuts++;
            } else {
                difference += side === BinarySpacePartitionPolygonBuilder.FRONT ? 1 : -1;
            }
        }
        return this.splitWeight * cuts + JavaMath.abs(difference) - done;
    }

    private crosses(cell: BinarySpacePartitionCell, plane: InfinitePlane): boolean {
        let sides = BinarySpacePartitionPolygonBuilder.ON;
        for (let i = 0; i < cell.getWallCount(); i++) {
            sides |= this.sideOf(cell.getWallPolygon(i), plane);
        }
        return sides === BinarySpacePartitionPolygonBuilder.BOTH;
    }

    private split(
        part: Part,
        plane: number,
        front: BinarySpacePartitionCell,
        back: BinarySpacePartitionCell,
        pending: ArrayList<Part>,
    ): void {
        const node = this.nodePlanes.size();
        this.setChild(part, BinarySpacePartitionElement.ofNode(node));
        this.nodePlanes.add(plane);
        this.nodeChildren.add(new Array<BinarySpacePartitionElement>(2));
        this.nodeBounds.add(part.getCell().getBounds());

        const sides: Part[] = [new Part(front, node, 0), new Part(back, node, 1)];
        for (let i = 0; i < part.getInner().size(); i++) {
            const fragment = part.getInner().get(i);
            const isOn =
                this.polygonPlanes.get(fragment.getPolygon()) === plane ||
                this.sideOf(fragment.getCorners(), this.planes.get(plane)) === BinarySpacePartitionPolygonBuilder.ON;
            for (let side = 0; side < 2; side++) {
                if (isOn) {
                    sides[side]!.getBorder().add(fragment);
                } else {
                    this.clip(fragment, this.planes.get(plane), side, sides[side]!.getInner());
                }
            }
        }
        for (let i = 0; i < part.getBorder().size(); i++) {
            for (let side = 0; side < 2; side++) {
                this.clip(part.getBorder().get(i), this.planes.get(plane), side, sides[side]!.getBorder());
            }
        }
        pending.add(sides[1]!);
        pending.add(sides[0]!);
    }

    /** Adds the part of a fragment at a side of a plane, when it has one */
    private clip(fragment: Fragment, plane: InfinitePlane, side: number, result: ArrayList<Fragment>): void {
        const where = this.sideOf(fragment.getCorners(), plane);
        if (
            where === (side === 0 ? BinarySpacePartitionPolygonBuilder.FRONT : BinarySpacePartitionPolygonBuilder.BACK)
        ) {
            result.add(fragment);
        } else if (where === BinarySpacePartitionPolygonBuilder.BOTH) {
            const sign = side === 0 ? -1 : 1;
            const corners = ReentrantPolygonClipper.clipToHalfSpace(
                fragment.getCorners(),
                plane.getCoefficients().multiply(sign),
                -sign * plane.getConstantCoefficient(),
                this.tolerance,
            );
            if (!corners.isEmpty()) {
                result.add(new Fragment(fragment.getPolygon(), corners));
            }
        }
    }

    /** What still is inside of a leaf has a plane that only touches it, so it is on its walls */
    private addLeaf(part: Part): void {
        this.setChild(part, BinarySpacePartitionElement.ofLeaf(this.leafBounds.size()));
        this.leafBounds.add(part.getCell().getBounds());
        const found = new ArrayList<number>();
        BinarySpacePartitionPolygonBuilder.addPolygons(part.getInner(), found);
        BinarySpacePartitionPolygonBuilder.addPolygons(part.getBorder(), found);
        found.sort({ compare: (first, second) => Integer.compare(first, second) });
        this.leafPolygons.add(found);
    }

    private static addPolygons(fragments: ArrayList<Fragment>, found: ArrayList<number>): void {
        for (let i = 0; i < fragments.size(); i++) {
            if (!found.contains(fragments.get(i).getPolygon())) {
                found.add(fragments.get(i).getPolygon());
            }
        }
    }

    private setChild(part: Part, child: BinarySpacePartitionElement): void {
        if (part.getParentNode() >= 0) {
            this.nodeChildren.get(part.getParentNode())[part.getSide()] = child;
        }
    }
}
