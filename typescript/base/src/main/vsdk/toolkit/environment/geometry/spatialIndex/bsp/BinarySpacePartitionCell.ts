import { IllegalArgumentException } from "../../../../../../java/lang/IllegalArgumentException.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { AxisAlignedBoundingBox } from "../../boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import type { InfinitePlane } from "../../surface/InfinitePlane.js";
import type { BinarySpacePartitionElement } from "./BinarySpacePartitionElement.js";
import type { BinarySpacePartitionTree } from "./BinarySpacePartitionTree.js";
import { _BinarySpacePartitionWall } from "./_BinarySpacePartitionWall.js";

function lengthOfNormal(plane: InfinitePlane): number {
    const length = plane.getCoefficients().length();
    if (!(length > 0)) {
        throw new IllegalArgumentException("A plane without a normal does not divide a cell");
    }
    return length;
}

/**
The convex polyhedron of a part of a `BinarySpacePartitionTree`: what the
planes of a branch leave of the box of its root. The tree has it only
implicitly, and the program makes it when it needs it.

Each wall is a convex polygon, with its corners counterclockwise for who looks
from out of the cell, and the index of the plane of the tree that made it, or
`NO_PLANE` if it is a side of the box.

The tolerance is a length, in the units of the scene. What is nearer than it to
a plane is on the plane, so a plane that only touches a cell does not cut it, and
a wall that is thinner disappears. A cell that is thinner is empty.
Immutable value.
*/
export class BinarySpacePartitionCell {
    /** The plane of the walls that are of the box */
    public static readonly NO_PLANE = -1;

    private readonly tolerance: number;
    private readonly walls: ArrayList<_BinarySpacePartitionWall>;

    private constructor(tolerance: number) {
        this.tolerance = tolerance;
        this.walls = new ArrayList<_BinarySpacePartitionWall>();
        if (!(tolerance > 0)) {
            throw new IllegalArgumentException("The tolerance of a cell is a positive length");
        }
    }

    /** @throws IllegalArgumentException if the tolerance is not positive, as the next one */
    public static ofBox(box: AxisAlignedBoundingBox, tolerance: number): BinarySpacePartitionCell {
        const cell = new BinarySpacePartitionCell(tolerance);
        if (box.extent(0) <= tolerance || box.extent(1) <= tolerance || box.extent(2) <= tolerance) {
            return cell;
        }
        const ends = [box.getMin(), box.getMax()];
        for (let i = 0; i < 6; i++) {
            const axis = i >> 1;
            const across = (axis + 1) % 3;
            const up = (axis + 2) % 3;
            const end = i % 2;
            const polygon = new ArrayList<Vector3Dd>(4);
            for (let k = 0; k < 4; k++) {
                // The other way around in the minimum, which is seen from its other side
                const corner = end === 0 ? 3 - k : k;
                const isAcross = corner === 1 || corner === 2 ? 1 : 0;
                const isUp = corner >= 2 ? 1 : 0;
                polygon.add(
                    ends[end]!.withComponent(across, ends[isAcross]!.component(across)).withComponent(
                        up,
                        ends[isUp]!.component(up),
                    ),
                );
            }
            const sign = end === 0 ? -1 : 1;
            cell.walls.add(
                new _BinarySpacePartitionWall(
                    new Vector3Dd().withComponent(axis, sign),
                    sign * ends[end]!.component(axis),
                    BinarySpacePartitionCell.NO_PLANE,
                    polygon,
                ),
            );
        }
        return cell;
    }

    /**
    What the branch from the root to a node or to a leaf leaves of the box of
    that root. A leaf that several nodes share is not a convex cell: this is the
    part of its parent, and `cut` gives the one of any other node.
    */
    public static ofElement(
        tree: BinarySpacePartitionTree,
        element: BinarySpacePartitionElement,
        tolerance: number,
    ): BinarySpacePartitionCell {
        // From the element to the root
        const path = new ArrayList<BinarySpacePartitionElement>();
        path.add(element);
        for (let node = tree.getParent(element); !node.isNone(); node = tree.getParent(node)) {
            path.add(node);
        }
        let cell = BinarySpacePartitionCell.ofBox(tree.getBounds(path.get(path.size() - 1)), tolerance);
        for (let i = path.size() - 1; i > 0; i--) {
            cell = cell.cut(tree, path.get(i), tree.getChild(path.get(i), 0).equals(path.get(i - 1)) ? 0 : 1);
        }
        return cell;
    }

    /**
    The part of this cell that is at a side of the plane of a node
    @param side 0 for the front of the plane, 1 for its back
    @throws IllegalArgumentException if the plane has no normal, as the next one
    */
    public cut(
        tree: BinarySpacePartitionTree,
        node: BinarySpacePartitionElement,
        side: number,
    ): BinarySpacePartitionCell {
        const plane = tree.getPlaneOf(node);
        // The new wall looks to the side that goes away
        const scale = (side === 0 ? -1 : 1) / lengthOfNormal(plane);
        return this.cutHalfSpace(
            plane.getCoefficients().multiply(scale),
            -scale * plane.getConstantCoefficient(),
            tree.getPlaneIndexOf(node),
        );
    }

    /**
    If a corner is out of the half-space `normal . p <= distance`
    */
    private goesOver(normal: Vector3Dd, distance: number): boolean {
        for (let i = 0; i < this.walls.size(); i++) {
            const polygon = this.walls.get(i).getPolygon();
            for (let k = 0; k < polygon.size(); k++) {
                if (polygon.get(k).dotProduct(normal) > distance + this.tolerance) {
                    return true;
                }
            }
        }
        return false;
    }

    /**
    The part where `normal . p <= distance`
    */
    private cutHalfSpace(normal: Vector3Dd, distance: number, planeIndex: number): BinarySpacePartitionCell {
        if (!this.goesOver(normal, distance)) {
            return this;
        }
        const part = new BinarySpacePartitionCell(this.tolerance);
        for (let i = 0; i < this.walls.size(); i++) {
            const wall = this.walls.get(i);
            const polygon = this.clip(wall.getPolygon(), normal, distance);
            if (!polygon.isEmpty()) {
                part.walls.add(
                    new _BinarySpacePartitionWall(wall.getNormal(), wall.getDistance(), wall.getPlaneIndex(), polygon),
                );
            }
        }
        if (!part.walls.isEmpty()) {
            const section = this.getSectionAt(normal, distance);
            if (!section.isEmpty()) {
                part.walls.add(new _BinarySpacePartitionWall(normal, distance, planeIndex, section));
            }
        }
        // Less than a tetrahedron does not close any space
        if (part.walls.size() < 4) {
            part.walls.clear();
        }
        return part;
    }

    /**
    The part of a plane that is inside, counterclockwise for who looks at its
    front. It has no corners if the plane does not enter the cell
    */
    public getSection(plane: InfinitePlane): ArrayList<Vector3Dd> {
        const scale = 1 / lengthOfNormal(plane);
        return this.getSectionAt(plane.getCoefficients().multiply(scale), -scale * plane.getConstantCoefficient());
    }

    /**
    A square over the plane, larger than the cell, that all the walls cut
    */
    private getSectionAt(normal: Vector3Dd, distance: number): ArrayList<Vector3Dd> {
        let polygon = new ArrayList<Vector3Dd>(4);
        if (this.isEmpty()) {
            return polygon;
        }
        const bounds = this.getBounds();
        const center = bounds.centroid();
        const middle = center.subtract(normal.multiply(center.dotProduct(normal) - distance));
        let axis = 0; // The one that is the farthest from the normal
        for (let i = 1; i < 3; i++) {
            if (JavaMath.abs(normal.component(i)) < JavaMath.abs(normal.component(axis))) {
                axis = i;
            }
        }
        const across = new Vector3Dd()
            .withComponent(axis, 1)
            .crossProduct(normal)
            .normalizedFast()
            .multiply(2 * bounds.getMin().distance(bounds.getMax()));
        const up = normal.crossProduct(across);
        polygon.add(middle.subtract(across).subtract(up));
        polygon.add(middle.add(across).subtract(up));
        polygon.add(middle.add(across).add(up));
        polygon.add(middle.subtract(across).add(up));
        for (let i = 0; i < this.walls.size() && !polygon.isEmpty(); i++) {
            polygon = this.clip(polygon, this.walls.get(i).getNormal(), this.walls.get(i).getDistance());
        }
        return polygon;
    }

    /**
    The part of a convex polygon where `normal . p <= distance`, without corners if
    it is too thin
    */
    private clip(polygon: ArrayList<Vector3Dd>, normal: Vector3Dd, distance: number): ArrayList<Vector3Dd> {
        const kept = new ArrayList<Vector3Dd>(polygon.size() + 1);
        for (let i = 0; i < polygon.size(); i++) {
            const corner = polygon.get(i);
            const next = polygon.get((i + 1) % polygon.size());
            const height = corner.dotProduct(normal) - distance;
            const nextHeight = next.dotProduct(normal) - distance;
            const isInside = height <= this.tolerance;
            if (isInside) {
                kept.add(corner);
            }
            // An edge that ends on the plane has its corner already
            if (isInside !== nextHeight <= this.tolerance && JavaMath.min(height, nextHeight) < -this.tolerance) {
                kept.add(corner.add(next.subtract(corner).multiply(height / (height - nextHeight))));
            }
        }
        const corners = new ArrayList<Vector3Dd>(kept.size());
        for (let i = 0; i < kept.size(); i++) {
            if (kept.get(i).distance(kept.get((i + 1) % kept.size())) > this.tolerance) {
                corners.add(kept.get(i));
            }
        }
        if (corners.size() < 3 || this.isThin(corners)) {
            corners.clear();
        }
        return corners;
    }

    private isThin(polygon: ArrayList<Vector3Dd>): boolean {
        let doubleArea = new Vector3Dd();
        let longest = 0;
        for (let i = 0; i < polygon.size(); i++) {
            const corner = polygon.get(i).subtract(polygon.get(0));
            const next = polygon.get((i + 1) % polygon.size()).subtract(polygon.get(0));
            doubleArea = doubleArea.add(corner.crossProduct(next));
            longest = JavaMath.max(longest, corner.distance(next));
        }
        return doubleArea.length() <= 2 * this.tolerance * longest;
    }

    public isEmpty(): boolean {
        return this.walls.isEmpty();
    }

    public getWallCount(): number {
        return this.walls.size();
    }

    /** The unit normal of a wall, to out of the cell */
    public getWallNormal(wall: number): Vector3Dd {
        return this.walls.get(wall).getNormal();
    }

    public getWallPlaneIndex(wall: number): number {
        return this.walls.get(wall).getPlaneIndex();
    }

    /** The polygon of the wall itself, only to read it */
    public getWallPolygon(wall: number): ArrayList<Vector3Dd> {
        return this.walls.get(wall).getPolygon();
    }

    /** The box around it, or `AxisAlignedBoundingBox.empty()` if it is empty */
    public getBounds(): AxisAlignedBoundingBox {
        let bounds = AxisAlignedBoundingBox.empty();
        for (let i = 0; i < this.walls.size(); i++) {
            const polygon = this.walls.get(i).getPolygon();
            for (let k = 0; k < polygon.size(); k++) {
                bounds = bounds.expandedBy(polygon.get(k));
            }
        }
        return bounds;
    }

    public getVolume(): number {
        let volume = 0;
        // The pyramids from the center of the box to each wall
        const center = this.getBounds().centroid();
        for (let i = 0; i < this.walls.size(); i++) {
            const polygon = this.walls.get(i).getPolygon();
            const first = polygon.get(0).subtract(center);
            for (let k = 1; k + 1 < polygon.size(); k++) {
                volume +=
                    first.dotProduct(
                        polygon
                            .get(k)
                            .subtract(center)
                            .crossProduct(polygon.get(k + 1).subtract(center)),
                    ) / 6;
            }
        }
        return volume;
    }
}
