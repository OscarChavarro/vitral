import { Logger } from "../logging/Logger.js";
import type { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { BalancedKDTreeNode } from "./BalancedKDTreeNode.js";
import { KDTreeNode } from "./KDTreeNode.js";
import { KDQuery } from "./KDQuery.js";
import type { KDTreeAdapter } from "./KDTreeAdapter.js";
import type { KDTreeVisitor } from "./KDTreeVisitor.js";

/** Three-dimensional tree. Radius and distances are squared distances. */
export class KDTree<T> {
    public static readonly KD_MAX_RADIUS = 1e10;
    /// OWN: root of the unbalanced part; released with all its nodes with this object
    private root: KDTreeNode<T> | null = null;
    /// OWN: nodes of the balanced part; released with this tree
    private balanced: BalancedKDTreeNode<T>[] | null = null;
    private numberOfNodes = 0;
    private unbalancedCount = 0;
    private balancedCount = 0;
    private firstLeaf = 0;

    /// BORROW: `adapterRef`: adapter of the caller; must outlive this tree
    public constructor(
        private readonly adapterRef: KDTreeAdapter<T>,
        private readonly copyData = true,
    ) {}

    /// BORROW: `valueRef`: element of the caller; the tree keeps its own copy if `copyData`, or this reference, which
    /// must then outlive the tree
    public addPoint(valueRef: T, flags: number): void {
        const stored = this.copyData ? this.adapterRef.copy(valueRef) : valueRef;
        /// ARENA: node of this tree, released with its owner; valid in this function
        const nodeRef = new KDTreeNode(stored, flags);
        const point = this.adapterRef.getKDPosition(stored);
        /// BORROW: `currentRef`; valid in this function
        let parentRef: KDTreeNode<T> | null = null;
        /// ARENA: attribute `root`, result of `KDTreeNode.getLoson`, result of `KDTreeNode.getHison`; valid in this
        /// function
        let currentRef = this.root;
        while (currentRef !== null) {
            parentRef = currentRef;
            const axis = currentRef.discriminator();
            currentRef =
                point.component(axis) <= this.adapterRef.getKDPosition(currentRef.getData()).component(axis)
                    ? currentRef.getLoson()
                    : currentRef.getHison();
        }
        if (parentRef === null) {
            this.root = nodeRef;
        } else {
            const parentPoint = this.adapterRef.getKDPosition(parentRef.getData());
            if (parentRef.getLoson() === null && parentRef.getHison() === null) {
                const dx = Math.abs(point.x() - parentPoint.x());
                const dy = Math.abs(point.y() - parentPoint.y());
                const dz = Math.abs(point.z() - parentPoint.z());
                const axis = dx > dy ? (dx > dz ? 0 : 2) : dy > dz ? 1 : 2;
                parentRef.setDiscriminator(axis);
            }
            if (point.component(parentRef.discriminator()) <= parentPoint.component(parentRef.discriminator()))
                parentRef.setLoson(nodeRef);
            else parentRef.setHison(nodeRef);
        }
        ++this.numberOfNodes;
        ++this.unbalancedCount;
    }

    /// BORROW: `resultsRef`: array of the caller, filled with data that stays in the tree; valid during the call
    /// BORROW: `distancesRef`: array of the caller to fill, or null; valid during the call
    public query(
        point: Vector3Dd,
        count: number,
        resultsRef: T[],
        distancesRef: number[] | null,
        radius = KDTree.KD_MAX_RADIUS,
        excluded = 0,
    ): number {
        if (count <= 0) return 0;
        if (distancesRef === null && count > 1000) {
            Logger.reportMessage(this, Logger.ERROR, "KDTree::query", "Too many nodes requested");
            return 0;
        }
        /// OWN: released at the end of this function
        const q = new KDQuery(
            point,
            count,
            resultsRef,
            distancesRef ?? new Array<number>(1000).fill(0),
            radius,
            radius,
            excluded,
        );
        if (this.balanced !== null) this.balancedQueryRec(0, q);
        if (this.root !== null) this.queryRec(this.root, q);
        return q.getFound();
    }
    private distance(value: T, point: Vector3Dd): number {
        const position = this.adapterRef.getKDPosition(value);
        let d = position.x() - point.x();
        let result = d * d;
        d = position.y() - point.y();
        result = result + d * d;
        d = position.z() - point.z();
        return result + d * d;
    }
    /// BORROW: `qRef`: valid during the call
    private consider(data: T, flags: number, qRef: KDQuery<T>): void {
        const dist = this.distance(data, qRef.getPoint());
        if (dist >= qRef.getMaximumDistance() || (flags & qRef.getExcludeFlags()) !== 0) return;
        if (qRef.getFound() < qRef.getWanted()) {
            let child = qRef.getFound();
            qRef.getResults()[child] = data;
            qRef.getDistances()[child] = dist;
            while (child > 0) {
                const parent = (child - 1) >> 1;
                if (qRef.getDistances()[parent]! >= qRef.getDistances()[child]!) break;
                this.swapResults(qRef, parent, child);
                child = parent;
            }
            qRef.setFound(qRef.getFound() + 1);
            if (qRef.getFound() === qRef.getWanted()) qRef.setMaximumDistance(qRef.getDistances()[0]!);
        } else {
            qRef.getResults()[0] = data;
            qRef.getDistances()[0] = dist;
            let parent = 0;
            let child = 1;
            while (child < qRef.getFound()) {
                if (qRef.getDistances()[child]! <= qRef.getDistances()[parent]!) {
                    if (++child >= qRef.getFound() || qRef.getDistances()[child]! <= qRef.getDistances()[parent]!)
                        break;
                } else if (
                    child + 1 < qRef.getFound() &&
                    qRef.getDistances()[child + 1]! > qRef.getDistances()[child]!
                ) {
                    ++child;
                }
                this.swapResults(qRef, parent, child);
                parent = child;
                child = (parent << 1) + 1;
            }
            qRef.setMaximumDistance(qRef.getDistances()[0]!);
        }
    }
    /// BORROW: `qRef`: valid during the call
    private swapResults(qRef: KDQuery<T>, a: number, b: number): void {
        const value = qRef.getResults()[a]!;
        qRef.getResults()[a] = qRef.getResults()[b]!;
        qRef.getResults()[b] = value;
        const dist = qRef.getDistances()[a]!;
        qRef.getDistances()[a] = qRef.getDistances()[b]!;
        qRef.getDistances()[b] = dist;
    }
    /// BORROW: `nodeRef`, `qRef`: valid during the call
    private queryRec(nodeRef: KDTreeNode<T>, qRef: KDQuery<T>): void {
        this.consider(nodeRef.getData(), nodeRef.getRawFlags(), qRef);
        let d =
            this.adapterRef.getKDPosition(nodeRef.getData()).component(nodeRef.discriminator()) -
            qRef.getPoint().component(nodeRef.discriminator());
        /// ARENA: result of `KDTreeNode.getLoson`, result of `KDTreeNode.getHison`; valid in this function
        const nearRef = d >= 0 ? nodeRef.getLoson() : nodeRef.getHison();
        /// ARENA: result of `KDTreeNode.getHison`, result of `KDTreeNode.getLoson`; valid in this function
        const farRef = d >= 0 ? nodeRef.getHison() : nodeRef.getLoson();
        if (nearRef !== null) this.queryRec(nearRef, qRef);
        d = d * d;
        if (
            farRef !== null &&
            ((qRef.getFound() < qRef.getWanted() && d < qRef.getSquaredRadius()) || d < qRef.getMaximumDistance())
        )
            this.queryRec(farRef, qRef);
    }
    /// BORROW: `qRef`: valid during the call
    private balancedQueryRec(index: number, qRef: KDQuery<T>): void {
        const node = this.balanced![index]!;
        if (index < this.firstLeaf) {
            const axis = node.discriminator();
            let d = this.adapterRef.getKDPosition(node.getData()).component(axis) - qRef.getPoint().component(axis);
            let near = (index << 1) + 1;
            let far = near + 1;
            if (d < 0) {
                const temp = near;
                near = far;
                far = temp;
            }
            if (near < this.balancedCount) this.balancedQueryRec(near, qRef);
            d = d * d;
            if (
                far < this.balancedCount &&
                ((qRef.getFound() < qRef.getWanted() && d < qRef.getSquaredRadius()) || d < qRef.getMaximumDistance())
            )
                this.balancedQueryRec(far, qRef);
        }
        this.consider(node.getData(), node.flags(), qRef);
    }
    public balance(): void {
        if (this.unbalancedCount === 0) return;
        const source: BalancedKDTreeNode<T>[] = [];
        /// OWN: kept in attribute `balanced`
        const dest: BalancedKDTreeNode<T>[] = new Array(this.numberOfNodes);
        if (this.balanced !== null) source.push(...this.balanced);
        this.copyNodes(this.root, source);
        this.balanceRec(source, dest, 0, 0, this.numberOfNodes - 1);
        this.balanced = dest;
        this.balancedCount = this.numberOfNodes;
        this.firstLeaf = Math.trunc((this.balancedCount + 1) / 2);
        this.root = null;
        this.unbalancedCount = 0;
    }
    /// BORROW: `nodeRef`: valid during the call
    private copyNodes(nodeRef: KDTreeNode<T> | null, dest: BalancedKDTreeNode<T>[]): void {
        if (nodeRef === null) return;
        dest.push(new BalancedKDTreeNode(nodeRef.getData(), nodeRef.getFlags()));
        this.copyNodes(nodeRef.getLoson(), dest);
        this.copyNodes(nodeRef.getHison(), dest);
    }
    /// BORROW: `sourceRef`, `destRef`: valid during the call
    private balanceRec(
        sourceRef: BalancedKDTreeNode<T>[],
        destRef: BalancedKDTreeNode<T>[],
        index: number,
        low: number,
        high: number,
    ): void {
        if (low === high) {
            destRef[index] = sourceRef[low]!;
            destRef[index]!.setDiscriminator(0);
            return;
        }
        const axis = this.bestAxis(sourceRef, low, high);
        const median = this.select(sourceRef, low, high, axis);
        destRef[index] = sourceRef[median]!;
        destRef[index]!.setDiscriminator(axis);
        if (low < median) this.balanceRec(sourceRef, destRef, (index << 1) + 1, low, median - 1);
        if (high > median) this.balanceRec(sourceRef, destRef, (index << 1) + 2, median + 1, high);
    }
    private bestAxis(nodes: BalancedKDTreeNode<T>[], low: number, high: number): number {
        const min = [Number.MAX_VALUE, Number.MAX_VALUE, Number.MAX_VALUE];
        const max = [-Number.MAX_VALUE, -Number.MAX_VALUE, -Number.MAX_VALUE];
        for (let i = low; i <= high; ++i) {
            const point = this.adapterRef.getKDPosition(nodes[i]!.getData());
            for (let axis = 0; axis < 3; ++axis) {
                const value = point.component(axis);
                if (value < min[axis]!) min[axis] = value;
                if (value > max[axis]!) max[axis] = value;
            }
        }
        let axis = 0;
        let spread = max[0]! - min[0]!;
        if (max[1]! - min[1]! > spread) {
            axis = 1;
            spread = max[1]! - min[1]!;
        }
        if (max[2]! - min[2]! > spread) axis = 2;
        return axis;
    }
    private value(nodes: BalancedKDTreeNode<T>[], index: number, axis: number): number {
        return this.adapterRef.getKDPosition(nodes[index]!.getData()).component(axis);
    }
    private swap(nodes: BalancedKDTreeNode<T>[], a: number, b: number): void {
        /// BORROW: element of `nodes`; valid in this function
        const tempRef = nodes[a]!;
        nodes[a] = nodes[b]!;
        nodes[b] = tempRef;
    }
    private select(nodes: BalancedKDTreeNode<T>[], low: number, high: number, axis: number): number {
        const n = high - low + 1;
        const power = 1 << Math.trunc(Math.log(n + 0.1) / Math.log(2));
        const last = n - (power - 1);
        const half = power >> 1;
        const median = low + (last < half ? last + half - 1 : half + half - 1);
        while (true) {
            if (high <= low) return median;
            if (high === low + 1) {
                if (this.value(nodes, low, axis) > this.value(nodes, high, axis)) this.swap(nodes, low, high);
                return median;
            }
            const middle = Math.trunc((low + high + 1) / 2);
            if (this.value(nodes, middle, axis) > this.value(nodes, high, axis)) this.swap(nodes, middle, high);
            if (this.value(nodes, low, axis) > this.value(nodes, high, axis)) this.swap(nodes, low, high);
            if (this.value(nodes, middle, axis) > this.value(nodes, low, axis)) this.swap(nodes, middle, low);
            this.swap(nodes, middle, low + 1);
            let ll = low + 1,
                hh = high;
            while (true) {
                do {
                    ++ll;
                } while (this.value(nodes, low, axis) > this.value(nodes, ll, axis));
                do {
                    --hh;
                } while (this.value(nodes, hh, axis) > this.value(nodes, low, axis));
                if (hh < ll) break;
                this.swap(nodes, ll, hh);
            }
            this.swap(nodes, low, hh);
            if (hh <= median) low = ll;
            if (hh >= median) high = hh - 1;
        }
    }
    public getBalancedCount(): number {
        return this.balancedCount;
    }
    public getUnbalancedCount(): number {
        return this.unbalancedCount;
    }
    public getFirstLeaf(): number {
        return this.firstLeaf;
    }
    public getBalancedNode(index: number): BalancedKDTreeNode<T> {
        return this.balanced![index]!;
    }
    public iterateNodes(visitor: KDTreeVisitor<T>): void {
        if (this.unbalancedCount > 0) {
            Logger.reportMessage(this, Logger.ERROR, "KDTree::iterateNodes", "Cannot iterate unbalanced trees");
            return;
        }
        for (let i = 0; i < this.balancedCount; ++i) visitor.visit(this.balanced![i]!.getData());
    }
}
