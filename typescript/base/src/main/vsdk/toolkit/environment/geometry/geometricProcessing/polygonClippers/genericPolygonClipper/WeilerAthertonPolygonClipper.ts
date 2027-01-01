// References: [WEIL1977] Kevin Weiler and Peter Atherton, "Hidden Surface
// Removal Using Polygon Area Sorting", Cornell University, 1977.
import { IllegalArgumentException } from "../../../../../../../java/lang/IllegalArgumentException.js";
import { Polygon2D } from "../../../surface/polygon/Polygon2D.js";
import { _DoubleLinkedListNode } from "./_DoubleLinkedListNode.js";
import { _Polygon2DWA } from "./_Polygon2DWA.js";
import { _VertexNode2D } from "./_VertexNode2D.js";

/**
 * Boolean operations between two polygons in the plane, in the way of Weiler
 * and Atherton: the contours of both operands get the points where they cross
 * or touch as shared nodes, and the contours of the result are walked over the
 * parts of the edges of both operands, going from one to the other at the
 * shared nodes.
 *
 * An operand is any set of contours, and a point is inside it when it is
 * inside an odd number of its contours: the orientation of the contours does
 * not matter, and they can touch, cross or overlap each other or themselves.
 * In the result the interior is at the left of each contour (outer contours
 * counterclockwise, holes clockwise), and the contours do not cross.
 *
 * The operation has three steps, none of them with a limit other than the
 * memory:
 *
 * 1. Arrangement. The vertices at less than the contact distance (a fraction
 *    of the diagonal of the combined bounding box of the operands) are one
 *    node, at the first of them (a vertex of the subject, if any). A node at
 *    less than the contact distance of an edge is inserted in it, and two
 *    edges that cross get a new node in both. A vertex of the clip inserted in
 *    one edge of the subject moves to that edge, so that the subject keeps its
 *    shape where the clip touches it. This is repeated until nothing changes:
 *    each input edge receives each node at most once, and each pair of input
 *    edges at most one crossing node, so it ends.
 * 2. Classification. The parts of the edges between nodes are grouped by
 *    their ends (parts over the same two nodes are one group). For each group
 *    and each operand, the inside of the operand at each side of the group is
 *    found by a ray from the middle of the group, which does not cross the
 *    parts of the group: they change the inside an odd or an even number of
 *    times.
 * 3. Walk. A group with the result at only one side is a part of the result,
 *    oriented with the result at its left. The parts are walked into
 *    contours: from each node the walk takes the part which turns most to the
 *    left, which keeps the contours separated at the nodes where they touch.
 *    Each part is walked once, so the walk ends.
 *
 * `isLastClipAbandoned` tells if a walk found a part without continuation,
 * which only an inconsistent classification (a rounding error in a nearly
 * degenerate arrangement) can give.
 *
 * The pairs of indices used as keys of hash tables are nested maps, from the
 * first index to the second one: the C++ port packs them in one 64-bit
 * integer, which a number does not hold exactly.
 */
export class WeilerAthertonPolygonClipper {
    // Flag of the nodes of `getClipPolyWA` and `getSubjectPolyWA` that are
    // not vertices of their operand (the flags 0x01 and 0x02 are free)
    private static readonly INSERTED_CUT = 0x04;
    // Operands, also used as bits of the inside of both
    private static readonly SUBJECT = 0;
    private static readonly CLIP = 1;
    // Operations
    private static readonly INTERSECTION = 0;
    private static readonly DIFFERENCE = 1;
    private static readonly UNION = 2;
    // Default and least values of `contactFraction`
    private static readonly CONTACT_FRACTION = 0.0001;
    private static readonly MINIMUM_CONTACT_FRACTION = 1.0e-9;

    private scale = 0;
    private readonly contactFraction: number;
    private contactDistance = 0;
    // Lower corner of the operands, origin of the cells of the nodes
    private originX = 0;
    private originY = 0;
    // Nodes in square cells as large as the contact distance, by column and
    // row
    private readonly nodeCells = new Map<number, Map<number, number[]>>();
    /// OWN: part of this object until `WeilerAthertonPolygonClipper.buildPolygonsWA`
    private clipPolyWA: _Polygon2DWA | null = null;
    /// OWN: part of this object until `WeilerAthertonPolygonClipper.buildPolygonsWA`
    private subjectPolyWA: _Polygon2DWA | null = null;
    private lastClipAbandoned = false;

    // Nodes: coordinates, color, the operands (bits) with a vertex there, and
    // the times each one was inserted in an edge
    private readonly nodeX: number[] = [];
    private readonly nodeY: number[] = [];
    private readonly nodeR: number[] = [];
    private readonly nodeG: number[] = [];
    private readonly nodeB: number[] = [];
    private readonly nodeVertexOf: number[] = [];
    private readonly nodeInsertions: number[] = [];

    // Contours of both operands as nodes; for each part of an edge, the
    // input edge it comes from
    private readonly loopNodes: number[][] = [];
    private readonly loopInputEdges: number[][] = [];
    private readonly loopOperand: number[] = [];
    private inputEdgeCount = 0;

    // Keys (input edge, node) inserted, and (input edge, input edge) cut
    private readonly insertedNodes = new Map<number, Map<number, number>>();
    private readonly crossedEdges = new Map<number, Map<number, number>>();

    // Insertions of one pass of the arrangement
    private readonly insertionLoop: number[] = [];
    private readonly insertionPosition: number[] = [];
    private readonly insertionNode: number[] = [];
    private readonly insertionParameter: number[] = [];

    // Groups of parts of edges, from their lower node to the higher one, and
    // the inside of both operands (bits) at their left and at their right
    private readonly groupFrom: number[] = [];
    private readonly groupTo: number[] = [];
    private readonly groupLeft: number[] = [];
    private readonly groupRight: number[] = [];
    // Input edge of the first part of each group
    private readonly groupInputEdge: number[] = [];

    /**
     * @param unionPolyOutRef receives the points inside `polygonARef` or `polygonBRef`;
     * its contours have the vertices of the operands and the nodes where they
     * go from an edge to another one
     */
    /// BORROW: `polygonARef`, `polygonBRef`, `unionPolyOutRef`: valid during the call
    /**
     * @param contactFraction the tolerance of the operations: the contact distance,
     * as a fraction of the diagonal of the combined bounding box of the operands.
     * It is at least 1e-9 and less than 1
     */
    public constructor(contactFraction: number = WeilerAthertonPolygonClipper.CONTACT_FRACTION) {
        // Also false for a NaN
        if (!(contactFraction >= WeilerAthertonPolygonClipper.MINIMUM_CONTACT_FRACTION && contactFraction < 1)) {
            throw new IllegalArgumentException("The contact fraction has to be at least 1e-9 and less than 1");
        }
        this.contactFraction = contactFraction;
    }

    public unionPolygons(
        polygonARef: Polygon2D | null,
        polygonBRef: Polygon2D | null,
        unionPolyOutRef: Polygon2D | null,
    ): void {
        if (polygonARef === null || polygonBRef === null || unionPolyOutRef === null) return;
        this.buildArrangement(polygonBRef, polygonARef);
        this.walkContours(WeilerAthertonPolygonClipper.UNION, unionPolyOutRef, true);
    }

    /**
     * @param innerPolyOutRef receives the points inside both polygons
     * @param outerPolyOutRef receives the points of `subjectPolyRef` outside
     * `clipPolyRef`
     */
    /// BORROW: `clipPolyRef`, `subjectPolyRef`, `innerPolyOutRef`, `outerPolyOutRef`: valid during the call
    public clipPolygons(
        clipPolyRef: Polygon2D | null,
        subjectPolyRef: Polygon2D | null,
        innerPolyOutRef: Polygon2D | null,
        outerPolyOutRef: Polygon2D | null,
    ): void {
        if (innerPolyOutRef === null || outerPolyOutRef === null || clipPolyRef === null || subjectPolyRef === null)
            return;
        this.buildArrangement(clipPolyRef, subjectPolyRef);
        this.walkContours(WeilerAthertonPolygonClipper.INTERSECTION, innerPolyOutRef, false);
        this.walkContours(WeilerAthertonPolygonClipper.DIFFERENCE, outerPolyOutRef, false);
    }

    /**
     * @return true if a walk of the last operation found a part of the result
     * without continuation, so its output is not complete
     */
    public isLastClipAbandoned(): boolean {
        return this.lastClipAbandoned;
    }

    /**
     * @return the contours of the clip polygon of the last operation, with the
     * nodes of the arrangement: the ones shared with the other operand have
     * their `pairNode`, and the inserted ones the flag 0x04
     */
    /// BORROW (return): attribute `clipPolyWA`
    public getClipPolyWA(): _Polygon2DWA | null {
        return this.clipPolyWA;
    }
    /// BORROW (return): attribute `subjectPolyWA`
    public getSubjectPolyWA(): _Polygon2DWA | null {
        return this.subjectPolyWA;
    }

    /**
     * Sets the scale (the diagonal of the combined bounding box of the operands)
     * and the origin of the cells of the nodes (its lower corner).
     */
    private computeBounds(a: Polygon2D, b: Polygon2D): void {
        let found = false;
        let minX = 0;
        let minY = 0;
        let maxX = 0;
        let maxY = 0;
        /// BORROW: the two polygons of the caller; valid during the call
        const polygonsRef = [a, b];
        for (let p = 0; p < 2; ++p) {
            for (let i = 0; i < polygonsRef[p]!.getLoops().length; ++i) {
                /// BORROW: element of `polygonsRef[p].getLoops()`; valid in this function
                const loopRef = polygonsRef[p]!.getLoops()[i]!;
                for (let j = 0; j < loopRef.getVertices().length; ++j) {
                    const v = loopRef.getVertices()[j]!;
                    if (!found) {
                        minX = maxX = v.getX();
                        minY = maxY = v.getY();
                        found = true;
                    } else {
                        if (v.getX() < minX) minX = v.getX();
                        if (v.getX() > maxX) maxX = v.getX();
                        if (v.getY() < minY) minY = v.getY();
                        if (v.getY() > maxY) maxY = v.getY();
                    }
                }
            }
        }
        this.scale = Math.sqrt((maxX - minX) * (maxX - minX) + (maxY - minY) * (maxY - minY));
        this.originX = minX;
        this.originY = minY;
    }

    /** @return the value of the key (a, b) of a map of pairs, or undefined */
    private static getPair(map: Map<number, Map<number, number>>, a: number, b: number): number | undefined {
        const row = map.get(a);
        return row === undefined ? undefined : row.get(b);
    }

    private static putPair(map: Map<number, Map<number, number>>, a: number, b: number, value: number): void {
        let row = map.get(a);
        if (row === undefined) {
            row = new Map<number, number>();
            map.set(a, row);
        }
        row.set(b, value);
    }

    /** @param inside bits of the inside of the subject and of the clip */
    private static isInResult(operation: number, inside: number): boolean {
        const subject = (inside & (1 << WeilerAthertonPolygonClipper.SUBJECT)) !== 0;
        const clip = (inside & (1 << WeilerAthertonPolygonClipper.CLIP)) !== 0;
        switch (operation) {
            case WeilerAthertonPolygonClipper.INTERSECTION:
                return subject && clip;
            case WeilerAthertonPolygonClipper.DIFFERENCE:
                return subject && !clip;
            default:
                return subject || clip;
        }
    }

    /// BORROW: `polygonRef`: valid during the call
    private static resetOutputPolygon(polygonRef: Polygon2D): void {
        polygonRef.getLoops().length = 0;
        polygonRef.nextLoop();
    }

    //= Arrangement ===============================================================

    /// BORROW: `clipPolyRef`, `subjectPolyRef`: valid during the call
    private buildArrangement(clipPolyRef: Polygon2D, subjectPolyRef: Polygon2D): void {
        this.lastClipAbandoned = false;
        this.nodeX.length = 0;
        this.nodeY.length = 0;
        this.nodeR.length = 0;
        this.nodeG.length = 0;
        this.nodeB.length = 0;
        this.nodeVertexOf.length = 0;
        this.nodeInsertions.length = 0;
        this.loopNodes.length = 0;
        this.loopInputEdges.length = 0;
        this.loopOperand.length = 0;
        this.inputEdgeCount = 0;
        this.insertedNodes.clear();
        this.crossedEdges.clear();

        this.nodeCells.clear();
        this.computeBounds(clipPolyRef, subjectPolyRef);
        this.contactDistance = this.contactFraction * this.scale;
        this.addOperand(subjectPolyRef, WeilerAthertonPolygonClipper.SUBJECT);
        this.addOperand(clipPolyRef, WeilerAthertonPolygonClipper.CLIP);
        while (this.splitEdges()) {
            // Until nothing changes
        }
        this.classifyGroups();
        this.buildPolygonsWA();
    }

    /**
     * Adds the contours of an operand, with their vertices merged in the nodes at
     * less than the contact distance. A contour that collapses to less than three
     * nodes is not added; any other one without area gives parts over the same
     * nodes an even number of times, which are not in the result.
     */
    /// BORROW: `polygonRef`: valid during the call
    private addOperand(polygonRef: Polygon2D, operand: number): void {
        for (let i = 0; i < polygonRef.getLoops().length; i++) {
            /// BORROW: element of `polygonRef.getLoops()`; valid in this function
            const contourRef = polygonRef.getLoops()[i]!;
            const nodes: number[] = [];
            for (let j = 0; j < contourRef.getVertices().length; j++) {
                const v = contourRef.getVertices()[j]!;
                let node = this.nodeAt(v.getX(), v.getY(), -1);
                if (node < 0) {
                    node = this.addNode(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b(), 0);
                }
                this.nodeVertexOf[node] = this.nodeVertexOf[node]! | (1 << operand);
                if (nodes.length === 0 || nodes[nodes.length - 1] !== node) {
                    nodes.push(node);
                }
            }
            this.removeRepeatedNodes(nodes);
            if (nodes.length < 3) {
                continue;
            }
            const inputEdges: number[] = [];
            for (let j = 0; j < nodes.length; j++) {
                // The ends of an input edge are in it already: a part of the edge
                // that ends near one of them does not take it again
                WeilerAthertonPolygonClipper.putPair(this.insertedNodes, this.inputEdgeCount, nodes[j]!, 1);
                WeilerAthertonPolygonClipper.putPair(
                    this.insertedNodes,
                    this.inputEdgeCount,
                    nodes[(j + 1) % nodes.length]!,
                    1,
                );
                inputEdges.push(this.inputEdgeCount++);
            }
            this.loopNodes.push(nodes);
            this.loopInputEdges.push(inputEdges);
            this.loopOperand.push(operand);
        }
    }

    /**
     * @return the first node at less than the contact distance, or -1. The nodes
     * are kept in square cells as large as the contact distance, so the nodes to
     * test are in the cell of the point and in the eight around it.
     * @param excluded a node that is not returned, or -1
     */
    private nodeAt(x: number, y: number, excluded: number): number {
        if (this.contactDistance <= 0) {
            return -1;
        }
        const limit = this.contactDistance * this.contactDistance;
        const column = this.cellCoordinate(x - this.originX);
        const row = this.cellCoordinate(y - this.originY);
        let found = -1;
        for (let i = column - 1; i <= column + 1; i++) {
            const cellColumn = this.nodeCells.get(i);
            if (cellColumn === undefined) continue;
            for (let j = row - 1; j <= row + 1; j++) {
                /// BORROW: element of `cellColumn`; valid in this function
                const cellRef = cellColumn.get(j);
                if (cellRef === undefined) continue;
                for (let k = 0; k < cellRef.length; k++) {
                    const node = cellRef[k]!;
                    const dx = this.nodeX[node]! - x;
                    const dy = this.nodeY[node]! - y;
                    if (node !== excluded && dx * dx + dy * dy < limit && (found < 0 || node < found)) {
                        found = node;
                    }
                }
            }
        }
        return found;
    }

    /** @return the cell of a coordinate relative to the origin, from 1 */
    private cellCoordinate(offset: number): number {
        return Math.floor(offset / this.contactDistance) + 2;
    }

    /** @return the cell of a node, created if it does not exist */
    private cellOf(node: number): number[] {
        const column = this.cellCoordinate(this.nodeX[node]! - this.originX);
        const row = this.cellCoordinate(this.nodeY[node]! - this.originY);
        let cellColumn = this.nodeCells.get(column);
        if (cellColumn === undefined) {
            cellColumn = new Map<number, number[]>();
            this.nodeCells.set(column, cellColumn);
        }
        let cell = cellColumn.get(row);
        if (cell === undefined) {
            cell = [];
            cellColumn.set(row, cell);
        }
        return cell;
    }

    private addToCell(node: number): void {
        if (this.contactDistance <= 0) {
            return;
        }
        this.cellOf(node).push(node);
    }

    private removeFromCell(node: number): void {
        if (this.contactDistance <= 0) {
            return;
        }
        /// BORROW: result of `WeilerAthertonPolygonClipper.cellOf`; valid in this function
        const cellRef = this.cellOf(node);
        cellRef.splice(cellRef.indexOf(node), 1);
    }

    private addNode(x: number, y: number, r: number, g: number, b: number, vertexOf: number): number {
        this.nodeX.push(x);
        this.nodeY.push(y);
        this.nodeR.push(r);
        this.nodeG.push(g);
        this.nodeB.push(b);
        this.nodeVertexOf.push(vertexOf);
        this.nodeInsertions.push(0);
        this.addToCell(this.nodeX.length - 1);
        return this.nodeX.length - 1;
    }

    /** Removes the repeated nodes and the spikes (a node between two equal ones) */
    private removeRepeatedNodes(nodes: number[]): void {
        let changed = true;
        while (changed) {
            changed = false;
            const n = nodes.length;
            for (let i = 0; i < n; i++) {
                const next = (i + 1) % n;
                const previous = (i + n - 1) % n;
                if (n >= 2 && nodes[i] === nodes[next]) {
                    nodes.splice(next, 1);
                    changed = true;
                    break;
                }
                if (n >= 3 && nodes[previous] === nodes[next]) {
                    if (next > i) {
                        nodes.splice(next, 1);
                        nodes.splice(i, 1);
                    } else {
                        nodes.splice(i, 1);
                        nodes.splice(next, 1);
                    }
                    changed = true;
                    break;
                }
            }
        }
    }

    /** @return twice the signed area of a contour, positive if counterclockwise */
    private loopArea(nodes: number[]): number {
        let area = 0;
        if (nodes.length === 0) {
            return 0;
        }
        const x0 = this.nodeX[nodes[0]!]!;
        const y0 = this.nodeY[nodes[0]!]!;
        for (let i = 1; i + 1 < nodes.length; i++) {
            const a = nodes[i]!;
            const b = nodes[i + 1]!;
            area += (this.nodeX[a]! - x0) * (this.nodeY[b]! - y0) - (this.nodeY[a]! - y0) * (this.nodeX[b]! - x0);
        }
        return area;
    }

    /**
     * One pass over the pairs of parts of edges of both operands, from different
     * input edges: a node of one part at less than the contact distance of the
     * other part is inserted in it, and two parts without contacts that cross get
     * a node in both.
     * @return true if something was inserted
     */
    private splitEdges(): boolean {
        this.insertionLoop.length = 0;
        this.insertionPosition.length = 0;
        this.insertionNode.length = 0;
        this.insertionParameter.length = 0;

        // The pairs of parts with overlapping boxes (grown by the contact
        // distance), by a sweep from the lowest x to the highest one
        const partLoop: number[] = [];
        const partPosition: number[] = [];
        const minX: number[] = [];
        const maxX: number[] = [];
        const minY: number[] = [];
        const maxY: number[] = [];
        for (let a = 0; a < this.loopNodes.length; a++) {
            const nodes = this.loopNodes[a]!;
            for (let i = 0; i < nodes.length; i++) {
                const n0 = nodes[i]!;
                const n1 = nodes[(i + 1) % nodes.length]!;
                partLoop.push(a);
                partPosition.push(i);
                minX.push(Math.min(this.nodeX[n0]!, this.nodeX[n1]!) - this.contactDistance);
                maxX.push(Math.max(this.nodeX[n0]!, this.nodeX[n1]!) + this.contactDistance);
                minY.push(Math.min(this.nodeY[n0]!, this.nodeY[n1]!) - this.contactDistance);
                maxY.push(Math.max(this.nodeY[n0]!, this.nodeY[n1]!) + this.contactDistance);
            }
        }
        const order: number[] = [];
        WeilerAthertonPolygonClipper.sortByKey(order, minX);
        const active: number[] = [];
        for (let k = 0; k < order.length; k++) {
            const part = order[k]!;
            let kept = 0;
            for (let m = 0; m < active.length; m++) {
                const other = active[m]!;
                if (maxX[other]! < minX[part]!) continue;
                active[kept++] = other;
                if (maxY[other]! < minY[part]! || minY[other]! > maxY[part]!) continue;
                // The parts in the order of the contours, so the subject first
                if (other < part) {
                    this.splitEdgePair(partLoop[other]!, partPosition[other]!, partLoop[part]!, partPosition[part]!);
                } else {
                    this.splitEdgePair(partLoop[part]!, partPosition[part]!, partLoop[other]!, partPosition[other]!);
                }
            }
            active.length = kept;
            active.push(part);
        }
        if (this.insertionNode.length === 0) {
            return false;
        }
        this.applyInsertions();
        return true;
    }

    /**
     * Stable merge sort of the indices of the keys, by the keys.
     * @param order receives the indices
     */
    private static sortByKey(order: number[], keys: number[]): void {
        const n = keys.length;
        const scratch: number[] = [];
        order.length = 0;
        for (let i = 0; i < n; i++) {
            order.push(i);
            scratch.push(i);
        }
        for (let width = 1; width < n; width *= 2) {
            for (let begin = 0; begin < n; begin += 2 * width) {
                const middle = Math.min(begin + width, n);
                const end = Math.min(begin + 2 * width, n);
                let a = begin;
                let b = middle;
                for (let i = begin; i < end; i++) {
                    if (b === end || (a < middle && keys[order[a]!]! <= keys[order[b]!]!)) {
                        scratch[i] = order[a++]!;
                    } else {
                        scratch[i] = order[b++]!;
                    }
                }
            }
            for (let i = 0; i < n; i++) {
                order[i] = scratch[i]!;
            }
        }
    }

    private splitEdgePair(loopA: number, positionA: number, loopB: number, positionB: number): void {
        if (this.loopInputEdges[loopA]![positionA] === this.loopInputEdges[loopB]![positionB]) {
            return;
        }
        const nodesA = this.loopNodes[loopA]!;
        const nodesB = this.loopNodes[loopB]!;
        const a0 = nodesA[positionA]!;
        const a1 = nodesA[(positionA + 1) % nodesA.length]!;
        const b0 = nodesB[positionB]!;
        const b1 = nodesB[(positionB + 1) % nodesB.length]!;
        const margin = this.contactDistance;
        const nodeX = this.nodeX;
        const nodeY = this.nodeY;
        if (
            Math.max(nodeX[b0]!, nodeX[b1]!) < Math.min(nodeX[a0]!, nodeX[a1]!) - margin ||
            Math.min(nodeX[b0]!, nodeX[b1]!) > Math.max(nodeX[a0]!, nodeX[a1]!) + margin ||
            Math.max(nodeY[b0]!, nodeY[b1]!) < Math.min(nodeY[a0]!, nodeY[a1]!) - margin ||
            Math.min(nodeY[b0]!, nodeY[b1]!) > Math.max(nodeY[a0]!, nodeY[a1]!) + margin
        ) {
            return;
        }
        let contact = false;
        if (this.scheduleContact(b0, loopA, positionA, a0, a1)) contact = true;
        if (this.scheduleContact(b1, loopA, positionA, a0, a1)) contact = true;
        if (this.scheduleContact(a0, loopB, positionB, b0, b1)) contact = true;
        if (this.scheduleContact(a1, loopB, positionB, b0, b1)) contact = true;
        if (!contact && a0 !== b0 && a0 !== b1 && a1 !== b0 && a1 !== b1) {
            this.scheduleCrossing(loopA, positionA, loopB, positionB);
        }
    }

    /**
     * Inserts a node in the part of an edge from `from` to `to`, at the position
     * `position` of a contour, if the node is at less than the contact distance of
     * the part and is not one of its ends.
     * @return true if the node is at less than the contact distance of the part
     */
    private scheduleContact(node: number, loop: number, position: number, from: number, to: number): boolean {
        if (node === from || node === to) {
            return false;
        }
        if (
            this.distanceSquaredToSegment(this.nodeX[node]!, this.nodeY[node]!, from, to) >=
            this.contactDistance * this.contactDistance
        ) {
            return false;
        }
        this.scheduleInsertion(loop, position, node);
        return true;
    }

    /**
     * Inserts a node in both parts of edges if they cross. The color of a new node
     * comes from the first part, which is the one of the subject if only one of
     * them is.
     */
    private scheduleCrossing(loopS: number, positionS: number, loopC: number, positionC: number): void {
        const nodesS = this.loopNodes[loopS]!;
        const nodesC = this.loopNodes[loopC]!;
        const s0 = nodesS[positionS]!;
        const s1 = nodesS[(positionS + 1) % nodesS.length]!;
        const c0 = nodesC[positionC]!;
        const c1 = nodesC[(positionC + 1) % nodesC.length]!;
        const edgeS = this.loopInputEdges[loopS]![positionS]!;
        const edgeC = this.loopInputEdges[loopC]![positionC]!;
        const side0 = this.orientation(c0, c1, s0);
        const side1 = this.orientation(c0, c1, s1);
        const side2 = this.orientation(s0, s1, c0);
        const side3 = this.orientation(s0, s1, c1);
        if (
            !((side0 < 0 && side1 > 0) || (side0 > 0 && side1 < 0)) ||
            !((side2 < 0 && side3 > 0) || (side2 > 0 && side3 < 0))
        ) {
            return;
        }
        const low = edgeS < edgeC ? edgeS : edgeC;
        const high = edgeS < edgeC ? edgeC : edgeS;
        if (WeilerAthertonPolygonClipper.getPair(this.crossedEdges, low, high) !== undefined) {
            return;
        }
        WeilerAthertonPolygonClipper.putPair(this.crossedEdges, low, high, 1);
        const t = side0 / (side0 - side1);
        const x = this.nodeX[s0]! + t * (this.nodeX[s1]! - this.nodeX[s0]!);
        const y = this.nodeY[s0]! + t * (this.nodeY[s1]! - this.nodeY[s0]!);
        let node = this.nodeAt(x, y, -1);
        if (node < 0) {
            node = this.addNode(
                x,
                y,
                this.nodeR[s0]! + t * (this.nodeR[s1]! - this.nodeR[s0]!),
                this.nodeG[s0]! + t * (this.nodeG[s1]! - this.nodeG[s0]!),
                this.nodeB[s0]! + t * (this.nodeB[s1]! - this.nodeB[s0]!),
                0,
            );
        }
        if (node !== s0 && node !== s1) {
            this.scheduleInsertion(loopS, positionS, node);
        }
        if (node !== c0 && node !== c1) {
            this.scheduleInsertion(loopC, positionC, node);
        }
    }

    /** Schedules the insertion of a node, if its input edge does not have it yet */
    private scheduleInsertion(loop: number, position: number, node: number): void {
        const inputEdge = this.loopInputEdges[loop]![position]!;
        if (WeilerAthertonPolygonClipper.getPair(this.insertedNodes, inputEdge, node) !== undefined) {
            return;
        }
        WeilerAthertonPolygonClipper.putPair(this.insertedNodes, inputEdge, node, 1);
        const nodes = this.loopNodes[loop]!;
        const from = nodes[position]!;
        const to = nodes[(position + 1) % nodes.length]!;
        const dx = this.nodeX[to]! - this.nodeX[from]!;
        const dy = this.nodeY[to]! - this.nodeY[from]!;
        const length2 = dx * dx + dy * dy;
        let t = 0;
        if (length2 > 0) {
            t = ((this.nodeX[node]! - this.nodeX[from]!) * dx + (this.nodeY[node]! - this.nodeY[from]!) * dy) / length2;
        }
        this.insertionLoop.push(loop);
        this.insertionPosition.push(position);
        this.insertionNode.push(node);
        this.insertionParameter.push(t);
    }

    /**
     * Inserts the scheduled nodes. In each contour they go from the last position to
     * the first one, and in each part from the last parameter to the first one, so
     * that the positions do not change before their insertion.
     *
     * A vertex of the clip (only), inserted for the first time and in only one
     * edge, of the subject, moves to its closest point on that edge, unless another
     * node is at less than the contact distance of that point: the nodes stay
     * apart, as an edge that ends near a node would take it again and fold back.
     */
    private applyInsertions(): void {
        const pass: number[] = [];
        for (let i = 0; i < this.nodeX.length; i++) {
            pass.push(0);
        }
        for (let i = 0; i < this.insertionNode.length; i++) {
            pass[this.insertionNode[i]!] = pass[this.insertionNode[i]!]! + 1;
        }
        for (let i = 0; i < this.insertionNode.length; i++) {
            const node = this.insertionNode[i]!;
            const loop = this.insertionLoop[i]!;
            if (
                this.loopOperand[loop] === WeilerAthertonPolygonClipper.SUBJECT &&
                this.nodeVertexOf[node] === 1 << WeilerAthertonPolygonClipper.CLIP &&
                this.nodeInsertions[node] === 0 &&
                pass[node] === 1
            ) {
                const nodes = this.loopNodes[loop]!;
                const from = nodes[this.insertionPosition[i]!]!;
                const to = nodes[(this.insertionPosition[i]! + 1) % nodes.length]!;
                let t = this.insertionParameter[i]!;
                if (t < 0) t = 0;
                if (t > 1) t = 1;
                const x = this.nodeX[from]! + t * (this.nodeX[to]! - this.nodeX[from]!);
                const y = this.nodeY[from]! + t * (this.nodeY[to]! - this.nodeY[from]!);
                if (this.nodeAt(x, y, node) < 0) {
                    this.removeFromCell(node);
                    this.nodeX[node] = x;
                    this.nodeY[node] = y;
                    this.addToCell(node);
                }
            }
        }
        for (let i = 0; i < this.nodeX.length; i++) {
            this.nodeInsertions[i] = this.nodeInsertions[i]! + pass[i]!;
        }
        const order: number[] = [];
        const scratch: number[] = [];
        for (let i = 0; i < this.insertionNode.length; i++) {
            order.push(i);
            scratch.push(i);
        }
        this.sortInsertions(order, scratch, 0, order.length);
        for (let k = 0; k < order.length; k++) {
            const i = order[k]!;
            const loop = this.insertionLoop[i]!;
            const position = this.insertionPosition[i]!;
            const nodes = this.loopNodes[loop]!;
            const inputEdges = this.loopInputEdges[loop]!;
            nodes.splice(position + 1, 0, this.insertionNode[i]!);
            inputEdges.splice(position + 1, 0, inputEdges[position]!);
        }
    }

    private isInsertionBefore(a: number, b: number): boolean {
        if (this.insertionLoop[a] !== this.insertionLoop[b]) {
            return this.insertionLoop[a]! < this.insertionLoop[b]!;
        }
        if (this.insertionPosition[a] !== this.insertionPosition[b]) {
            return this.insertionPosition[a]! > this.insertionPosition[b]!;
        }
        return this.insertionParameter[a]! > this.insertionParameter[b]!;
    }

    /** Stable merge sort of the insertions, by `isInsertionBefore` */
    private sortInsertions(order: number[], scratch: number[], begin: number, end: number): void {
        if (end - begin < 2) {
            return;
        }
        const middle = begin + Math.floor((end - begin) / 2);
        this.sortInsertions(order, scratch, begin, middle);
        this.sortInsertions(order, scratch, middle, end);
        let a = begin;
        let b = middle;
        for (let i = begin; i < end; i++) {
            if (b === end || (a < middle && !this.isInsertionBefore(order[b]!, order[a]!))) {
                scratch[i] = order[a++]!;
            } else {
                scratch[i] = order[b++]!;
            }
        }
        for (let i = begin; i < end; i++) {
            order[i] = scratch[i]!;
        }
    }

    //= Classification ============================================================

    /**
     * Groups the parts of the edges by their ends, and finds the inside of both
     * operands at each side of each group. The ray of the test goes from the middle
     * of the group along the axis closest to its normal, and does not cross the
     * parts of the group: the inside at the other side of the group changes if they
     * are an odd number. The middle is not over another part, which would cross
     * the group or be in it.
     */
    private classifyGroups(): void {
        const SUBJECT = WeilerAthertonPolygonClipper.SUBJECT;
        const CLIP = WeilerAthertonPolygonClipper.CLIP;
        const nodeX = this.nodeX;
        const nodeY = this.nodeY;
        this.groupFrom.length = 0;
        this.groupTo.length = 0;
        this.groupLeft.length = 0;
        this.groupRight.length = 0;
        this.groupInputEdge.length = 0;
        const groupOf = new Map<number, Map<number, number>>();
        const counts: number[][] = [[], []];
        const partFrom: number[] = [];
        const partTo: number[] = [];
        const partOperand: number[] = [];
        const partGroup: number[] = [];
        for (let i = 0; i < this.loopNodes.length; i++) {
            const nodes = this.loopNodes[i]!;
            const operand = this.loopOperand[i]!;
            for (let j = 0; j < nodes.length; j++) {
                const a = nodes[j]!;
                const b = nodes[(j + 1) % nodes.length]!;
                if (a === b) continue;
                const low = a < b ? a : b;
                const high = a < b ? b : a;
                const found = WeilerAthertonPolygonClipper.getPair(groupOf, low, high);
                let group: number;
                if (found !== undefined) {
                    group = found;
                } else {
                    group = this.groupFrom.length;
                    WeilerAthertonPolygonClipper.putPair(groupOf, low, high, group);
                    this.groupFrom.push(low);
                    this.groupTo.push(high);
                    this.groupLeft.push(0);
                    this.groupRight.push(0);
                    this.groupInputEdge.push(this.loopInputEdges[i]![j]!);
                    counts[SUBJECT]!.push(0);
                    counts[CLIP]!.push(0);
                }
                counts[operand]![group] = counts[operand]![group]! + 1;
                partFrom.push(a);
                partTo.push(b);
                partOperand.push(operand);
                partGroup.push(group);
            }
        }

        // The parts by rows (for the rays to +x) and by columns (to +y): a ray
        // only needs the parts of its row or column, each one there once
        const partMinX: number[] = [];
        const partMaxX: number[] = [];
        const partMinY: number[] = [];
        const partMaxY: number[] = [];
        for (let p = 0; p < partFrom.length; p++) {
            const a = partFrom[p]!;
            const b = partTo[p]!;
            partMinX.push(Math.min(nodeX[a]!, nodeX[b]!));
            partMaxX.push(Math.max(nodeX[a]!, nodeX[b]!));
            partMinY.push(Math.min(nodeY[a]!, nodeY[b]!));
            partMaxY.push(Math.max(nodeY[a]!, nodeY[b]!));
        }
        const buckets = 2 * Math.ceil(Math.sqrt(partFrom.length)) + 1;
        const rowStart: number[] = [];
        const rowParts: number[] = [];
        const columnStart: number[] = [];
        const columnParts: number[] = [];
        const rowBucket = WeilerAthertonPolygonClipper.bucketParts(partMinY, partMaxY, buckets, rowStart, rowParts);
        const columnBucket = WeilerAthertonPolygonClipper.bucketParts(
            partMinX,
            partMaxX,
            buckets,
            columnStart,
            columnParts,
        );
        const rowOrigin = rowBucket[0];
        const rowHeight = rowBucket[1];
        const columnOrigin = columnBucket[0];
        const columnWidth = columnBucket[1];

        for (let g = 0; g < this.groupFrom.length; g++) {
            const low = this.groupFrom[g]!;
            const high = this.groupTo[g]!;
            const dx = nodeX[high]! - nodeX[low]!;
            const dy = nodeY[high]! - nodeY[low]!;
            if (dx === 0 && dy === 0) continue;
            const x = (nodeX[low]! + nodeX[high]!) / 2;
            const y = (nodeY[low]! + nodeY[high]!) / 2;
            // A ray to +x for a part closer to the vertical, else to +y
            const alongX = Math.abs(dy) >= Math.abs(dx);
            const rayAtRight = alongX ? dy > 0 : dx < 0;
            const inside = [false, false];
            const bucket = alongX
                ? WeilerAthertonPolygonClipper.bucketOf(y, rowOrigin, rowHeight, buckets)
                : WeilerAthertonPolygonClipper.bucketOf(x, columnOrigin, columnWidth, buckets);
            const start = alongX ? rowStart : columnStart;
            const parts = alongX ? rowParts : columnParts;
            for (let k = start[bucket]!; k < start[bucket + 1]!; k++) {
                const p = parts[k]!;
                if (partGroup[p] === g) continue;
                const a = partFrom[p]!;
                const b = partTo[p]!;
                const ax = nodeX[a]!;
                const ay = nodeY[a]!;
                const bx = nodeX[b]!;
                const by = nodeY[b]!;
                let crosses: boolean;
                if (alongX) {
                    crosses = ay > y !== by > y && x < ax + ((y - ay) * (bx - ax)) / (by - ay);
                } else {
                    crosses = ax > x !== bx > x && y < ay + ((x - ax) * (by - ay)) / (bx - ax);
                }
                if (crosses) {
                    inside[partOperand[p]!] = !inside[partOperand[p]!];
                }
            }
            let left = 0;
            let right = 0;
            for (let operand = 0; operand < 2; operand++) {
                const rayside = inside[operand]!;
                const other = counts[operand]![g]! % 2 !== 0 ? !rayside : rayside;
                const atRight = rayAtRight ? rayside : other;
                const atLeft = rayAtRight ? other : rayside;
                if (atRight) right |= 1 << operand;
                if (atLeft) left |= 1 << operand;
            }
            this.groupLeft[g] = left;
            this.groupRight[g] = right;
        }
    }

    /**
     * Distributes the parts in buckets of equal size along one axis: each part goes
     * to the buckets of its interval.
     * @param start receives, for each bucket, its first position in `parts`, and
     * the end of the last one
     * @return the origin and the size of the buckets
     */
    private static bucketParts(
        low: number[],
        high: number[],
        buckets: number,
        start: number[],
        parts: number[],
    ): [number, number] {
        let minimum = 0;
        let maximum = 0;
        for (let p = 0; p < low.length; p++) {
            if (p === 0 || low[p]! < minimum) minimum = low[p]!;
            if (p === 0 || high[p]! > maximum) maximum = high[p]!;
        }
        const origin = minimum;
        const size = (maximum - minimum) / buckets;
        start.length = 0;
        parts.length = 0;
        for (let b = 0; b <= buckets; b++) {
            start.push(0);
        }
        for (let p = 0; p < low.length; p++) {
            const last = WeilerAthertonPolygonClipper.bucketOf(high[p]!, origin, size, buckets);
            for (let b = WeilerAthertonPolygonClipper.bucketOf(low[p]!, origin, size, buckets); b <= last; b++) {
                start[b + 1] = start[b + 1]! + 1;
            }
        }
        for (let b = 0; b < buckets; b++) {
            start[b + 1] = start[b + 1]! + start[b]!;
        }
        const next: number[] = [];
        for (let b = 0; b <= buckets; b++) {
            next.push(start[b]!);
        }
        for (let k = 0; k < start[buckets]!; k++) {
            parts.push(0);
        }
        for (let p = 0; p < low.length; p++) {
            const last = WeilerAthertonPolygonClipper.bucketOf(high[p]!, origin, size, buckets);
            for (let b = WeilerAthertonPolygonClipper.bucketOf(low[p]!, origin, size, buckets); b <= last; b++) {
                parts[next[b]!] = p;
                next[b] = next[b]! + 1;
            }
        }
        return [origin, size];
    }

    /**
     * @return the bucket of a coordinate, which does not decrease with it, so the
     * bucket of a point between the ends of a part is between theirs
     */
    private static bucketOf(value: number, origin: number, size: number, buckets: number): number {
        if (!(size > 0)) {
            return 0;
        }
        const position = Math.floor((value - origin) / size);
        if (position < 0) return 0;
        if (position > buckets - 1) return buckets - 1;
        return position;
    }

    /** Builds the contours of `getClipPolyWA` and `getSubjectPolyWA` */
    private buildPolygonsWA(): void {
        this.clipPolyWA = null;
        this.subjectPolyWA = null;
        const usedBy: number[] = [];
        const subjectNodes: (_DoubleLinkedListNode<_VertexNode2D> | null)[] = [];
        const clipNodes: (_DoubleLinkedListNode<_VertexNode2D> | null)[] = [];
        for (let i = 0; i < this.nodeX.length; i++) {
            usedBy.push(0);
            subjectNodes.push(null);
            clipNodes.push(null);
        }
        for (let i = 0; i < this.loopNodes.length; i++) {
            const nodes = this.loopNodes[i]!;
            for (let j = 0; j < nodes.length; j++) {
                usedBy[nodes[j]!] = usedBy[nodes[j]!]! | (1 << this.loopOperand[i]!);
            }
        }
        this.subjectPolyWA = this.buildPolygonWA(WeilerAthertonPolygonClipper.SUBJECT, usedBy, subjectNodes);
        this.clipPolyWA = this.buildPolygonWA(WeilerAthertonPolygonClipper.CLIP, usedBy, clipNodes);
        for (let i = 0; i < this.nodeX.length; i++) {
            /// BORROW: element of `subjectNodes`; valid in this function
            const subjectNodeRef = subjectNodes[i] ?? null;
            /// BORROW: element of `clipNodes`; valid in this function
            const clipNodeRef = clipNodes[i] ?? null;
            if (subjectNodeRef !== null && clipNodeRef !== null) {
                subjectNodeRef.getData()!.setPairNode(clipNodeRef);
                clipNodeRef.getData()!.setPairNode(subjectNodeRef);
            }
        }
    }

    /// OWN (return): new object; the caller owns it
    private buildPolygonWA(
        operand: number,
        usedBy: number[],
        firstNodes: (_DoubleLinkedListNode<_VertexNode2D> | null)[],
    ): _Polygon2DWA {
        /// OWN: returned to the caller
        const polygon = new _Polygon2DWA();
        let first = true;
        for (let i = 0; i < this.loopNodes.length; i++) {
            if (this.loopOperand[i] !== operand) continue;
            if (!first) polygon.nextLoop();
            first = false;
            /// BORROW: element of `polygon.getLoops()`; valid in this function
            const contourRef = polygon.getLoops()[polygon.getLoops().length - 1]!;
            const nodes = this.loopNodes[i]!;
            for (let j = 0; j < nodes.length; j++) {
                const node = nodes[j]!;
                contourRef.addVertex(
                    this.nodeX[node]!,
                    this.nodeY[node]!,
                    this.nodeR[node]!,
                    this.nodeG[node]!,
                    this.nodeB[node]!,
                );
            }
            contourRef.setHole(this.loopArea(nodes) < 0);
            /// BORROW: result of `_CircularDoubleLinkedList.getHead`, result of `_DoubleLinkedListNode.getNext`; valid
            /// in this function
            let listNodeRef = contourRef.getVertices().getHead()!;
            for (let j = 0; j < nodes.length; j++) {
                const node = nodes[j]!;
                if ((this.nodeVertexOf[node]! & (1 << operand)) === 0) {
                    listNodeRef.getData()!.setFlags(WeilerAthertonPolygonClipper.INSERTED_CUT);
                }
                if (usedBy[node] === 3) {
                    contourRef.setClipped(true);
                }
                if (firstNodes[node] === null) {
                    firstNodes[node] = listNodeRef;
                }
                listNodeRef = listNodeRef.getNext();
            }
        }
        return polygon;
    }

    //= Walk ======================================================================

    /**
     * Walks the parts of the result of an operation into the contours of `outputRef`.
     * @param simplify true to remove the nodes between two collinear parts
     */
    /// BORROW: `outputRef`: valid during the call
    private walkContours(operation: number, outputRef: Polygon2D, simplify: boolean): void {
        // The groups with the result at one side, with the result at their left
        const from: number[] = [];
        const to: number[] = [];
        const inputEdge: number[] = [];
        for (let g = 0; g < this.groupFrom.length; g++) {
            const left = WeilerAthertonPolygonClipper.isInResult(operation, this.groupLeft[g]!);
            const right = WeilerAthertonPolygonClipper.isInResult(operation, this.groupRight[g]!);
            if (left && !right) {
                from.push(this.groupFrom[g]!);
                to.push(this.groupTo[g]!);
                inputEdge.push(this.groupInputEdge[g]!);
            } else if (right && !left) {
                from.push(this.groupTo[g]!);
                to.push(this.groupFrom[g]!);
                inputEdge.push(this.groupInputEdge[g]!);
            }
        }
        WeilerAthertonPolygonClipper.resetOutputPolygon(outputRef);

        // Outgoing parts of each node, in their order
        const firstOut: number[] = [];
        const nextOut: number[] = [];
        const used: number[] = [];
        const outDegree: number[] = [];
        for (let i = 0; i < this.nodeX.length; i++) {
            firstOut.push(-1);
            outDegree.push(0);
        }
        for (let i = 0; i < from.length; i++) {
            nextOut.push(-1);
            used.push(0);
        }
        for (let i = from.length - 1; i >= 0; i--) {
            nextOut[i] = firstOut[from[i]!]!;
            firstOut[from[i]!] = i;
            outDegree[from[i]!] = outDegree[from[i]!]! + 1;
        }

        let emptyOutput = true;
        for (let start = 0; start < from.length; start++) {
            if (used[start]) continue;
            // The nodes, and the input edge of the part going out of each one
            const contour: number[] = [];
            const contourEdges: number[] = [];
            let closed = false;
            let current = start;
            used[start] = 1;
            contour.push(from[start]!);
            contourEdges.push(inputEdge[start]!);
            while (true) {
                const node = to[current]!;
                const next = this.nextEdge(current, true, from, to, firstOut, nextOut, used);
                if (
                    node === from[start] &&
                    (next < 0 || this.nextEdge(current, false, from, to, firstOut, nextOut, used) === start)
                ) {
                    closed = true;
                    break;
                }
                if (next < 0) {
                    break;
                }
                contour.push(node);
                contourEdges.push(inputEdge[next]!);
                used[next] = 1;
                current = next;
            }
            if (!closed) {
                this.lastClipAbandoned = true;
                continue;
            }
            if (simplify) {
                this.removeInsertedNodes(contour, contourEdges, outDegree);
            }
            if (contour.length < 3) continue;
            if (!emptyOutput) outputRef.nextLoop();
            emptyOutput = false;
            for (let i = 0; i < contour.length; i++) {
                const node = contour[i]!;
                outputRef.addVertex(
                    this.nodeX[node]!,
                    this.nodeY[node]!,
                    this.nodeR[node]!,
                    this.nodeG[node]!,
                    this.nodeB[node]!,
                );
            }
        }
    }

    /**
     * The part that follows another one in a contour of the result: the one going
     * out of its end that turns most to the left.
     * @param onlyUnused true to consider only the parts not walked yet
     * @return the part, or -1 if there is none
     */
    private nextEdge(
        edge: number,
        onlyUnused: boolean,
        from: number[],
        to: number[],
        firstOut: number[],
        nextOut: number[],
        used: number[],
    ): number {
        const node = to[edge]!;
        const inX = this.nodeX[node]! - this.nodeX[from[edge]!]!;
        const inY = this.nodeY[node]! - this.nodeY[from[edge]!]!;
        let best = -1;
        let bestDot = 0;
        let bestCross = 0;
        let bestUpper = false;
        for (let candidate = firstOut[node]!; candidate >= 0; candidate = nextOut[candidate]!) {
            if (onlyUnused && used[candidate]) continue;
            const outX = this.nodeX[to[candidate]!]! - this.nodeX[node]!;
            const outY = this.nodeY[to[candidate]!]! - this.nodeY[node]!;
            // The turn, as a direction relative to the incoming one: its angle
            // is in (0, pi] in the upper half and in (-pi, 0] in the lower one
            const dot = inX * outX + inY * outY;
            const cross = inX * outY - inY * outX;
            const upper = cross > 0 || (cross === 0 && dot < 0);
            let better = best < 0;
            if (!better) {
                if (upper !== bestUpper) better = upper;
                else better = bestDot * cross - bestCross * dot > 0;
            }
            if (better) {
                best = candidate;
                bestDot = dot;
                bestCross = cross;
                bestUpper = upper;
            }
        }
        return best;
    }

    /**
     * Removes the nodes between two parts of the same input edge, if no other part
     * of the result goes out of them (a contour touching there would cross the
     * edge): the parts are again the input edge, and the contour keeps the
     * vertices of the operands and the nodes where it goes from an edge to
     * another one.
     * @param contourEdges the input edge of the part going out of each node
     */
    private removeInsertedNodes(contour: number[], contourEdges: number[], outDegree: number[]): void {
        let changed = true;
        while (changed && contour.length >= 3) {
            changed = false;
            for (let i = 0; i < contour.length && contour.length >= 3; i++) {
                const previous = (i + contour.length - 1) % contour.length;
                if (outDegree[contour[i]!] === 1 && contourEdges[previous] === contourEdges[i]) {
                    contour.splice(i, 1);
                    contourEdges.splice(i, 1);
                    i--;
                    changed = true;
                }
            }
        }
    }

    private orientation(a: number, b: number, c: number): number {
        return (
            (this.nodeX[b]! - this.nodeX[a]!) * (this.nodeY[c]! - this.nodeY[a]!) -
            (this.nodeY[b]! - this.nodeY[a]!) * (this.nodeX[c]! - this.nodeX[a]!)
        );
    }

    private distanceSquaredToSegment(x: number, y: number, a: number, b: number): number {
        const ax = this.nodeX[a]!;
        const ay = this.nodeY[a]!;
        let dx = this.nodeX[b]! - ax;
        let dy = this.nodeY[b]! - ay;
        const length2 = dx * dx + dy * dy;
        let t = 0;
        if (length2 > 0) {
            t = ((x - ax) * dx + (y - ay) * dy) / length2;
            if (t < 0) t = 0;
            if (t > 1) t = 1;
        }
        dx = ax + t * dx - x;
        dy = ay + t * dy - y;
        return dx * dx + dy * dy;
    }
}
