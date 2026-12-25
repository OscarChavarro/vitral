import { VSDKFatalException } from "../../../../../common/VSDKFatalException.js";
import { Vector2Dd } from "../../../../../common/linealAlgebra/Vector2Dd.js";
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
        this.visitedTrapezoids = new Int32Array(_Construct.trapezoids.length);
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
        const first = this.vertexChains[v0]!,
            second = this.vertexChains[v1]!;
        if (
            first.getAdjacencySlotCount() >= first.getAdjacentVertexIndices().length ||
            second.getAdjacencySlotCount() >= second.getAdjacentVertexIndices().length ||
            this.nextMonotonePolygonIndex + 1 >= this.monotonePolygonEntryNode.length ||
            this.nextChainNodeIndex + 2 >= this.monotoneChainNodes.length
        ) {
            throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
        }
        const ip = this.findSlot(first, second.getPoint()),
            iq = this.findSlot(second, first.getPoint()),
            created = this.newMonotone();
        const p = first.getChainNodeIndicesByAdjacency()[ip]!,
            q = second.getChainNodeIndicesByAdjacency()[iq]!;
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
        const nf0 = first.getAdjacencySlotCount(),
            nf1 = second.getAdjacencySlotCount();
        first.getAdjacentVertexIndices()[ip] = v1;
        first.getChainNodeIndicesByAdjacency()[nf0] = i;
        first.getAdjacentVertexIndices()[nf0] =
            this.monotoneChainNodes[this.monotoneChainNodes[i]!.getNextNodeIndex()]!.getVertexIndex();
        second.getChainNodeIndicesByAdjacency()[nf1] = j;
        second.getAdjacentVertexIndices()[nf1] = v0;
        first.setAdjacencySlotCount(first.getAdjacencySlotCount() + 1);
        second.setAdjacencySlotCount(second.getAdjacencySlotCount() + 1);
        this.monotonePolygonEntryNode[current] = p;
        this.monotonePolygonEntryNode[created] = i;
        return created;
    }

    public static monotonateTrapezoids(vertexCount: number): number {
        this.prepareTables(vertexCount);
        let startIndex = -1;
        for (let i = 0; i < _Construct.trapezoids.length; i++) {
            const candidate = _Construct.trapezoids[i];
            if (candidate && candidate.insidePolygon() !== 0) {
                startIndex = i;
                break;
            }
        }
        if (startIndex < 0) return 0;
        for (let i = 1; i <= vertexCount; i++) {
            const node = this.monotoneChainNodes[i]!,
                segment = _Construct.segmentAt(i),
                vertex = this.vertexChains[i]!;
            node.setPreviousNodeIndex(segment.getPreviousSegmentIndex());
            node.setNextNodeIndex(segment.getNextSegmentIndex());
            node.setVertexIndex(i);
            vertex.getPoint().set(segment.getStartPoint());
            vertex.getAdjacentVertexIndices()[0] = segment.getNextSegmentIndex();
            vertex.getChainNodeIndicesByAdjacency()[0] = i;
            vertex.setAdjacencySlotCount(1);
        }
        this.nextChainNodeIndex = vertexCount;
        this.nextMonotonePolygonIndex = 0;
        this.monotonePolygonEntryNode[0] = 1;
        const start = _Construct.trapezoidAt(startIndex);
        if (start.getUpperLeftTrapezoidIndex() > 0)
            this.traversePolygon(startIndex, start.getUpperLeftTrapezoidIndex(), this.TR_FROM_UP);
        else if (start.getLowerLeftTrapezoidIndex() > 0)
            this.traversePolygon(startIndex, start.getLowerLeftTrapezoidIndex(), this.TR_FROM_DN);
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
        const trapezoid = _Construct.trapezoidAt(index);
        this.visitedTrapezoids[index] = 1;
        const visit = (polygon: number, next: number, dir: number) => this.visitLater(polygon, next, index, dir);
        const noSplit = () => {
            visit(current, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
            visit(current, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
            visit(current, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
            visit(current, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
        };
        const twoUp = trapezoid.getUpperLeftTrapezoidIndex() > 0 && trapezoid.getUpperRightTrapezoidIndex() > 0;
        const twoDown = trapezoid.getLowerLeftTrapezoidIndex() > 0 && trapezoid.getLowerRightTrapezoidIndex() > 0;
        if (trapezoid.getUpperLeftTrapezoidIndex() <= 0 && trapezoid.getUpperRightTrapezoidIndex() <= 0) {
            if (!twoDown) {
                noSplit();
                return;
            }
            const v0 = _Construct.trapezoidAt(trapezoid.getLowerRightTrapezoidIndex()).getLeftSegmentIndex(),
                v1 = trapezoid.getLeftSegmentIndex();
            if (from === trapezoid.getLowerRightTrapezoidIndex()) {
                const created = this.makeNewMonotonePolygon(current, v1, v0);
                visit(current, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
            } else {
                const created = this.makeNewMonotonePolygon(current, v0, v1);
                visit(current, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
            }
            return;
        }
        if (trapezoid.getLowerLeftTrapezoidIndex() <= 0 && trapezoid.getLowerRightTrapezoidIndex() <= 0) {
            if (!twoUp) {
                noSplit();
                return;
            }
            const v0 = trapezoid.getRightSegmentIndex(),
                v1 = _Construct.trapezoidAt(trapezoid.getUpperLeftTrapezoidIndex()).getRightSegmentIndex();
            if (from === trapezoid.getUpperRightTrapezoidIndex()) {
                const created = this.makeNewMonotonePolygon(current, v1, v0);
                visit(current, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
            } else {
                const created = this.makeNewMonotonePolygon(current, v0, v1);
                visit(current, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
            }
            return;
        }
        if (twoUp && twoDown) {
            const v0 = _Construct.trapezoidAt(trapezoid.getLowerRightTrapezoidIndex()).getLeftSegmentIndex(),
                v1 = _Construct.trapezoidAt(trapezoid.getUpperLeftTrapezoidIndex()).getRightSegmentIndex();
            const right =
                (direction === this.TR_FROM_DN && trapezoid.getLowerRightTrapezoidIndex() === from) ||
                (direction === this.TR_FROM_UP && trapezoid.getUpperRightTrapezoidIndex() === from);
            const created = this.makeNewMonotonePolygon(current, right ? v1 : v0, right ? v0 : v1);
            if (right) {
                visit(current, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                visit(current, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
            } else {
                visit(current, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                visit(current, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
            }
            return;
        }
        if (twoUp) {
            const leftCase = _Construct.equalTo(
                trapezoid.getLowerPoint(),
                _Construct.segmentAt(trapezoid.getLeftSegmentIndex()).getEndPoint(),
            );
            const v0 = leftCase
                ? _Construct.trapezoidAt(trapezoid.getUpperLeftTrapezoidIndex()).getRightSegmentIndex()
                : trapezoid.getRightSegmentIndex();
            const v1 = leftCase
                ? _Construct.segmentAt(trapezoid.getLeftSegmentIndex()).getNextSegmentIndex()
                : _Construct.trapezoidAt(trapezoid.getUpperLeftTrapezoidIndex()).getRightSegmentIndex();
            const comesFromSplitSide =
                direction === this.TR_FROM_UP &&
                (leftCase ? trapezoid.getUpperLeftTrapezoidIndex() : trapezoid.getUpperRightTrapezoidIndex()) === from;
            const created = this.makeNewMonotonePolygon(
                current,
                comesFromSplitSide ? v1 : v0,
                comesFromSplitSide ? v0 : v1,
            );
            if (leftCase) {
                if (comesFromSplitSide) {
                    visit(current, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                    visit(created, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                    visit(created, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                    visit(created, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                } else {
                    visit(current, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                    visit(current, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                    visit(current, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                    visit(created, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                }
            } else if (comesFromSplitSide) {
                visit(current, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
            } else {
                visit(current, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                visit(current, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                visit(current, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
            }
            return;
        }
        if ((trapezoid.getUpperLeftTrapezoidIndex() > 0 || trapezoid.getUpperRightTrapezoidIndex() > 0) && twoDown) {
            const leftCase = _Construct.equalTo(
                trapezoid.getUpperPoint(),
                _Construct.segmentAt(trapezoid.getLeftSegmentIndex()).getStartPoint(),
            );
            const v0 = _Construct.trapezoidAt(trapezoid.getLowerRightTrapezoidIndex()).getLeftSegmentIndex();
            const v1 = leftCase
                ? trapezoid.getLeftSegmentIndex()
                : _Construct.segmentAt(trapezoid.getRightSegmentIndex()).getNextSegmentIndex();
            const splitSide = leftCase
                ? trapezoid.getLowerLeftTrapezoidIndex()
                : trapezoid.getLowerRightTrapezoidIndex();
            const comesFromSplitSide = direction === this.TR_FROM_DN && splitSide === from;
            const reverse = leftCase ? !comesFromSplitSide : comesFromSplitSide;
            const created = this.makeNewMonotonePolygon(current, reverse ? v1 : v0, reverse ? v0 : v1);
            if (leftCase) {
                if (!comesFromSplitSide) {
                    visit(current, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                    visit(current, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                    visit(current, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                    visit(created, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                } else {
                    visit(current, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                    visit(created, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                    visit(created, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                    visit(created, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                }
            } else if (comesFromSplitSide) {
                visit(current, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
                visit(created, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
            } else {
                visit(current, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
                visit(current, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
                visit(current, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
                visit(created, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
            }
            return;
        }
        if (trapezoid.getLeftSegmentIndex() <= 0 || trapezoid.getRightSegmentIndex() <= 0) {
            noSplit();
            return;
        }
        const lowerSplit =
            _Construct.equalTo(
                trapezoid.getUpperPoint(),
                _Construct.segmentAt(trapezoid.getLeftSegmentIndex()).getStartPoint(),
            ) &&
            _Construct.equalTo(
                trapezoid.getLowerPoint(),
                _Construct.segmentAt(trapezoid.getRightSegmentIndex()).getStartPoint(),
            );
        const upperSplit =
            _Construct.equalTo(
                trapezoid.getUpperPoint(),
                _Construct.segmentAt(trapezoid.getRightSegmentIndex()).getEndPoint(),
            ) &&
            _Construct.equalTo(
                trapezoid.getLowerPoint(),
                _Construct.segmentAt(trapezoid.getLeftSegmentIndex()).getEndPoint(),
            );
        if (!lowerSplit && !upperSplit) {
            noSplit();
            return;
        }
        const v0 = lowerSplit
            ? trapezoid.getRightSegmentIndex()
            : _Construct.segmentAt(trapezoid.getRightSegmentIndex()).getNextSegmentIndex();
        const v1 = lowerSplit
            ? trapezoid.getLeftSegmentIndex()
            : _Construct.segmentAt(trapezoid.getLeftSegmentIndex()).getNextSegmentIndex();
        const created = this.makeNewMonotonePolygon(
            current,
            direction === this.TR_FROM_UP ? v1 : v0,
            direction === this.TR_FROM_UP ? v0 : v1,
        );
        if (direction === this.TR_FROM_UP) {
            visit(current, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
            visit(current, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
            visit(created, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
            visit(created, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
        } else {
            visit(current, trapezoid.getLowerRightTrapezoidIndex(), this.TR_FROM_UP);
            visit(current, trapezoid.getLowerLeftTrapezoidIndex(), this.TR_FROM_UP);
            visit(created, trapezoid.getUpperLeftTrapezoidIndex(), this.TR_FROM_DN);
            visit(created, trapezoid.getUpperRightTrapezoidIndex(), this.TR_FROM_DN);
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
