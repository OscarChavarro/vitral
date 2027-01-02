import {
    ArrayList,
    AxisAlignedBoundingBox,
    BinarySpacePartitionCell,
    BinarySpacePartitionElement,
    BinarySpacePartitionTree,
    InfinitePlane,
    ReentrantPolygonClipper,
    Vector3Dd,
} from "@vitral/base";
import type { CellKind, DivisionCounts, DivisionFile, DivisionSettings } from "./InteriorTypes";

/** A flat convex polygon */
export interface CellFace {
    readonly points: readonly Vector3Dd[];
    readonly normal: Vector3Dd;
}

/** The space of an environment in convex cells, as `bsp.json` has it, for who looks at it */
export class DividedSpace {
    private readonly tree = new BinarySpacePartitionTree();
    private readonly cells = new Map<number, BinarySpacePartitionCell>();

    public constructor(private readonly file: DivisionFile) {
        for (const [a, b, c, d] of file.planes) {
            this.tree.addPlane(new InfinitePlane(a, b, c, d));
        }
        const bounds: AxisAlignedBoundingBox[] = [];
        const boundsOf = (code: number): AxisAlignedBoundingBox =>
            code >= 0 ? bounds[code] : DividedSpace.boxOf(file.leaves[-1 - code].bounds);
        // The children of a node are after it
        for (let i = file.nodes.length - 1; i >= 0; i--) {
            const [, front, back] = file.nodes[i];
            bounds[i] = boundsOf(front).enclosing(boundsOf(back));
        }
        file.nodes.forEach(([plane, front, back], i) =>
            this.tree.addNode(plane, DividedSpace.elementOf(front), DividedSpace.elementOf(back), bounds[i]),
        );
        file.leaves.forEach((leaf) => this.tree.addLeaf(DividedSpace.boxOf(leaf.bounds)));
        this.tree.finish();
    }

    public static read(bytes: Uint8Array): DividedSpace {
        return new DividedSpace(JSON.parse(new TextDecoder().decode(bytes)) as DivisionFile);
    }

    public getTree(): BinarySpacePartitionTree {
        return this.tree;
    }

    public getCounts(): DivisionCounts {
        return this.file.counts;
    }

    public getSettings(): DivisionSettings {
        return this.file.settings;
    }

    public getKind(leaf: number): CellKind {
        return this.file.leaves[leaf].kind;
    }

    /** The middle of all the space */
    public getMiddle(): Vector3Dd {
        return this.tree.getBounds(this.tree.getRoot()).centroid();
    }

    /** @returns null for a point out of the space that was divided */
    public findLeaf(point: Vector3Dd): number | null {
        const box = this.tree.getBounds(this.tree.getRoot());
        const isInside = [0, 1, 2].every(
            (axis) =>
                point.component(axis) >= box.getMin().component(axis) &&
                point.component(axis) <= box.getMax().component(axis),
        );
        return isInside ? this.tree.findLeaf(point) : null;
    }

    public getVolume(leaf: number): number {
        return this.cellOf(leaf).getVolume();
    }

    public listWalls(leaf: number): readonly CellFace[] {
        const cell = this.cellOf(leaf);
        return Array.from({ length: cell.getWallCount() }, (_, i) => ({
            points: DividedSpace.pointsOf(cell.getWallPolygon(i)),
            normal: cell.getWallNormal(i),
        }));
    }

    /** What the cell has of the surfaces of the building and of the furniture: the rest of its walls are open */
    public listSurfaces(leaf: number): readonly CellFace[] {
        const { polygons, planes, tolerance } = this.file;
        const walls = this.listWalls(leaf);
        return this.file.leaves[leaf].polygons.flatMap((index) => {
            const [a, b, c] = planes[polygons[index].plane];
            let part = new ArrayList<Vector3Dd>();
            polygons[index].corners.forEach(([x, y, z]) => part.add(new Vector3Dd(x, y, z)));
            for (const { points, normal } of walls) {
                part = ReentrantPolygonClipper.clipToHalfSpace(part, normal, points[0].dotProduct(normal), tolerance);
            }
            return part.size() === 0 ? [] : [{ points: DividedSpace.pointsOf(part), normal: new Vector3Dd(a, b, c) }];
        });
    }

    /** The ids of the elements whose surfaces are in the walls of a cell */
    public listElements(leaf: number): readonly string[] {
        const surfaces = this.file.leaves[leaf].polygons.flatMap((index) => this.file.polygons[index].surfaces);
        return [...new Set(surfaces.map(({ element }) => element))];
    }

    /** The plane of a node, as far as it divides */
    public getSection(node: number): CellFace {
        const element = BinarySpacePartitionElement.ofNode(node);
        const plane = this.tree.getPlaneOf(element);
        const cell = BinarySpacePartitionCell.ofElement(this.tree, element, this.file.tolerance);
        return { points: DividedSpace.pointsOf(cell.getSection(plane)), normal: plane.getCoefficients() };
    }

    /** The walls of all that is at a side of a node: 0 for its front, 1 for its back */
    public listWallsOfSide(node: number, side: number): readonly CellFace[] {
        const child = this.tree.getChild(BinarySpacePartitionElement.ofNode(node), side);
        const cell = BinarySpacePartitionCell.ofElement(this.tree, child, this.file.tolerance);
        return Array.from({ length: cell.getWallCount() }, (_, i) => ({
            points: DividedSpace.pointsOf(cell.getWallPolygon(i)),
            normal: cell.getWallNormal(i),
        }));
    }

    private cellOf(leaf: number): BinarySpacePartitionCell {
        let cell = this.cells.get(leaf);
        if (cell === undefined) {
            const element = BinarySpacePartitionElement.ofLeaf(leaf);
            cell = BinarySpacePartitionCell.ofElement(this.tree, element, this.file.tolerance);
            this.cells.set(leaf, cell);
        }
        return cell;
    }

    private static pointsOf(list: ArrayList<Vector3Dd>): readonly Vector3Dd[] {
        return Array.from({ length: list.size() }, (_, i) => list.get(i));
    }

    private static elementOf(code: number): BinarySpacePartitionElement {
        return code >= 0 ? BinarySpacePartitionElement.ofNode(code) : BinarySpacePartitionElement.ofLeaf(-1 - code);
    }

    private static boxOf(numbers: readonly number[]): AxisAlignedBoundingBox {
        return new AxisAlignedBoundingBox(
            new Vector3Dd(numbers[0], numbers[1], numbers[2]),
            new Vector3Dd(numbers[3], numbers[4], numbers[5]),
        );
    }
}
