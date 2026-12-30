import { Surface } from "../Surface.js";
import { _Polygon2DContour } from "./_Polygon2DContour.js";
import { BinaryTreeNode } from "../../../../common/dataStructures/BinaryTreeNode.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { GeometryBounds } from "../../element/GeometryBounds.js";
import type { Ray } from "../../element/Ray.js";
import type { RayHit } from "../../element/RayHit.js";
import type { Vertex2D } from "../../element/Vertex2D.js";
import { Double } from "../../../../../../java/lang/Double.js";
import { Collections } from "../../../../../../java/util/Collections.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";

/**
Planar polygon made of contours. Java's `List<_Polygon2DContour> loops` (an
`ArrayList`) is an array here.
*/
export class Polygon2D extends Surface<Ray, RayHit> {
    /// OWN: elements are part of this object until `Polygon2D.eraseLastLoop`
    private loops: _Polygon2DContour[];
    /// ARENA: contour of `loops`, null when there is none; released with this polygon
    private currentLoopRef!: _Polygon2DContour;

    // headNode is the head node of the n-ary tree codified in a binary tree
    // in left child-right sibling way.
    /// OWN: root of the tree; held until `Polygon2D.setHeadNode`
    private headNode: BinaryTreeNode<_Polygon2DContour | null> | null = null;

    public constructor() {
        super();
        this.loops = [];
        this.nextLoop();
    }

    public addVertex(x: number, y: number): void;
    public addVertex(x: number, y: number, r: number, g: number, b: number): void;
    public addVertex(x: number, y: number, r?: number, g?: number, b?: number): void {
        if (r === undefined) {
            this.currentLoopRef.addVertex(x, y);
            return;
        }
        this.currentLoopRef.addVertex(x, y, r, g!, b!);
    }

    public pushVertex(x: number, y: number): void {
        this.currentLoopRef.pushVertex(x, y);
    }

    public nextLoop(): void {
        this.currentLoopRef = new _Polygon2DContour();
        this.loops.push(this.currentLoopRef);
    }

    public eraseLastLoop(): void {
        let i: number;
        /// BORROW: element of `loops`; valid in this function
        let loopRef: _Polygon2DContour;

        if (this.loops.length > 1) {
            // Remove also the holes of that loop. LRR.
            for (i = 0; i < this.loops.length; ++i) {
                loopRef = this.loops[i]!;
                if (loopRef.getExteriorContour() === this.loops[this.loops.length - 1]) {
                    this.loops.splice(i, 1);
                    --i;
                }
            }
            if (this.loops.length > 1) {
                this.loops.splice(this.loops.length - 1, 1);
                this.currentLoopRef = this.loops[this.loops.length - 1]!;
            }
            // Rebuild the n-ary tree codified in a binary tree.
            this.classifyContourHoles();
        }
    }

    public invert(): void {
        /// BORROW: element of `loops`; valid in this function
        for (const p2DContourRef of this.loops) {
            Collections.reverse(p2DContourRef.getVertices());
        }
    }

    public override getBounds(result: GeometryBounds): void {
        let minX = 0,
            minY = 0,
            minZ = 0,
            maxX = 0,
            maxY = 0,
            maxZ = 0;
        let first = true;
        for (let i = 0; i < this.loops.length; i++) {
            for (let j = 0; j < this.loops[i]!.getVertices().length; j++) {
                const v = this.loops[i]!.getVertices()[j]!;
                const x = v.getX();
                const y = v.getY();
                const z = 0;
                if (!Double.isFinite(x) || !Double.isFinite(y) || !Double.isFinite(z)) {
                    result.setIndeterminate();
                    return;
                }
                if (first) {
                    minX = maxX = x;
                    minY = maxY = y;
                    minZ = maxZ = z;
                    first = false;
                }
                minX = JavaMath.min(minX, x);
                minY = JavaMath.min(minY, y);
                minZ = JavaMath.min(minZ, z);
                maxX = JavaMath.max(maxX, x);
                maxY = JavaMath.max(maxY, y);
                maxZ = JavaMath.max(maxZ, z);
            }
        }
        if (first) {
            result.setEmpty();
        } else {
            result.setFinite(new Vector3Dd(minX, minY, minZ), new Vector3Dd(maxX, maxY, maxZ));
        }
    }

    /**
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    /// OWN (return): new object; the caller owns it
    public override getMinMax(): number[] {
        let v: Vertex2D;
        let i: number;
        let j: number;

        /// OWN: returned to the caller
        const minMax: number[] = [0, 0, 0, 0, 0, 0];
        let minX = Double.MAX_VALUE;
        let minY = Double.MAX_VALUE;
        let maxX = -Double.MAX_VALUE;
        let maxY = -Double.MAX_VALUE;

        for (i = 0; i < this.loops.length; i++) {
            for (j = 0; j < this.loops[i]!.getVertices().length; j++) {
                v = this.loops[i]!.getVertices()[j]!;
                if (v.getX() > maxX) {
                    maxX = v.getX();
                }
                if (v.getX() < minX) {
                    minX = v.getX();
                }
                if (v.getY() > maxY) {
                    maxY = v.getY();
                }
                if (v.getY() < minY) {
                    minY = v.getY();
                }
            }
        }
        minMax[0] = minX;
        minMax[1] = minY;
        minMax[2] = 0;
        minMax[3] = maxX;
        minMax[4] = maxY;
        minMax[5] = 0;
        return minMax;
    }

    /** Java overload `doIntersectionFirstHit(Ray)` returns null; the other false. */
    /// OWN (return): new object; the caller owns it
    public doIntersectionFirstHit(inOutRay: Ray): Ray | null;
    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit): boolean;
    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit | null): boolean;
    public override doIntersectionFirstHit(_inRay: Ray, outHitRef?: RayHit | null): Ray | null | boolean {
        if (outHitRef === undefined) {
            return null;
        }
        return false;
    }

    /// BORROW: `_outDataRef`: valid during the call
    public override doExtraInformation(_inRay: Ray, _intT: number, _outDataRef: RayHit): void {}

    /**
     * @return the headNode
     */
    /// ARENA (return): node of the tree of contours; released with the tree
    public getHeadNode(): BinaryTreeNode<_Polygon2DContour | null> | null {
        return this.headNode;
    }

    /**
     * @param headNode the headNode to set
     */
    /// OWN: `headNode`: ownership passes to this object; the previous tree is released here
    public setHeadNode(headNode: BinaryTreeNode<_Polygon2DContour | null> | null): void {
        this.headNode = headNode;
    }

    // Contour classification, moved here from the removed PolygonProcessor as
    // cpp did (Polygon2D::classifyContourHoles / isPointInsideContour). The
    // Java bodies are the original algorithm (n-ary contour tree, EPSILON
    // boundary band) that the cpp version simplifies; they are kept as they were.
    private static readonly EPSILON = 1e-18;

    public classifyContourHoles(): void {
        /// BORROW: this object; valid in this function
        const polygonRef: Polygon2D = this;
        let i: number;
        let j: number;
        /// BORROW: element of `polygonRef.loops`; valid in this function
        let p2DContourRef: _Polygon2DContour;
        /// BORROW: element of `polygonRef.loops`; valid in this function
        let p2DContourTestRef: _Polygon2DContour;

        // Clear temporary tree flags.
        for (i = 0; i < polygonRef.loops.length; ++i) {
            p2DContourRef = polygonRef.loops[i]!;
            // Indicates that the contour is in the binary tree.
            p2DContourRef.setFleetingFlag(false);
            // The contour could be a hole in a previous classification.
            p2DContourRef.setExteriorContour(null);
        }

        // Head node contains no data.
        polygonRef.setHeadNode(new BinaryTreeNode<_Polygon2DContour | null>(null));

        const tempList: _Polygon2DContour[] = [];
        // Fill tempList and create the binary tree.
        for (i = 0; i < polygonRef.loops.length; ++i) {
            p2DContourRef = polygonRef.loops[i]!;
            if (p2DContourRef.isFleetingFlag()) {
                // Already in the tree, with one of the contours it contains.
                continue;
            }
            tempList.length = 0;
            tempList.push(p2DContourRef);
            for (j = i + 1; j < polygonRef.loops.length; ++j) {
                p2DContourTestRef = polygonRef.loops[j]!;
                if (!p2DContourTestRef.isFleetingFlag()) {
                    // If p2DContourTest is not in the binary tree:
                    if (
                        Polygon2D.isContourInsideContour(p2DContourRef.getVertices(), p2DContourTestRef.getVertices())
                    ) {
                        tempList.push(p2DContourTestRef);
                    }
                }
            }
            // Sorts in descending order (Collections.reverseOrder()).
            Collections.sort(tempList, { compare: (a: _Polygon2DContour, b: _Polygon2DContour) => b.compareTo(a) });
            Polygon2D.insertListInBinaryTree(tempList, polygonRef.getHeadNode()!);
        }
    }

    /// BORROW: `headNodeRef`: valid during the call
    private static insertListInBinaryTree(
        list: _Polygon2DContour[],
        headNodeRef: BinaryTreeNode<_Polygon2DContour | null>, // Head node is in the 0 level.
    ): void {
        const levelOfContainingContourNode: number[] = [0];

        if (list.length === 0) return;

        /// BORROW: element of `list`; valid in this function
        const p2DContourRef = list[0]!;
        /// BORROW: result of `Polygon2D.findContainingContourNode`; valid in this function
        const containingContourNodeRef = Polygon2D.findContainingContourNode(
            p2DContourRef,
            headNodeRef,
            levelOfContainingContourNode,
        );
        Polygon2D.insertListInBinaryTreeNode(list, containingContourNodeRef!, levelOfContainingContourNode[0]!);
    }

    /// BORROW: `containingListNodeRef`: valid during the call
    private static insertListInBinaryTreeNode(
        list: _Polygon2DContour[],
        containingListNodeRef: BinaryTreeNode<_Polygon2DContour | null>,
        levelOfContainingContourNode: number,
    ): void {
        let i: number;
        /// ARENA: node of the tree of contours, made here when it is missing; released with the tree
        let childRef: BinaryTreeNode<_Polygon2DContour | null> | null;
        /// ARENA: node of the tree of contours; released with the tree
        let lastChildRef: BinaryTreeNode<_Polygon2DContour | null> | null = null;
        /// BORROW: element of `list`; valid in this function
        let p2DContourRef: _Polygon2DContour;
        let levelOfNode: number;

        levelOfNode = levelOfContainingContourNode + 1;
        if (levelOfNode % 2 === 0) list[0]!.setExteriorContour(containingListNodeRef.getData());

        // Find the last child of the node and add a new one.
        childRef = containingListNodeRef.getChild();
        if (childRef === null) {
            lastChildRef = new BinaryTreeNode<_Polygon2DContour | null>(list[0]!);
            containingListNodeRef.setChild(lastChildRef);
        } else {
            while (childRef !== null) {
                lastChildRef = childRef;
                childRef = childRef.getSibling();
            }
            childRef = new BinaryTreeNode<_Polygon2DContour | null>(list[0]!);
            if (lastChildRef !== null) {
                lastChildRef.setSibling(childRef);
            }
            lastChildRef = childRef;
        }
        // Indicates that the contour is in the binary tree.
        list[0]!.setFleetingFlag(true);

        // Fill the binary tree with the rest of elements of list.
        for (i = 1; i < list.length; ++i) {
            ++levelOfNode;
            p2DContourRef = list[i]!;
            if (levelOfNode % 2 === 0) {
                // Is a hole.
                p2DContourRef.setExteriorContour(lastChildRef.getData());
            }
            childRef = new BinaryTreeNode<_Polygon2DContour | null>(p2DContourRef);
            lastChildRef.setChild(childRef);
            childRef.getData()!.setFleetingFlag(true);
            lastChildRef = childRef;
        }
    }

    /**
     * Finds the contour node that contains the p2DContour in the binary tree
     * represented by headNode.
     * @param levelOfContainingContourNode is zero based. This array contains one element.
     */
    /// BORROW: `p2DContourRef`, `headNodeRef`: valid during the call
    private static findContainingContourNode(
        p2DContourRef: _Polygon2DContour,
        headNodeRef: BinaryTreeNode<_Polygon2DContour | null> | null,
        levelOfContainingContourNode: number[],
    ): BinaryTreeNode<_Polygon2DContour | null> | null {
        let isTheContainingContourNode: boolean;
        /// BORROW: result of `BinaryTreeNode.getChild`, result of `BinaryTreeNode.getSibling`; valid in this function
        let childRef: BinaryTreeNode<_Polygon2DContour | null> | null;
        levelOfContainingContourNode[0] = 0;

        while (headNodeRef !== null) {
            childRef = headNodeRef.getChild();
            isTheContainingContourNode = true;
            while (childRef !== null) {
                if (Polygon2D.isContourInsideContour(p2DContourRef.getVertices(), childRef.getData()!.getVertices())) {
                    isTheContainingContourNode = false;
                    headNodeRef = childRef;
                    ++levelOfContainingContourNode[0]!;
                    break;
                }
                childRef = childRef.getSibling();
            }
            if (isTheContainingContourNode) return headNodeRef;
        }
        // Reaches here only if headNode == null.
        return headNodeRef;
    }

    /**
     * Test if the contour is inside the polygon. This function assumes that
     * the contour is fully inside or fully outside.
     */
    private static isContourInsideContour(contour: Vertex2D[], mainPolygon: Vertex2D[]): boolean {
        let i: number;
        let point: Vertex2D;
        let result: number;

        for (i = 0; i < contour.length; ++i) {
            point = contour[i]!;
            result = Polygon2D.isPointInsideContour(point, mainPolygon);
            if (result === 1) return true;
            if (result === -1) return false;
            // If result equals 0 the point is in the contour of the mainPolygon,
            // the search continues.
        }
        // If every point is in the contour of the mainPolygon. Note that in this
        // case the contour can be anywhere(inside, outside, intersecting).
        return false;
    }

    /* Function isPointInPolygon2D is based on the function developed by W. Randolph
     Franklin:
     http://www.ecse.rpi.edu/Homepages/wrf/Research/Short_Notes/pnpoly.html
     visited on sep 08 2014.
     The part that tests if the point is in de boundary is new.
     (License: see the Java original.)
     */

    /**
     * Test if point is inside, outside or on the boundary of the polygon.
     * @return 1 if the point is inside, -1 if the point is outside, 0 if the
     * point is on the boundary.
     */
    public static isPointInsideContour(point: Vertex2D, polygon: Vertex2D[]): number {
        let i: number;
        let isInside = false;
        let temp: number;
        let polPoint: Vertex2D;
        let polPointNext: Vertex2D;

        const polSize = polygon.length;
        if (polSize < 3) {
            return -1;
        }
        for (i = 0; i < polSize; ++i) {
            polPoint = polygon[i]!;
            if (i === polSize - 1) polPointNext = polygon[0]!;
            else polPointNext = polygon[i + 1]!;
            temp = polPoint.getY() - polPointNext.getY();
            if (Math.abs(temp) < Polygon2D.EPSILON) {
                //Horizontal line.
                if (Math.abs(point.getY() - (polPointNext.getY() + temp / 2)) < Polygon2D.EPSILON) {
                    if ((polPointNext.getX() - point.getX()) * (point.getX() - polPoint.getX()) >= 0) {
                        return 0;
                    }
                }
            }
            if (point.getY() < polPoint.getY() !== point.getY() < polPointNext.getY()) {
                temp =
                    ((polPointNext.getX() - polPoint.getX()) * (point.getY() - polPoint.getY())) /
                        (polPointNext.getY() - polPoint.getY()) +
                    polPoint.getX();
                if (Math.abs(point.getX() - temp) < Polygon2D.EPSILON) {
                    return 0;
                }
                if (point.getX() < temp) {
                    isInside = !isInside;
                }
            }
        }
        if (isInside) {
            return 1;
        } else {
            return -1;
        }
    }

    public getLoops(): _Polygon2DContour[] {
        return this.loops;
    }

    public setLoops(value: _Polygon2DContour[]): void {
        this.loops = value;
    }
}
