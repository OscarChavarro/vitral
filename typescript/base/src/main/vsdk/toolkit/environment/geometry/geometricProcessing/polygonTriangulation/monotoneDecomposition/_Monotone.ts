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
        for (let i = 1; i < vertex.adjacencySlotCount; i++) {
            if (
                this.isCloserEdge(
                    vertex.point,
                    this.vertexChains[vertex.adjacentVertexIndices[i]!]!.point,
                    this.vertexChains[vertex.adjacentVertexIndices[slot]!]!.point,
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
            first.adjacencySlotCount >= first.adjacentVertexIndices.length ||
            second.adjacencySlotCount >= second.adjacentVertexIndices.length ||
            this.nextMonotonePolygonIndex + 1 >= this.monotonePolygonEntryNode.length ||
            this.nextChainNodeIndex + 2 >= this.monotoneChainNodes.length
        ) {
            throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
        }
        const ip = this.findSlot(first, second.point),
            iq = this.findSlot(second, first.point),
            created = this.newMonotone();
        const p = first.chainNodeIndicesByAdjacency[ip]!,
            q = second.chainNodeIndicesByAdjacency[iq]!;
        const i = this.newChainElement(),
            j = this.newChainElement();
        this.monotoneChainNodes[i]!.vertexIndex = v0;
        this.monotoneChainNodes[j]!.vertexIndex = v1;
        this.monotoneChainNodes[i]!.nextNodeIndex = this.monotoneChainNodes[p]!.nextNodeIndex;
        this.monotoneChainNodes[this.monotoneChainNodes[p]!.nextNodeIndex]!.previousNodeIndex = i;
        this.monotoneChainNodes[i]!.previousNodeIndex = j;
        this.monotoneChainNodes[j]!.nextNodeIndex = i;
        this.monotoneChainNodes[j]!.previousNodeIndex = this.monotoneChainNodes[q]!.previousNodeIndex;
        this.monotoneChainNodes[this.monotoneChainNodes[q]!.previousNodeIndex]!.nextNodeIndex = j;
        this.monotoneChainNodes[p]!.nextNodeIndex = q;
        this.monotoneChainNodes[q]!.previousNodeIndex = p;
        const nf0 = first.adjacencySlotCount,
            nf1 = second.adjacencySlotCount;
        first.adjacentVertexIndices[ip] = v1;
        first.chainNodeIndicesByAdjacency[nf0] = i;
        first.adjacentVertexIndices[nf0] =
            this.monotoneChainNodes[this.monotoneChainNodes[i]!.nextNodeIndex]!.vertexIndex;
        second.chainNodeIndicesByAdjacency[nf1] = j;
        second.adjacentVertexIndices[nf1] = v0;
        first.adjacencySlotCount++;
        second.adjacencySlotCount++;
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
            node.previousNodeIndex = segment.previousSegmentIndex;
            node.nextNodeIndex = segment.nextSegmentIndex;
            node.vertexIndex = i;
            vertex.point.set(segment.startPoint);
            vertex.adjacentVertexIndices[0] = segment.nextSegmentIndex;
            vertex.chainNodeIndicesByAdjacency[0] = i;
            vertex.adjacencySlotCount = 1;
        }
        this.nextChainNodeIndex = vertexCount;
        this.nextMonotonePolygonIndex = 0;
        this.monotonePolygonEntryNode[0] = 1;
        const start = _Construct.trapezoidAt(startIndex);
        if (start.upperLeftTrapezoidIndex > 0)
            this.traversePolygon(startIndex, start.upperLeftTrapezoidIndex, this.TR_FROM_UP);
        else if (start.lowerLeftTrapezoidIndex > 0)
            this.traversePolygon(startIndex, start.lowerLeftTrapezoidIndex, this.TR_FROM_DN);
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
            visit(current, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
            visit(current, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
            visit(current, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
            visit(current, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
        };
        const twoUp = trapezoid.upperLeftTrapezoidIndex > 0 && trapezoid.upperRightTrapezoidIndex > 0;
        const twoDown = trapezoid.lowerLeftTrapezoidIndex > 0 && trapezoid.lowerRightTrapezoidIndex > 0;
        if (trapezoid.upperLeftTrapezoidIndex <= 0 && trapezoid.upperRightTrapezoidIndex <= 0) {
            if (!twoDown) {
                noSplit();
                return;
            }
            const v0 = _Construct.trapezoidAt(trapezoid.lowerRightTrapezoidIndex).leftSegmentIndex,
                v1 = trapezoid.leftSegmentIndex;
            if (from === trapezoid.lowerRightTrapezoidIndex) {
                const created = this.makeNewMonotonePolygon(current, v1, v0);
                visit(current, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
                visit(created, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
            } else {
                const created = this.makeNewMonotonePolygon(current, v0, v1);
                visit(current, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
                visit(created, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
            }
            return;
        }
        if (trapezoid.lowerLeftTrapezoidIndex <= 0 && trapezoid.lowerRightTrapezoidIndex <= 0) {
            if (!twoUp) {
                noSplit();
                return;
            }
            const v0 = trapezoid.rightSegmentIndex,
                v1 = _Construct.trapezoidAt(trapezoid.upperLeftTrapezoidIndex).rightSegmentIndex;
            if (from === trapezoid.upperRightTrapezoidIndex) {
                const created = this.makeNewMonotonePolygon(current, v1, v0);
                visit(current, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
                visit(created, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
            } else {
                const created = this.makeNewMonotonePolygon(current, v0, v1);
                visit(current, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
                visit(created, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
            }
            return;
        }
        if (twoUp && twoDown) {
            const v0 = _Construct.trapezoidAt(trapezoid.lowerRightTrapezoidIndex).leftSegmentIndex,
                v1 = _Construct.trapezoidAt(trapezoid.upperLeftTrapezoidIndex).rightSegmentIndex;
            const right =
                (direction === this.TR_FROM_DN && trapezoid.lowerRightTrapezoidIndex === from) ||
                (direction === this.TR_FROM_UP && trapezoid.upperRightTrapezoidIndex === from);
            const created = this.makeNewMonotonePolygon(current, right ? v1 : v0, right ? v0 : v1);
            if (right) {
                visit(current, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
                visit(current, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
                visit(created, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
                visit(created, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
            } else {
                visit(current, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
                visit(current, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
                visit(created, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
                visit(created, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
            }
            return;
        }
        if (twoUp) {
            const leftCase = _Construct.equalTo(
                trapezoid.lowerPoint,
                _Construct.segmentAt(trapezoid.leftSegmentIndex).endPoint,
            );
            const v0 = leftCase
                ? _Construct.trapezoidAt(trapezoid.upperLeftTrapezoidIndex).rightSegmentIndex
                : trapezoid.rightSegmentIndex;
            const v1 = leftCase
                ? _Construct.segmentAt(trapezoid.leftSegmentIndex).nextSegmentIndex
                : _Construct.trapezoidAt(trapezoid.upperLeftTrapezoidIndex).rightSegmentIndex;
            const comesFromSplitSide =
                direction === this.TR_FROM_UP &&
                (leftCase ? trapezoid.upperLeftTrapezoidIndex : trapezoid.upperRightTrapezoidIndex) === from;
            const created = this.makeNewMonotonePolygon(
                current,
                comesFromSplitSide ? v1 : v0,
                comesFromSplitSide ? v0 : v1,
            );
            if (leftCase) {
                if (comesFromSplitSide) {
                    visit(current, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
                    visit(created, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
                    visit(created, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
                    visit(created, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
                } else {
                    visit(current, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
                    visit(current, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
                    visit(current, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
                    visit(created, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
                }
            } else if (comesFromSplitSide) {
                visit(current, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
                visit(created, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
                visit(created, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
                visit(created, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
            } else {
                visit(current, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
                visit(current, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
                visit(current, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
                visit(created, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
            }
            return;
        }
        if ((trapezoid.upperLeftTrapezoidIndex > 0 || trapezoid.upperRightTrapezoidIndex > 0) && twoDown) {
            const leftCase = _Construct.equalTo(
                trapezoid.upperPoint,
                _Construct.segmentAt(trapezoid.leftSegmentIndex).startPoint,
            );
            const v0 = _Construct.trapezoidAt(trapezoid.lowerRightTrapezoidIndex).leftSegmentIndex;
            const v1 = leftCase
                ? trapezoid.leftSegmentIndex
                : _Construct.segmentAt(trapezoid.rightSegmentIndex).nextSegmentIndex;
            const splitSide = leftCase ? trapezoid.lowerLeftTrapezoidIndex : trapezoid.lowerRightTrapezoidIndex;
            const comesFromSplitSide = direction === this.TR_FROM_DN && splitSide === from;
            const reverse = leftCase ? !comesFromSplitSide : comesFromSplitSide;
            const created = this.makeNewMonotonePolygon(current, reverse ? v1 : v0, reverse ? v0 : v1);
            if (leftCase) {
                if (!comesFromSplitSide) {
                    visit(current, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
                    visit(current, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
                    visit(current, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
                    visit(created, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
                } else {
                    visit(current, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
                    visit(created, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
                    visit(created, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
                    visit(created, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
                }
            } else if (comesFromSplitSide) {
                visit(current, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
                visit(created, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
                visit(created, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
                visit(created, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
            } else {
                visit(current, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
                visit(current, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
                visit(current, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
                visit(created, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
            }
            return;
        }
        if (trapezoid.leftSegmentIndex <= 0 || trapezoid.rightSegmentIndex <= 0) {
            noSplit();
            return;
        }
        const lowerSplit =
            _Construct.equalTo(trapezoid.upperPoint, _Construct.segmentAt(trapezoid.leftSegmentIndex).startPoint) &&
            _Construct.equalTo(trapezoid.lowerPoint, _Construct.segmentAt(trapezoid.rightSegmentIndex).startPoint);
        const upperSplit =
            _Construct.equalTo(trapezoid.upperPoint, _Construct.segmentAt(trapezoid.rightSegmentIndex).endPoint) &&
            _Construct.equalTo(trapezoid.lowerPoint, _Construct.segmentAt(trapezoid.leftSegmentIndex).endPoint);
        if (!lowerSplit && !upperSplit) {
            noSplit();
            return;
        }
        const v0 = lowerSplit
            ? trapezoid.rightSegmentIndex
            : _Construct.segmentAt(trapezoid.rightSegmentIndex).nextSegmentIndex;
        const v1 = lowerSplit
            ? trapezoid.leftSegmentIndex
            : _Construct.segmentAt(trapezoid.leftSegmentIndex).nextSegmentIndex;
        const created = this.makeNewMonotonePolygon(
            current,
            direction === this.TR_FROM_UP ? v1 : v0,
            direction === this.TR_FROM_UP ? v0 : v1,
        );
        if (direction === this.TR_FROM_UP) {
            visit(current, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
            visit(current, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
            visit(created, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
            visit(created, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
        } else {
            visit(current, trapezoid.lowerRightTrapezoidIndex, this.TR_FROM_UP);
            visit(current, trapezoid.lowerLeftTrapezoidIndex, this.TR_FROM_UP);
            visit(created, trapezoid.upperLeftTrapezoidIndex, this.TR_FROM_DN);
            visit(created, trapezoid.upperRightTrapezoidIndex, this.TR_FROM_DN);
        }
    }

    public static triangulateMonotonePolygons(numberOfVertices: number, count: number, output: number[][]): number {
        output.length = 0;
        for (let i = 0; i < count; i++) {
            let vertexCount = 1,
                processed = false;
            const first = this.monotoneChainNodes[this.monotonePolygonEntryNode[i]!]!.vertexIndex;
            let yMaximum = new Vector2Dd(this.vertexChains[first]!.point);
            let yMinimum = new Vector2Dd(this.vertexChains[first]!.point);
            let maximumPosition = this.monotonePolygonEntryNode[i]!;
            this.monotoneChainNodes[maximumPosition]!.isMarked = true;
            let p = this.monotoneChainNodes[maximumPosition]!.nextNodeIndex;
            let vertex: number;
            while ((vertex = this.monotoneChainNodes[p]!.vertexIndex) !== first) {
                if (this.monotoneChainNodes[p]!.isMarked) {
                    processed = true;
                    break;
                }
                this.monotoneChainNodes[p]!.isMarked = true;
                if (_Construct.greaterThan(this.vertexChains[vertex]!.point, yMaximum)) {
                    yMaximum = new Vector2Dd(this.vertexChains[vertex]!.point);
                    maximumPosition = p;
                }
                if (_Construct.lessThan(this.vertexChains[vertex]!.point, yMinimum))
                    yMinimum = new Vector2Dd(this.vertexChains[vertex]!.point);
                p = this.monotoneChainNodes[p]!.nextNodeIndex;
                vertexCount++;
            }
            if (processed) continue;
            if (vertexCount === 3) {
                this.addTriangle(
                    numberOfVertices,
                    this.monotoneChainNodes[p]!.vertexIndex,
                    this.monotoneChainNodes[this.monotoneChainNodes[p]!.nextNodeIndex]!.vertexIndex,
                    this.monotoneChainNodes[this.monotoneChainNodes[p]!.previousNodeIndex]!.vertexIndex,
                    output,
                );
            } else {
                vertex = this.monotoneChainNodes[this.monotoneChainNodes[maximumPosition]!.nextNodeIndex]!.vertexIndex;
                this.triangulateSinglePolygon(
                    numberOfVertices,
                    maximumPosition,
                    _Construct.equalTo(this.vertexChains[vertex]!.point, yMinimum) ? this.TRI_LHS : this.TRI_RHS,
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
            reflexChain[0] = this.monotoneChainNodes[maximumPosition]!.vertexIndex;
            cursor = this.monotoneChainNodes[maximumPosition]!.nextNodeIndex;
            reflexChain[1] = this.monotoneChainNodes[cursor]!.vertexIndex;
            cursor = this.monotoneChainNodes[cursor]!.nextNodeIndex;
            vertex = this.monotoneChainNodes[cursor]!.vertexIndex;
            end = this.monotoneChainNodes[this.monotoneChainNodes[maximumPosition]!.previousNodeIndex]!.vertexIndex;
            if (end === 0) end = vertexCount;
        } else {
            cursor = this.monotoneChainNodes[maximumPosition]!.nextNodeIndex;
            reflexChain[0] = this.monotoneChainNodes[cursor]!.vertexIndex;
            cursor = this.monotoneChainNodes[cursor]!.nextNodeIndex;
            reflexChain[1] = this.monotoneChainNodes[cursor]!.vertexIndex;
            cursor = this.monotoneChainNodes[cursor]!.nextNodeIndex;
            vertex = this.monotoneChainNodes[cursor]!.vertexIndex;
            end = this.monotoneChainNodes[maximumPosition]!.vertexIndex;
        }
        while (vertex !== end || reflexIndex > 1) {
            if (reflexIndex >= vertexCount) throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
            if (
                reflexIndex > 0 &&
                _PlanarPredicates.orientation(
                    this.vertexChains[vertex]!.point,
                    this.vertexChains[reflexChain[reflexIndex - 1]!]!.point,
                    this.vertexChains[reflexChain[reflexIndex]!]!.point,
                ) > 0
            ) {
                this.addTriangle(vertexCount, reflexChain[reflexIndex - 1]!, reflexChain[reflexIndex]!, vertex, output);
                reflexIndex--;
            } else {
                reflexChain[++reflexIndex] = vertex;
                cursor = this.monotoneChainNodes[cursor]!.nextNodeIndex;
                vertex = this.monotoneChainNodes[cursor]!.vertexIndex;
            }
        }
        if (reflexIndex < 1) throw new VSDKFatalException(_Construct.INVALID_CONTOURS);
        this.addTriangle(vertexCount, reflexChain[reflexIndex - 1]!, reflexChain[reflexIndex]!, vertex, output);
        return 0;
    }
}
