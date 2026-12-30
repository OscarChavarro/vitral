import { VSDKFatalException } from "../../../../../common/VSDKFatalException.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _PlanarPredicates } from "../basicTriangulationRoutines/planar/_PlanarPredicates.js";
import { _Construct } from "./_Construct.js";
import { _MonotoneChainNode } from "./_MonotoneChainNode.js";
import { _VertexChain } from "./_VertexChain.js";

/**
Triangulation of a polygon from its trapezoidation, with the three stages of the
proof of the lemma 1 of [SEID1991].2. The first two are done together: the
trapezoids of the interior are visited from one of them, and a diagonal is added in
each one that has two vertices on its boundary that are not on the same side.
*/
export class _Monotone {
    public static readonly TR_FROM_UP = 1;
    public static readonly TR_FROM_DN = 2;
    public static readonly TRI_LHS = 1;
    public static readonly TRI_RHS = 2;
    private static monotoneChainNodes: _MonotoneChainNode[] = [];
    private static vertexChains: _VertexChain[] = [];
    private static monotonePolygonEntryNode = new Int32Array(0);
    private static visitedTrapezoids = new Int32Array(0);
    private static reflexChain = new Int32Array(0);
    private static readonly pendingTrapezoids: [number, number, number, number][] = [];
    private static nextChainNodeIndex = 0;
    private static nextMonotonePolygonIndex = 0;
    private constructor() {}

    /**
    A polygon with n vertices and h holes has n + 2*h - 2 triangles, so it has
    less than 2*n diagonals. Each diagonal adds one monotone polygon and two
    chain nodes. The vertices are numbered from 1.
    */
    private static prepareTables(n: number): void {
        this.monotoneChainNodes = Array.from({ length: 5 * n + 1 }, () => new _MonotoneChainNode());
        this.vertexChains = Array.from({ length: n + 1 }, () => new _VertexChain());
        this.monotonePolygonEntryNode = new Int32Array(2 * n + 1);
        this.visitedTrapezoids = new Int32Array(_Construct.getTrapezoids().length);
        this.reflexChain = new Int32Array(n + 1);
        this.pendingTrapezoids.length = 0;
    }

    private static newMonotone(): number {
        return ++this.nextMonotonePolygonIndex;
    }
    private static newChainElement(): number {
        return ++this.nextChainNodeIndex;
    }
    /**
    @returns true if the edge from the base to a needs a smaller counterclockwise
    turn than the one to b, to reach the direction of the other point
    */
    private static isCloserEdge(base: Vector2Dd, a: Vector2Dd, b: Vector2Dd, other: Vector2Dd): boolean {
        const isSmallTurnA = _PlanarPredicates.orientation(base, a, other) >= 0;
        const isSmallTurnB = _PlanarPredicates.orientation(base, b, other) >= 0;

        if (isSmallTurnA !== isSmallTurnB) return isSmallTurnA;
        return _PlanarPredicates.orientation(base, b, a) > 0;
    }

    /**
    A vertex with diagonals belongs to several monotone polygons.
    @returns slot of the edge of the vertex that starts the polygon where the
    diagonal to the other point is
    */
    private static findSlot(vertex: _VertexChain, other: Vector2Dd): number {
        let slot = 0;
        for (let i = 1; i < vertex.getAdjacencySlotCount(); i++) {
            if (
                this.isCloserEdge(
                    vertex.getPoint(),
                    this.vertexChains[vertex.getAdjacentVertexIndices()[i]!]!.getPoint(),
                    this.vertexChains[vertex.getAdjacentVertexIndices()[slot]!]!.getPoint(),
                    other,
                )
            ) {
                slot = i;
            }
        }
        return slot;
    }

    private static makeNewMonotonePolygon(current: number, v0: number, v1: number): number {
        if (v0 <= 0 || v1 <= 0) return current;
        /// BORROW: `firstRef`, `secondRef`: element of `vertexChains`; valid in this function
        const firstRef = this.vertexChains[v0]!,
            secondRef = this.vertexChains[v1]!;
        if (
            firstRef.getAdjacencySlotCount() >= firstRef.getAdjacentVertexIndices().length ||
            secondRef.getAdjacencySlotCount() >= secondRef.getAdjacentVertexIndices().length ||
            this.nextMonotonePolygonIndex + 1 >= this.monotonePolygonEntryNode.length ||
            this.nextChainNodeIndex + 2 >= this.monotoneChainNodes.length
        ) {
            throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
        }
        const ip = this.findSlot(firstRef, secondRef.getPoint()),
            iq = this.findSlot(secondRef, firstRef.getPoint()),
            created = this.newMonotone();
        const p = firstRef.getChainNodeIndicesByAdjacency()[ip]!,
            q = secondRef.getChainNodeIndicesByAdjacency()[iq]!;
        const i = this.newChainElement(),
            j = this.newChainElement();
        this.monotoneChainNodes[i]!.setVertexIndex(v0);
        this.monotoneChainNodes[j]!.setVertexIndex(v1);
        this.monotoneChainNodes[i]!.setNextNodeIndex(this.monotoneChainNodes[p]!.getNextNodeIndex());
        this.monotoneChainNodes[this.monotoneChainNodes[p]!.getNextNodeIndex()]!.setPreviousNodeIndex(i);
        this.monotoneChainNodes[i]!.setPreviousNodeIndex(j);
        this.monotoneChainNodes[j]!.setNextNodeIndex(i);
        this.monotoneChainNodes[j]!.setPreviousNodeIndex(this.monotoneChainNodes[q]!.getPreviousNodeIndex());
        this.monotoneChainNodes[this.monotoneChainNodes[q]!.getPreviousNodeIndex()]!.setNextNodeIndex(j);
        this.monotoneChainNodes[p]!.setNextNodeIndex(q);
        this.monotoneChainNodes[q]!.setPreviousNodeIndex(p);
        const nf0 = firstRef.getAdjacencySlotCount(),
            nf1 = secondRef.getAdjacencySlotCount();
        firstRef.getAdjacentVertexIndices()[ip] = v1;
        firstRef.getChainNodeIndicesByAdjacency()[nf0] = i;
        firstRef.getAdjacentVertexIndices()[nf0] =
            this.monotoneChainNodes[this.monotoneChainNodes[i]!.getNextNodeIndex()]!.getVertexIndex();
        secondRef.getChainNodeIndicesByAdjacency()[nf1] = j;
        secondRef.getAdjacentVertexIndices()[nf1] = v0;
        firstRef.setAdjacencySlotCount(firstRef.getAdjacencySlotCount() + 1);
        secondRef.setAdjacencySlotCount(secondRef.getAdjacencySlotCount() + 1);
        this.monotonePolygonEntryNode[current] = p;
        this.monotonePolygonEntryNode[created] = i;
        return created;
    }

    public static monotonateTrapezoids(vertexCount: number): number {
        this.prepareTables(vertexCount);
        let startIndex = -1;
        for (let i = 0; i < _Construct.getTrapezoids().length; i++) {
            /// BORROW: element of `_Construct.getTrapezoids()`; valid in this function
            const candidateRef = _Construct.getTrapezoids()[i];
            if (candidateRef && candidateRef.insidePolygon() !== 0) {
                startIndex = i;
                break;
            }
        }
        if (startIndex < 0) return 0;
        for (let i = 1; i <= vertexCount; i++) {
            /// BORROW: `nodeRef`: element of `monotoneChainNodes`; valid in this function
            /// BORROW: `segmentRef`: result of `_Construct.segmentAt`; valid in this function
            /// BORROW: `vertexRef`: element of `vertexChains`; valid in this function
            const nodeRef = this.monotoneChainNodes[i]!,
                segmentRef = _Construct.segmentAt(i),
                vertexRef = this.vertexChains[i]!;
            nodeRef.setPreviousNodeIndex(segmentRef.getPreviousSegmentIndex());
            nodeRef.setNextNodeIndex(segmentRef.getNextSegmentIndex());
            nodeRef.setVertexIndex(i);
            vertexRef.getPoint().set(segmentRef.getStartPoint());
            vertexRef.getAdjacentVertexIndices()[0] = segmentRef.getNextSegmentIndex();
            vertexRef.getChainNodeIndicesByAdjacency()[0] = i;
            vertexRef.setAdjacencySlotCount(1);
        }
        this.nextChainNodeIndex = vertexCount;
        this.nextMonotonePolygonIndex = 0;
        this.monotonePolygonEntryNode[0] = 1;
        /// ARENA: result of `_Construct.trapezoidAt`; valid in this function
        const startRef = _Construct.trapezoidAt(startIndex);
        if (startRef.getUpperLeftTrapezoidIndex() > 0)
            this.traversePolygon(startIndex, startRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_UP);
        else if (startRef.getLowerLeftTrapezoidIndex() > 0)
            this.traversePolygon(startIndex, startRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_DN);
        return this.newMonotone();
    }

    /**
    The trapezoids are visited in depth, without recursion: the ones that are added
    to the list by a trapezoid are visited in the same order, before the previous
    ones of the list.
    */
    private static traversePolygon(index: number, from: number, direction: number): void {
        this.visitLater(0, index, from, direction);
        let next: [number, number, number, number] | undefined;
        while ((next = this.pendingTrapezoids.pop()) !== undefined) {
            const previousCount = this.pendingTrapezoids.length;
            this.visitTrapezoid(...next);
            this.pendingTrapezoids.push(...this.pendingTrapezoids.splice(previousCount).reverse());
        }
    }

    private static visitLater(current: number, index: number, from: number, direction: number): void {
        if (index > 0 && this.visitedTrapezoids[index] === 0) {
            this.pendingTrapezoids.push([current, index, from, direction]);
        }
    }

    private static visitTrapezoid(current: number, index: number, from: number, direction: number): void {
        if (this.visitedTrapezoids[index] !== 0) return;
        /// BORROW: result of `_Construct.trapezoidAt`; valid in this function
        const trapezoidRef = _Construct.trapezoidAt(index);
        this.visitedTrapezoids[index] = 1;
        const visit = (polygon: number, next: number, dir: number) => this.visitLater(polygon, next, index, dir);
        const noSplit = () => {
            visit(current, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
            visit(current, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
            visit(current, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
            visit(current, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
        };
        const twoUp = trapezoidRef.getUpperLeftTrapezoidIndex() > 0 && trapezoidRef.getUpperRightTrapezoidIndex() > 0;
        const twoDown = trapezoidRef.getLowerLeftTrapezoidIndex() > 0 && trapezoidRef.getLowerRightTrapezoidIndex() > 0;
        if (trapezoidRef.getUpperLeftTrapezoidIndex() <= 0 && trapezoidRef.getUpperRightTrapezoidIndex() <= 0) {
            if (!twoDown) {
                noSplit();
                return;
            }
            const v0 = _Construct.trapezoidAt(trapezoidRef.getLowerRightTrapezoidIndex()).getLeftSegmentIndex(),
                v1 = trapezoidRef.getLeftSegmentIndex();
            if (from === trapezoidRef.getLowerRightTrapezoidIndex()) {
                const created = this.makeNewMonotonePolygon(current, v1, v0);
                visit(current, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
            } else {
                const created = this.makeNewMonotonePolygon(current, v0, v1);
                visit(current, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
            }
            return;
        }
        if (trapezoidRef.getLowerLeftTrapezoidIndex() <= 0 && trapezoidRef.getLowerRightTrapezoidIndex() <= 0) {
            if (!twoUp) {
                noSplit();
                return;
            }
            const v0 = trapezoidRef.getRightSegmentIndex(),
                v1 = _Construct.trapezoidAt(trapezoidRef.getUpperLeftTrapezoidIndex()).getRightSegmentIndex();
            if (from === trapezoidRef.getUpperRightTrapezoidIndex()) {
                const created = this.makeNewMonotonePolygon(current, v1, v0);
                visit(current, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
            } else {
                const created = this.makeNewMonotonePolygon(current, v0, v1);
                visit(current, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
            }
            return;
        }
        if (twoUp && twoDown) {
            const v0 = _Construct.trapezoidAt(trapezoidRef.getLowerRightTrapezoidIndex()).getLeftSegmentIndex(),
                v1 = _Construct.trapezoidAt(trapezoidRef.getUpperLeftTrapezoidIndex()).getRightSegmentIndex();
            const right =
                (direction === this.TR_FROM_DN && trapezoidRef.getLowerRightTrapezoidIndex() === from) ||
                (direction === this.TR_FROM_UP && trapezoidRef.getUpperRightTrapezoidIndex() === from);
            const created = this.makeNewMonotonePolygon(current, right ? v1 : v0, right ? v0 : v1);
            if (right) {
                visit(current, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                visit(current, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
            } else {
                visit(current, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                visit(current, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
            }
            return;
        }
        if (twoUp) {
            const leftCase = _Construct.equalTo(
                trapezoidRef.getLowerPoint(),
                _Construct.segmentAt(trapezoidRef.getLeftSegmentIndex()).getEndPoint(),
            );
            const v0 = leftCase
                ? _Construct.trapezoidAt(trapezoidRef.getUpperLeftTrapezoidIndex()).getRightSegmentIndex()
                : trapezoidRef.getRightSegmentIndex();
            const v1 = leftCase
                ? _Construct.segmentAt(trapezoidRef.getLeftSegmentIndex()).getNextSegmentIndex()
                : _Construct.trapezoidAt(trapezoidRef.getUpperLeftTrapezoidIndex()).getRightSegmentIndex();
            const comesFromSplitSide =
                direction === this.TR_FROM_UP &&
                (leftCase ? trapezoidRef.getUpperLeftTrapezoidIndex() : trapezoidRef.getUpperRightTrapezoidIndex()) ===
                    from;
            const created = this.makeNewMonotonePolygon(
                current,
                comesFromSplitSide ? v1 : v0,
                comesFromSplitSide ? v0 : v1,
            );
            if (leftCase) {
                if (comesFromSplitSide) {
                    visit(current, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                    visit(created, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                    visit(created, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                    visit(created, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                } else {
                    visit(current, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                    visit(current, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                    visit(current, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                    visit(created, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                }
            } else if (comesFromSplitSide) {
                visit(current, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
            } else {
                visit(current, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                visit(current, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                visit(current, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
            }
            return;
        }
        if (
            (trapezoidRef.getUpperLeftTrapezoidIndex() > 0 || trapezoidRef.getUpperRightTrapezoidIndex() > 0) &&
            twoDown
        ) {
            const leftCase = _Construct.equalTo(
                trapezoidRef.getUpperPoint(),
                _Construct.segmentAt(trapezoidRef.getLeftSegmentIndex()).getStartPoint(),
            );
            const v0 = _Construct.trapezoidAt(trapezoidRef.getLowerRightTrapezoidIndex()).getLeftSegmentIndex();
            const v1 = leftCase
                ? trapezoidRef.getLeftSegmentIndex()
                : _Construct.segmentAt(trapezoidRef.getRightSegmentIndex()).getNextSegmentIndex();
            const splitSide = leftCase
                ? trapezoidRef.getLowerLeftTrapezoidIndex()
                : trapezoidRef.getLowerRightTrapezoidIndex();
            const comesFromSplitSide = direction === this.TR_FROM_DN && splitSide === from;
            const reverse = leftCase ? !comesFromSplitSide : comesFromSplitSide;
            const created = this.makeNewMonotonePolygon(current, reverse ? v1 : v0, reverse ? v0 : v1);
            if (leftCase) {
                if (!comesFromSplitSide) {
                    visit(current, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                    visit(current, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                    visit(current, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                    visit(created, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                } else {
                    visit(current, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                    visit(created, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                    visit(created, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                    visit(created, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                }
            } else if (comesFromSplitSide) {
                visit(current, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
            } else {
                visit(current, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                visit(current, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                visit(current, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
            }
            return;
        }
        if (trapezoidRef.getLeftSegmentIndex() <= 0 || trapezoidRef.getRightSegmentIndex() <= 0) {
            noSplit();
            return;
        }
        const lowerSplit =
            _Construct.equalTo(
                trapezoidRef.getUpperPoint(),
                _Construct.segmentAt(trapezoidRef.getLeftSegmentIndex()).getStartPoint(),
            ) &&
            _Construct.equalTo(
                trapezoidRef.getLowerPoint(),
                _Construct.segmentAt(trapezoidRef.getRightSegmentIndex()).getStartPoint(),
            );
        const upperSplit =
            _Construct.equalTo(
                trapezoidRef.getUpperPoint(),
                _Construct.segmentAt(trapezoidRef.getRightSegmentIndex()).getEndPoint(),
            ) &&
            _Construct.equalTo(
                trapezoidRef.getLowerPoint(),
                _Construct.segmentAt(trapezoidRef.getLeftSegmentIndex()).getEndPoint(),
            );
        if (!lowerSplit && !upperSplit) {
            noSplit();
            return;
        }
        const v0 = lowerSplit
            ? trapezoidRef.getRightSegmentIndex()
            : _Construct.segmentAt(trapezoidRef.getRightSegmentIndex()).getNextSegmentIndex();
        const v1 = lowerSplit
            ? trapezoidRef.getLeftSegmentIndex()
            : _Construct.segmentAt(trapezoidRef.getLeftSegmentIndex()).getNextSegmentIndex();
        const created = this.makeNewMonotonePolygon(
            current,
            direction === this.TR_FROM_UP ? v1 : v0,
            direction === this.TR_FROM_UP ? v0 : v1,
        );
        if (direction === this.TR_FROM_UP) {
            visit(current, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
            visit(current, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
            visit(created, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
            visit(created, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
        } else {
            visit(current, trapezoidRef.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
            visit(current, trapezoidRef.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
            visit(created, trapezoidRef.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
            visit(created, trapezoidRef.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
        }
    }

    public static triangulateMonotonePolygons(numberOfVertices: number, count: number, output: number[][]): number {
        output.length = 0;
        for (let i = 0; i < count; i++) {
            let vertexCount = 1,
                processed = false;
            const first = this.monotoneChainNodes[this.monotonePolygonEntryNode[i]!]!.getVertexIndex();
            let yMaximum = new Vector2Dd(this.vertexChains[first]!.getPoint());
            let yMinimum = new Vector2Dd(this.vertexChains[first]!.getPoint());
            let maximumPosition = this.monotonePolygonEntryNode[i]!;
            this.monotoneChainNodes[maximumPosition]!.setMarked(true);
            let p = this.monotoneChainNodes[maximumPosition]!.getNextNodeIndex();
            let vertex: number;
            while ((vertex = this.monotoneChainNodes[p]!.getVertexIndex()) !== first) {
                if (this.monotoneChainNodes[p]!.isMarked()) {
                    processed = true;
                    break;
                }
                this.monotoneChainNodes[p]!.setMarked(true);
                if (_Construct.greaterThan(this.vertexChains[vertex]!.getPoint(), yMaximum)) {
                    yMaximum = new Vector2Dd(this.vertexChains[vertex]!.getPoint());
                    maximumPosition = p;
                }
                if (_Construct.lessThan(this.vertexChains[vertex]!.getPoint(), yMinimum))
                    yMinimum = new Vector2Dd(this.vertexChains[vertex]!.getPoint());
                p = this.monotoneChainNodes[p]!.getNextNodeIndex();
                vertexCount++;
            }
            if (processed) continue;
            if (vertexCount === 3) {
                this.addTriangle(
                    numberOfVertices,
                    this.monotoneChainNodes[p]!.getVertexIndex(),
                    this.monotoneChainNodes[this.monotoneChainNodes[p]!.getNextNodeIndex()]!.getVertexIndex(),
                    this.monotoneChainNodes[this.monotoneChainNodes[p]!.getPreviousNodeIndex()]!.getVertexIndex(),
                    output,
                );
            } else {
                vertex =
                    this.monotoneChainNodes[
                        this.monotoneChainNodes[maximumPosition]!.getNextNodeIndex()
                    ]!.getVertexIndex();
                this.triangulateSinglePolygon(
                    numberOfVertices,
                    maximumPosition,
                    _Construct.equalTo(this.vertexChains[vertex]!.getPoint(), yMinimum) ? this.TRI_LHS : this.TRI_RHS,
                    output,
                );
            }
        }
        return output.length;
    }

    private static addTriangle(numberOfVertices: number, v0: number, v1: number, v2: number, output: number[][]): void {
        if (output.length >= 2 * numberOfVertices) throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
        output.push([v0, v1, v2]);
    }

    /**
    Third stage: one of the two monotone chains of the polygon is a single edge, so
    the convex corners of the other one are cut.
    */
    private static triangulateSinglePolygon(
        vertexCount: number,
        maximumPosition: number,
        side: number,
        output: number[][],
    ): number {
        const reflexChain = this.reflexChain;
        let reflexIndex = 1,
            cursor: number,
            vertex: number,
            end: number;
        if (side === this.TRI_RHS) {
            reflexChain[0] = this.monotoneChainNodes[maximumPosition]!.getVertexIndex();
            cursor = this.monotoneChainNodes[maximumPosition]!.getNextNodeIndex();
            reflexChain[1] = this.monotoneChainNodes[cursor]!.getVertexIndex();
            cursor = this.monotoneChainNodes[cursor]!.getNextNodeIndex();
            vertex = this.monotoneChainNodes[cursor]!.getVertexIndex();
            end =
                this.monotoneChainNodes[
                    this.monotoneChainNodes[maximumPosition]!.getPreviousNodeIndex()
                ]!.getVertexIndex();
            if (end === 0) end = vertexCount;
        } else {
            cursor = this.monotoneChainNodes[maximumPosition]!.getNextNodeIndex();
            reflexChain[0] = this.monotoneChainNodes[cursor]!.getVertexIndex();
            cursor = this.monotoneChainNodes[cursor]!.getNextNodeIndex();
            reflexChain[1] = this.monotoneChainNodes[cursor]!.getVertexIndex();
            cursor = this.monotoneChainNodes[cursor]!.getNextNodeIndex();
            vertex = this.monotoneChainNodes[cursor]!.getVertexIndex();
            end = this.monotoneChainNodes[maximumPosition]!.getVertexIndex();
        }
        while (vertex !== end || reflexIndex > 1) {
            if (reflexIndex >= vertexCount) throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
            if (
                reflexIndex > 0 &&
                _PlanarPredicates.orientation(
                    this.vertexChains[vertex]!.getPoint(),
                    this.vertexChains[reflexChain[reflexIndex - 1]!]!.getPoint(),
                    this.vertexChains[reflexChain[reflexIndex]!]!.getPoint(),
                ) > 0
            ) {
                this.addTriangle(vertexCount, reflexChain[reflexIndex - 1]!, reflexChain[reflexIndex]!, vertex, output);
                reflexIndex--;
            } else {
                reflexChain[++reflexIndex] = vertex;
                cursor = this.monotoneChainNodes[cursor]!.getNextNodeIndex();
                vertex = this.monotoneChainNodes[cursor]!.getVertexIndex();
            }
        }
        if (reflexIndex < 1) throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
        this.addTriangle(vertexCount, reflexChain[reflexIndex - 1]!, reflexChain[reflexIndex]!, vertex, output);
        return 0;
    }
}
