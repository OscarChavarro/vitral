package vsdk.toolkit.common.dataStructures;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;

/** A three-dimensional tree. Radius and distances are squared distances. */
public final class KDTree<T> {
    public static final double KD_MAX_RADIUS = 1e10;
    private final KDTreeAdapter<T> adapter;
    private final boolean copyData;
    /// OWN: root of the unbalanced part; released with all its nodes.
    private KDTreeNode<T> root;
    private BalancedKDTreeNode<T>[] balanced;
    private int numberOfNodes;
    private int unbalancedCount;
    private int balancedCount;
    private int firstLeaf;

    public KDTree(KDTreeAdapter<T> adapter, boolean copyData) {
        this.adapter = adapter;
        this.copyData = copyData;
    }

    /// BORROW: `valueRef`: element of the caller; the tree keeps its own copy if `copyData`, or
    /// this reference, which must then outlive the tree.
    public void addPoint(T valueRef, short flags) {
        T stored = copyData ? adapter.copy(valueRef) : valueRef;
        /// ARENA: node of this tree; released with the tree.
        KDTreeNode<T> nodeRef = new KDTreeNode<>(stored, flags);
        Vector3Dd point = adapter.getKDPosition(stored);
        /// BORROW: `nodeRef`; valid in this method.
        KDTreeNode<T> parentRef = null;
        /// ARENA: node of the same `KDTree`, or null; released with the tree.
        KDTreeNode<T> currentRef = root;
        while (currentRef != null) {
            parentRef = currentRef;
            int axis = currentRef.discriminator();
            currentRef = point.component(axis) <= adapter.getKDPosition(currentRef.getData()).component(axis)
                ? currentRef.getLoson() : currentRef.getHison();
        }
        if (parentRef == null) {
            root = nodeRef;
        } else {
            Vector3Dd parentPoint = adapter.getKDPosition(parentRef.getData());
            if (parentRef.getLoson() == null && parentRef.getHison() == null) {
                double dx = Math.abs(point.x() - parentPoint.x());
                double dy = Math.abs(point.y() - parentPoint.y());
                double dz = Math.abs(point.z() - parentPoint.z());
                int axis = dx > dy ? (dx > dz ? 0 : 2) : (dy > dz ? 1 : 2);
                parentRef.setDiscriminator(axis);
            }
            if (point.component(parentRef.discriminator()) <= parentPoint.component(parentRef.discriminator())) {
                parentRef.setLoson(nodeRef);
            } else {
                parentRef.setHison(nodeRef);
            }
        }
        ++numberOfNodes;
        ++unbalancedCount;
    }

    /// BORROW: `resultsRef`: array of the caller, filled with data that stays in the tree; valid
    /// during the call.
    /// BORROW: `distancesRef`: array of the caller to fill, or null; valid during the call.
    public int query(Vector3Dd point, int count, T[] resultsRef, double[] distancesRef, double radius, short excluded) {
        if (count <= 0) return 0;
        if (distancesRef == null && count > 1000) {
            Logger.reportMessage(this, Logger.ERROR, "KDTree::query", "Too many nodes requested");
            return 0;
        }
        KDQuery<T> q = new KDQuery<>();
        q.setPoint(point);
        q.setWanted(count);
        q.setResults(resultsRef);
        q.setDistances(distancesRef == null ? new double[1000] : distancesRef);
        q.setMaximumDistance(radius);
        q.setSquaredRadius(radius);
        q.setExcludeFlags(excluded);
        if (balanced != null) balancedQueryRec(0, q);
        if (root != null) queryRec(root, q);
        return q.getFound();
    }

    private double distance(T value, Vector3Dd point) {
        Vector3Dd position = adapter.getKDPosition(value);
        double d = position.x() - point.x();
        double result = d * d;
        d = position.y() - point.y();
        result += d * d;
        d = position.z() - point.z();
        result += d * d;
        return result;
    }

    private void consider(T data, int flags, KDQuery<T> q) {
        double dist = distance(data, q.getPoint());
        if (dist >= q.getMaximumDistance() || (flags & q.getExcludeFlags()) != 0) return;
        if (q.getFound() < q.getWanted()) {
            int child = q.getFound();
            q.getResults()[child] = data;
            q.getDistances()[child] = dist;
            while (child > 0) {
                int parent = (child - 1) >> 1;
                if (q.getDistances()[parent] >= q.getDistances()[child]) break;
                swapResults(q, parent, child);
                child = parent;
            }
            q.setFound(q.getFound() + 1);
            if (q.getFound() == q.getWanted()) q.setMaximumDistance(q.getDistances()[0]);
        } else {
            q.getResults()[0] = data;
            q.getDistances()[0] = dist;
            int parent = 0;
            int child = 1;
            while (child < q.getFound()) {
                if (q.getDistances()[child] <= q.getDistances()[parent]) {
                    if (++child >= q.getFound() || q.getDistances()[child] <= q.getDistances()[parent]) break;
                } else if (child + 1 < q.getFound() && q.getDistances()[child + 1] > q.getDistances()[child]) {
                    ++child;
                }
                swapResults(q, parent, child);
                parent = child;
                child = (parent << 1) + 1;
            }
            q.setMaximumDistance(q.getDistances()[0]);
        }
    }

    private void swapResults(KDQuery<T> q, int a, int b) {
        T value = q.getResults()[a]; q.getResults()[a] = q.getResults()[b]; q.getResults()[b] = value;
        double dist = q.getDistances()[a]; q.getDistances()[a] = q.getDistances()[b]; q.getDistances()[b] = dist;
    }

    /// BORROW: `nodeRef`: valid during the call.
    private void queryRec(KDTreeNode<T> nodeRef, KDQuery<T> q) {
        consider(nodeRef.getData(), nodeRef.getRawFlags(), q);
        double d = adapter.getKDPosition(nodeRef.getData()).component(nodeRef.discriminator()) - q.getPoint().component(nodeRef.discriminator());
        /// ARENA: node of the same `KDTree`, or null; released with the tree.
        KDTreeNode<T> nearRef = d >= 0 ? nodeRef.getLoson() : nodeRef.getHison();
        /// ARENA: node of the same `KDTree`, or null; released with the tree.
        KDTreeNode<T> farRef = d >= 0 ? nodeRef.getHison() : nodeRef.getLoson();
        if (nearRef != null) queryRec(nearRef, q);
        d *= d;
        if (farRef != null && ((q.getFound() < q.getWanted() && d < q.getSquaredRadius()) || d < q.getMaximumDistance())) queryRec(farRef, q);
    }

    private void balancedQueryRec(int index, KDQuery<T> q) {
        BalancedKDTreeNode<T> node = balanced[index];
        if (index < firstLeaf) {
            int axis = node.discriminator();
            double d = adapter.getKDPosition(node.getData()).component(axis) - q.getPoint().component(axis);
            int near = (index << 1) + 1;
            int far = near + 1;
            if (d < 0) { int temp = near; near = far; far = temp; }
            if (near < balancedCount) balancedQueryRec(near, q);
            d *= d;
            if (far < balancedCount && ((q.getFound() < q.getWanted() && d < q.getSquaredRadius()) || d < q.getMaximumDistance())) balancedQueryRec(far, q);
        }
        consider(node.getData(), node.flags(), q);
    }

    @SuppressWarnings("unchecked")
    public void balance() {
        if (unbalancedCount == 0) return;
        BalancedKDTreeNode<T>[] source = (BalancedKDTreeNode<T>[]) new BalancedKDTreeNode<?>[numberOfNodes];
        /// OWN: handed to the balanced part of the tree.
        BalancedKDTreeNode<T>[] dest = (BalancedKDTreeNode<T>[]) new BalancedKDTreeNode<?>[numberOfNodes];
        int count = 0;
        for (int i = 0; i < balancedCount; ++i) source[count++] = balanced[i];
        int[] next = {count};
        copyNodes(root, source, next);
        balanceRec(source, dest, 0, 0, numberOfNodes - 1);
        balanced = dest;
        balancedCount = numberOfNodes;
        firstLeaf = (balancedCount + 1) / 2;
        root = null;
        unbalancedCount = 0;
    }

    /// ARENA: `nodeRef`: node of the same `KDTree`, or null; released with the tree.
    private void copyNodes(KDTreeNode<T> nodeRef, BalancedKDTreeNode<T>[] dest, int[] index) {
        if (nodeRef == null) return;
        dest[index[0]++] = new BalancedKDTreeNode<>(nodeRef.getData(), nodeRef.getFlags());
        copyNodes(nodeRef.getLoson(), dest, index);
        copyNodes(nodeRef.getHison(), dest, index);
    }

    /// BORROW: `destRef`: valid during the call.
    private void balanceRec(BalancedKDTreeNode<T>[] source, BalancedKDTreeNode<T>[] destRef, int index, int low, int high) {
        if (low == high) { destRef[index] = source[low]; destRef[index].setDiscriminator(0); return; }
        int axis = bestAxis(source, low, high);
        int median = select(source, low, high, axis);
        destRef[index] = source[median];
        destRef[index].setDiscriminator(axis);
        if (low < median) balanceRec(source, destRef, (index << 1) + 1, low, median - 1);
        if (high > median) balanceRec(source, destRef, (index << 1) + 2, median + 1, high);
    }

    private int bestAxis(BalancedKDTreeNode<T>[] nodes, int low, int high) {
        double[] min = {Float.MAX_VALUE, Float.MAX_VALUE, Float.MAX_VALUE};
        double[] max = {-Float.MAX_VALUE, -Float.MAX_VALUE, -Float.MAX_VALUE};
        for (int i = low; i <= high; ++i) {
            Vector3Dd p = adapter.getKDPosition(nodes[i].getData());
            for (int axis = 0; axis < 3; ++axis) {
                double v = p.component(axis);
                if (v < min[axis]) min[axis] = v;
                if (v > max[axis]) max[axis] = v;
            }
        }
        int axis = 0;
        double spread = max[0] - min[0];
        if (max[1] - min[1] > spread) { axis = 1; spread = max[1] - min[1]; }
        if (max[2] - min[2] > spread) axis = 2;
        return axis;
    }

    private double value(BalancedKDTreeNode<T>[] nodes, int index, int axis) {
        return adapter.getKDPosition(nodes[index].getData()).component(axis);
    }
    private void swap(BalancedKDTreeNode<T>[] nodes, int a, int b) {
        BalancedKDTreeNode<T> temp = nodes[a]; nodes[a] = nodes[b]; nodes[b] = temp;
    }
    private int select(BalancedKDTreeNode<T>[] nodes, int low, int high, int axis) {
        int n = high - low + 1;
        int fl = (int)(Math.log(n + 0.1) / Math.log(2));
        int power = 1 << fl;
        int last = n - (power - 1);
        int half = power / 2;
        int median = low + (last < half ? last + half - 1 : half + half - 1);
        while (true) {
            if (high <= low) return median;
            if (high == low + 1) {
                if (value(nodes, low, axis) > value(nodes, high, axis)) swap(nodes, low, high);
                return median;
            }
            int middle = (low + high + 1) / 2;
            if (value(nodes, middle, axis) > value(nodes, high, axis)) swap(nodes, middle, high);
            if (value(nodes, low, axis) > value(nodes, high, axis)) swap(nodes, low, high);
            if (value(nodes, middle, axis) > value(nodes, low, axis)) swap(nodes, middle, low);
            swap(nodes, middle, low + 1);
            int ll = low + 1, hh = high;
            while (true) {
                do { ++ll; } while (value(nodes, low, axis) > value(nodes, ll, axis));
                do { --hh; } while (value(nodes, hh, axis) > value(nodes, low, axis));
                if (hh < ll) break;
                swap(nodes, ll, hh);
            }
            swap(nodes, low, hh);
            if (hh <= median) low = ll;
            if (hh >= median) high = hh - 1;
        }
    }

    public int getBalancedCount() { return balancedCount; }
    public int getUnbalancedCount() { return unbalancedCount; }
    public int getFirstLeaf() { return firstLeaf; }
    public BalancedKDTreeNode<T> getBalancedNode(int index) { return balanced[index]; }
    public void iterateNodes(KDTreeVisitor<T> visitor) {
        if (unbalancedCount > 0) {
            Logger.reportMessage(this, Logger.ERROR, "KDTree::iterateNodes", "Cannot iterate unbalanced trees");
            return;
        }
        for (int i = 0; i < balancedCount; ++i) visitor.visit(balanced[i].getData());
    }
}
