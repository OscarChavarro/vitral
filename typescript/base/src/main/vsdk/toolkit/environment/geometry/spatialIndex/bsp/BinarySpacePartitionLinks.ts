//= References:                                                             =
//= [FUNK1998] Funkhouser, T.; Carlbom, I.; Elko, G.; Pingali, G.;        =
//=          Sondhi, M.; West, J. "A Beam Tracing Approach to Acoustic    =
//=          Modeling for Interactive Virtual Environments", SIGGRAPH     =
//=          1998.                                                        =

import { IllegalArgumentException } from "../../../../../../java/lang/IllegalArgumentException.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { ReentrantPolygonClipper } from "../../geometricProcessing/polygonClippers/convexPolygonClipper/ReentrantPolygonClipper.js";
import { BinarySpacePartitionCell } from "./BinarySpacePartitionCell.js";
import { BinarySpacePartitionElement } from "./BinarySpacePartitionElement.js";
import { BinarySpacePartitionLink } from "./BinarySpacePartitionLink.js";
import type { BinarySpacePartitionSubdivision } from "./BinarySpacePartitionSubdivision.js";
import type { BinarySpacePartitionTree } from "./BinarySpacePartitionTree.js";
import { _ConvexPolygon } from "./_ConvexPolygon.js";

/** A part of a polygon that is at a wall of a leaf */
type Piece = { readonly corners: ArrayList<Vector3Dd>; readonly leaf: number };

/**
The links between the leaves of a `BinarySpacePartitionTree`: the cell
adjacency graph of [FUNK1998]. The leaves are its nodes, and two of them are
neighbors by each part of the boundary that they share.

The part of the plane of a node that is in its cell goes down its two
subtrees, and what arrives to a leaf at each side is a link. With the polygons
of a `BinarySpacePartitionSubdivision`, each link is divided where a polygon
covers only a part of it. The sides of the domain are not links.

What a link does to who crosses it is data of the program, by its index or by
the ones of its polygons. It does not change after it is made.
*/
export class BinarySpacePartitionLinks {
    private readonly links: ArrayList<BinarySpacePartitionLink>;
    private readonly leafLinks: ArrayList<ArrayList<number>>;

    private constructor(links: ArrayList<BinarySpacePartitionLink>, leafCount: number) {
        this.links = links;
        this.leafLinks = new ArrayList<ArrayList<number>>();
        for (let i = 0; i < leafCount; i++) {
            this.leafLinks.add(new ArrayList<number>());
        }
        for (let i = 0; i < links.size(); i++) {
            this.leafLinks.get(links.get(i).getLeaf(0)).add(i);
            this.leafLinks.get(links.get(i).getLeaf(1)).add(i);
        }
    }

    /**
    The links of the first tree, all of them open
    @param tolerance of the cells, as in `BinarySpacePartitionCell`
    @throws IllegalArgumentException if the tolerance is not positive, or if several nodes share a leaf: it
    is not a convex cell, and a link has to know which part is at its side
    */
    public static ofTree(tree: BinarySpacePartitionTree, tolerance: number): BinarySpacePartitionLinks {
        BinarySpacePartitionLinks.checkLeaves(tree);
        const links = new ArrayList<BinarySpacePartitionLink>();
        BinarySpacePartitionLinks.addLinks(
            tree,
            tree.getRoot(),
            BinarySpacePartitionCell.ofBox(tree.getBounds(tree.getRoot()), tolerance),
            tolerance,
            links,
        );
        return new BinarySpacePartitionLinks(links, tree.getLeafCount());
    }

    /**
    The links of a subdivision, each one open or covered
    @param polygons the ones that its builder received
    @throws IllegalArgumentException if their number is not the one of the subdivision, and as `ofTree`
    */
    /// BORROW: `polygons`: valid during the call.
    public static ofSubdivision(
        subdivision: BinarySpacePartitionSubdivision,
        polygons: ArrayList<ArrayList<Vector3Dd>>,
    ): BinarySpacePartitionLinks {
        if (polygons.size() !== subdivision.getPolygonCount()) {
            throw new IllegalArgumentException("The polygons are not the ones of the subdivision");
        }
        const tree = subdivision.getTree();
        const whole = BinarySpacePartitionLinks.ofTree(tree, subdivision.getTolerance());
        const links = new ArrayList<BinarySpacePartitionLink>();
        for (let i = 0; i < whole.getLinkCount(); i++) {
            BinarySpacePartitionLinks.addParts(whole.getLink(i), subdivision, polygons, links);
        }
        return new BinarySpacePartitionLinks(links, tree.getLeafCount());
    }

    private static checkLeaves(tree: BinarySpacePartitionTree): void {
        const areUsed: boolean[] = new Array<boolean>(tree.getLeafCount()).fill(false);
        for (let i = 0; i < tree.getNodeCount(); i++) {
            for (let side = 0; side < 2; side++) {
                const child = tree.getChild(BinarySpacePartitionElement.ofNode(i), side);
                if (child.isLeaf() && areUsed[child.getIndex()]) {
                    throw new IllegalArgumentException(`Several nodes share the leaf ${child.getIndex()}`);
                }
                if (child.isLeaf()) {
                    areUsed[child.getIndex()] = true;
                }
            }
        }
    }

    private static addLinks(
        tree: BinarySpacePartitionTree,
        element: BinarySpacePartitionElement,
        cell: BinarySpacePartitionCell,
        tolerance: number,
        links: ArrayList<BinarySpacePartitionLink>,
    ): void {
        if (element.isLeaf() || cell.isEmpty()) {
            return;
        }
        const plane = tree.getPlaneOf(element);
        const section = cell.getSection(plane);
        if (!section.isEmpty()) {
            const normal = plane.getCoefficients();
            const front = new ArrayList<Piece>();
            BinarySpacePartitionLinks.addPieces(tree, tree.getChild(element, 0), section, normal, tolerance, front);
            for (let i = 0; i < front.size(); i++) {
                const back = new ArrayList<Piece>();
                BinarySpacePartitionLinks.addPieces(
                    tree,
                    tree.getChild(element, 1),
                    front.get(i).corners,
                    normal.multiply(-1),
                    tolerance,
                    back,
                );
                for (let j = 0; j < back.size(); j++) {
                    links.add(
                        new BinarySpacePartitionLink(
                            back.get(j).corners,
                            element.getIndex(),
                            front.get(i).leaf,
                            back.get(j).leaf,
                            new ArrayList<number>(),
                        ),
                    );
                }
            }
        }
        for (let side = 0; side < 2; side++) {
            BinarySpacePartitionLinks.addLinks(
                tree,
                tree.getChild(element, side),
                cell.cut(tree, element, side),
                tolerance,
                links,
            );
        }
    }

    /**
    Divides a polygon between the leaves of a branch
    @param inside to the side of the polygon where the branch is
    */
    private static addPieces(
        tree: BinarySpacePartitionTree,
        element: BinarySpacePartitionElement,
        polygon: ArrayList<Vector3Dd>,
        inside: Vector3Dd,
        tolerance: number,
        pieces: ArrayList<Piece>,
    ): void {
        if (element.isLeaf()) {
            pieces.add({ corners: polygon, leaf: element.getIndex() });
            return;
        }
        const plane = tree.getPlaneOf(element);
        const length = plane.getCoefficients().length();
        const normal = plane.getCoefficients().multiply(1 / length);
        const distance = -plane.getConstantCoefficient() / length;
        if (BinarySpacePartitionLinks.isOnPlane(polygon, normal, distance, tolerance)) {
            // The part of the other side has no volume here
            BinarySpacePartitionLinks.addPieces(
                tree,
                tree.getChild(element, normal.dotProduct(inside) > 0 ? 0 : 1),
                polygon,
                inside,
                tolerance,
                pieces,
            );
            return;
        }
        const front = ReentrantPolygonClipper.clipToHalfSpace(polygon, normal.multiply(-1), -distance, tolerance);
        const back = ReentrantPolygonClipper.clipToHalfSpace(polygon, normal, distance, tolerance);
        if (!front.isEmpty()) {
            BinarySpacePartitionLinks.addPieces(tree, tree.getChild(element, 0), front, inside, tolerance, pieces);
        }
        if (!back.isEmpty()) {
            BinarySpacePartitionLinks.addPieces(tree, tree.getChild(element, 1), back, inside, tolerance, pieces);
        }
    }

    private static isOnPlane(
        polygon: ArrayList<Vector3Dd>,
        normal: Vector3Dd,
        distance: number,
        tolerance: number,
    ): boolean {
        for (let i = 0; i < polygon.size(); i++) {
            if (JavaMath.abs(polygon.get(i).dotProduct(normal) - distance) > tolerance) {
                return false;
            }
        }
        return true;
    }

    /** Divides a link by the edges of the polygons that are on it */
    private static addParts(
        link: BinarySpacePartitionLink,
        subdivision: BinarySpacePartitionSubdivision,
        polygons: ArrayList<ArrayList<Vector3Dd>>,
        links: ArrayList<BinarySpacePartitionLink>,
    ): void {
        const tree = subdivision.getTree();
        const planeIndex = tree.getPlaneIndexOf(BinarySpacePartitionElement.ofNode(link.getNodeIndex()));
        const normal = tree.getPlane(planeIndex).getCoefficients().normalized();
        const candidates = subdivision.getPolygonsOf(link.getLeaf(0));
        let parts = new ArrayList<BinarySpacePartitionLink>();
        parts.add(link);
        for (let i = 0; i < candidates.size(); i++) {
            const polygon = candidates.get(i);
            if (subdivision.getPlaneIndexOf(polygon) !== planeIndex) {
                continue;
            }
            const divided = new ArrayList<BinarySpacePartitionLink>();
            for (let j = 0; j < parts.size(); j++) {
                BinarySpacePartitionLinks.divide(
                    parts.get(j),
                    polygon,
                    polygons.get(polygon),
                    normal,
                    subdivision.getTolerance(),
                    divided,
                );
            }
            parts = divided;
        }
        links.addAll(parts);
    }

    private static divide(
        link: BinarySpacePartitionLink,
        polygon: number,
        outline: ArrayList<Vector3Dd>,
        normal: Vector3Dd,
        tolerance: number,
        parts: ArrayList<BinarySpacePartitionLink>,
    ): void {
        const outer = new ArrayList<ArrayList<Vector3Dd>>();
        let inner = link.getCorners();
        for (let i = 0; i < outline.size() && !inner.isEmpty(); i++) {
            if (outline.get(i).distance(outline.get((i + 1) % outline.size())) <= tolerance) {
                continue;
            }
            const out = _ConvexPolygon.edgeNormalOf(outline, i, normal);
            const distance = outline.get(i).dotProduct(out);
            const part = ReentrantPolygonClipper.clipToHalfSpace(inner, out.multiply(-1), -distance, tolerance);
            if (!part.isEmpty()) {
                outer.add(part);
            }
            inner = ReentrantPolygonClipper.clipToHalfSpace(inner, out, distance, tolerance);
        }
        if (inner.isEmpty()) {
            // The polygon is out of the link, which stays whole
            parts.add(link);
            return;
        }
        const polygons = new ArrayList<number>(link.getPolygons());
        polygons.add(polygon);
        parts.add(BinarySpacePartitionLinks.withCorners(link, inner, polygons));
        for (let i = 0; i < outer.size(); i++) {
            parts.add(BinarySpacePartitionLinks.withCorners(link, outer.get(i), link.getPolygons()));
        }
    }

    private static withCorners(
        link: BinarySpacePartitionLink,
        corners: ArrayList<Vector3Dd>,
        polygons: ArrayList<number>,
    ): BinarySpacePartitionLink {
        return new BinarySpacePartitionLink(corners, link.getNodeIndex(), link.getLeaf(0), link.getLeaf(1), polygons);
    }

    public getLinkCount(): number {
        return this.links.size();
    }

    public getLink(index: number): BinarySpacePartitionLink {
        return this.links.get(index);
    }

    /** The links of a leaf, from the lowest index: only to be read */
    public getLinksOf(leaf: number): ArrayList<number> {
        return this.leafLinks.get(leaf);
    }

    /** The links that no polygon covers */
    public getOpenLinkCount(): number {
        let count = 0;
        for (let i = 0; i < this.links.size(); i++) {
            count += this.links.get(i).isOpen() ? 1 : 0;
        }
        return count;
    }
}
