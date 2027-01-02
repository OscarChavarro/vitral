import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { ReentrantPolygonClipper } from "../../geometricProcessing/polygonClippers/convexPolygonClipper/ReentrantPolygonClipper.js";
import { BinarySpacePartitionLeafSet } from "./BinarySpacePartitionLeafSet.js";
import type { _BinarySpacePartitionPortal } from "./_BinarySpacePartitionPortal.js";

/**
The leaves where the lines through one portal go, for
`BinarySpacePartitionReachability`.
Mutable: it lives as long as the search of its portal.
*/
export class _BinarySpacePartitionPortalWalk {
    /** Of the tolerance: what a corner can be at the other side of a plane that separates two polygons */
    private static readonly SLACK = 1.0e-3;

    /// BORROW: of the caller; must outlive this object
    private readonly portals: ArrayList<_BinarySpacePartitionPortal>;
    /// For each leaf, the portals that go out of it
    /// BORROW: of the caller; must outlive this object
    private readonly exits: ArrayList<ArrayList<number>>;
    /// For each portal, the leaves that are not discarded yet
    /// BORROW: of the caller; must outlive this object
    private readonly candidates: ArrayList<BinarySpacePartitionLeafSet>;
    private readonly tolerance: number;
    private readonly reached: BinarySpacePartitionLeafSet;

    public constructor(
        portals: ArrayList<_BinarySpacePartitionPortal>,
        exits: ArrayList<ArrayList<number>>,
        candidates: ArrayList<BinarySpacePartitionLeafSet>,
        tolerance: number,
        leafCount: number,
    ) {
        this.portals = portals;
        this.exits = exits;
        this.candidates = candidates;
        this.tolerance = tolerance;
        this.reached = new BinarySpacePartitionLeafSet(leafCount);
    }

    public getReached(): BinarySpacePartitionLeafSet {
        return this.reached;
    }

    /** Called once */
    public start(portal: number): void {
        const first = this.portals.get(portal);
        this.reached.add(first.getToLeaf());
        this.visit(
            first,
            first.getToLeaf(),
            first.getCorners(),
            new ArrayList<Vector3Dd>(),
            this.candidates.get(portal),
        );
    }

    /**
    Goes on from a leaf
    @param source what is left of the first portal
    @param previous what is left of the portal where the lines entered; without corners when it is the first one
    @param possible the leaves that can be after the portals that were crossed
    */
    private visit(
        first: _BinarySpacePartitionPortal,
        leaf: number,
        source: ArrayList<Vector3Dd>,
        previous: ArrayList<Vector3Dd>,
        possible: BinarySpacePartitionLeafSet,
    ): void {
        const leafExits = this.exits.get(leaf);
        for (let i = 0; i < leafExits.size(); i++) {
            const next = this.portals.get(leafExits.get(i));
            if (!possible.contains(next.getToLeaf())) {
                continue;
            }
            const rest = new BinarySpacePartitionLeafSet(possible);
            rest.retainAll(this.candidates.get(leafExits.get(i)));
            if (this.reached.containsAll(rest)) {
                // No new leaf that way
                continue;
            }
            let target = ReentrantPolygonClipper.clipToHalfSpace(
                next.getCorners(),
                first.getNormal().multiply(-1),
                -first.getDistance(),
                this.tolerance,
            );
            if (target.isEmpty()) {
                continue;
            }
            let start = ReentrantPolygonClipper.clipToHalfSpace(
                source,
                next.getNormal(),
                next.getDistance(),
                this.tolerance,
            );
            if (start.isEmpty()) {
                continue;
            }
            if (!previous.isEmpty()) {
                target = this.clipToLines(start, previous, target);
                if (target.isEmpty()) {
                    continue;
                }
                start = this.clipToLines(target, previous, start);
                if (start.isEmpty()) {
                    continue;
                }
            }
            this.reached.add(next.getToLeaf());
            this.visit(first, next.getToLeaf(), start, target, rest);
        }
    }

    /** The part of the target where the lines from the source through the middle can arrive */
    private clipToLines(
        source: ArrayList<Vector3Dd>,
        middle: ArrayList<Vector3Dd>,
        target: ArrayList<Vector3Dd>,
    ): ArrayList<Vector3Dd> {
        return this.clipToSeparators(middle, source, 1, this.clipToSeparators(source, middle, -1, target));
    }

    /**
    Cuts the target by the planes through an edge of one polygon and a corner of the other that have
    one polygon at each side
    @param side where the target is: 1 for the side of the polygon of the edges, -1 for the one of the corners
    */
    private clipToSeparators(
        edges: ArrayList<Vector3Dd>,
        corners: ArrayList<Vector3Dd>,
        side: number,
        target: ArrayList<Vector3Dd>,
    ): ArrayList<Vector3Dd> {
        let rest = target;
        for (let i = 0; i < edges.size(); i++) {
            const start = edges.get(i);
            const edge = edges.get((i + 1) % edges.size()).subtract(start);
            for (let j = 0; j < corners.size() && !rest.isEmpty(); j++) {
                const cross = edge.crossProduct(corners.get(j).subtract(start));
                const length = cross.length();
                if (length <= this.tolerance * edge.length()) {
                    // The corner is on the line of the edge
                    continue;
                }
                let normal = cross.multiply(1 / length);
                let distance = normal.dotProduct(start);
                const edgesSide = this.getSideOf(edges, normal, distance);
                if (edgesSide === 0 || this.getSideOf(corners, normal, distance) !== -edgesSide) {
                    continue;
                }
                // To the half-space where n . p <= d is the side of the target
                normal = normal.multiply(-side * edgesSide);
                distance *= -side * edgesSide;
                if (this.isOver(rest, normal, distance)) {
                    rest = ReentrantPolygonClipper.clipToHalfSpace(rest, normal, distance, this.tolerance);
                }
            }
        }
        return rest;
    }

    /** Something of a polygon is farther than the tolerance from the half-space n . p <= d */
    private isOver(polygon: ArrayList<Vector3Dd>, normal: Vector3Dd, distance: number): boolean {
        for (let i = 0; i < polygon.size(); i++) {
            if (polygon.get(i).dotProduct(normal) - distance > this.tolerance) {
                return true;
            }
        }
        return false;
    }

    /** 1 or -1 for the side of a plane that has all of a polygon; 0 when it is at both, or on the plane */
    private getSideOf(polygon: ArrayList<Vector3Dd>, normal: Vector3Dd, distance: number): number {
        let lowest = 0;
        let highest = 0;
        for (let i = 0; i < polygon.size(); i++) {
            const height = polygon.get(i).dotProduct(normal) - distance;
            lowest = height < lowest ? height : lowest;
            highest = height > highest ? height : highest;
        }
        const slack = _BinarySpacePartitionPortalWalk.SLACK * this.tolerance;
        if (highest > slack) {
            return lowest >= -slack ? 1 : 0;
        }
        return lowest < -slack ? -1 : 0;
    }
}
