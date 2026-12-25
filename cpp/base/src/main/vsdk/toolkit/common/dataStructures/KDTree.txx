
#include "java/lang/Float.h"
#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/dataStructures/KDQuery.h"

template<typename T>
KDTree<T>::KDTree(bool CopyData) {
    numberOfNodes = 0;

    unbalancedCount = 0;
    root = nullptr;

    balancedCount = 0;
    balancedRootNode = nullptr;

    copyData = CopyData;

    firstLeaf = 0;
}

template<typename T>
void
KDTree<T>::deleteNodes(KDTreeNode<T> *node, bool deleteData) {
    if ( node == nullptr ) {
        return;
    }

    deleteNodes(node->getLoson(), deleteData);
    deleteNodes(node->getHison(), deleteData);

    if ( deleteData ) {
        delete node->getData();
    }

    delete node;
}

template<typename T>
void
KDTree<T>::deleteBNodes(bool deleteData) {
    if ( balancedRootNode == nullptr ) {
        return;
    }

    if ( deleteData ) {
        for ( int node = 0; node < balancedCount; node++ ) {
            delete balancedRootNode[node].getData();
        }
    }

    delete[] balancedRootNode;
    balancedRootNode = nullptr;
}

template<typename T>
KDTree<T>::~KDTree() {
    deleteNodes(root, copyData);
    root = nullptr;
    deleteBNodes(copyData);
}

/**
Add a point in the kd tree, this is always to the unbalanced part
*/
template<typename T>
void
KDTree<T>::addPoint(T *data, short flags) {
    // Add the point to the unbalanced part
    KDTreeNode<T> *node;
    bool belongsToLoson = false;
    KDTreeNode<T> *newNode;
    KDTreeNode<T> *parent;
    const Vector3Dd &position = data->getKDPosition();
    const double newPoint[3] = {position.x(), position.y(), position.z()};
    int discriminator;

    newNode = new KDTreeNode<T>;

    try {
        newNode->setData(copyData ? new T(*data) : data);
    } catch ( ... ) {
        delete newNode;
        throw;
    }
    newNode->setRawFlags(flags);
    newNode->setDiscriminator(0); // Default

    newNode->setLoson(nullptr);
    newNode->setHison(nullptr);

    numberOfNodes++;
    unbalancedCount++;

    node = root;
    parent = nullptr;

    while ( node != nullptr ) {
        parent = node; // The parent

        discriminator = parent->discriminator();

        // Test discriminator
        belongsToLoson = newPoint[discriminator] <= coordinate(parent->getData(), discriminator);
        node = belongsToLoson ? parent->getLoson() : parent->getHison();
    }

    if ( (parent != nullptr) && (parent->getLoson() == nullptr) && (parent->getHison() == nullptr) ) {
        // Choose an appropriate discriminator for the parent
        double dx;
        double dy;
        double dz;
        const Vector3Dd &parentPosition = parent->getData()->getKDPosition();
        const double customNodeData[3] = {parentPosition.x(), parentPosition.y(), parentPosition.z()};

        dx = java::Math::abs(newPoint[0] - customNodeData[0]);
        dy = java::Math::abs(newPoint[1] - customNodeData[1]);
        dz = java::Math::abs(newPoint[2] - customNodeData[2]);

        if ( dx > dy ) {
            if ( dx > dz ) {
                discriminator = 0;
            } else {
                discriminator = 2;
            }
        } else {
            if ( dy > dz ) {
                discriminator = 1;
            } else {
                discriminator = 2;
            }
        }

        parent->setDiscriminator(discriminator);

        // Choose correct side
        if ( newPoint[discriminator] <= customNodeData[discriminator] ) {
            parent->setLoson(newNode);
        } else {
            parent->setHison(newNode);
        }
    } else if ( parent == nullptr ) {
        root = newNode;
    } else if ( belongsToLoson ) {
        // The discriminator is fixed...
        parent->setLoson(newNode);
    } else {
        parent->setHison(newNode);
    }
}

template<typename T>
template<typename Visitor>
void KDTree<T>::iterateNodes(Visitor &visitor) {
    if ( unbalancedCount > 0 ) {
        Logger::reportMessage("KDTree", Logger::ERROR, "KDTree::iterateNodes", "Cannot iterate unbalanced trees");
        return;
    }
    for ( int i = 0; i < balancedCount; ++i ) {
        visitor.visit(*balancedRootNode[i].getData());
    }
}

/**
Query the kd tree : both balanced and unbalanced parts taken into
account ! (The balanced part is searched first)
*/
template<typename T>
int
KDTree<T>::query(
    const Vector3Dd &position,
    int N,
    T **results,
    double *inDistances,
    double radius,
    short excludeFlags)
{
    KDQuery<T> queryData;
    const double point[3] = {position.x(), position.y(), position.z()};
    int numberFound;
    double localDistances[1000];
    double *usedDistances;

    if ( N <= 0 ) {
        return 0;
    }

    if ( inDistances == nullptr ) {
        if ( N > 1000 ) {
            Logger::reportMessage("KDTree", Logger::ERROR, "KDTree::query", "Too many nodes requested");
            return 0;
        }
        usedDistances = localDistances;
    } else {
        usedDistances = inDistances;
    }

    // Fill in static class data
    queryData.setPoint(point);
    queryData.setWantedN(N);
    queryData.setFoundN(0);
    queryData.setResults(results);
    queryData.setDistances(usedDistances);
    queryData.setMaximumDistance(radius);
    queryData.setSqrRadius(radius);
    queryData.setExcludeFlags(excludeFlags);
    queryData.setNotFilled(true);

    if ( excludeFlags == 0 ) {
        if ( balancedRootNode != nullptr ) balancedQueryRec<false>(0, queryData);
        if ( root != nullptr ) queryRec<false>(root, queryData);
    } else {
        if ( balancedRootNode != nullptr ) balancedQueryRec<true>(0, queryData);
        if ( root != nullptr ) queryRec<true>(root, queryData);
    }

    numberFound = queryData.getFoundN();

    return numberFound;
}

/**
Distance calculation
*/
template<typename T>
inline double
KDTree<T>::sqrDistance3D(const T *data, const double *b) {
    double result;
    double tmp;

    const Vector3Dd &a = data->getKDPosition();
    tmp = a.x() - b[0];
    result = tmp * tmp;

    tmp = a.y() - b[1];
    result += tmp * tmp;

    tmp = a.z() - b[2];
    result += tmp * tmp;

    return result;
}

/**
Max heap stuff
Adapted from patched POVRAY (megasrc), who took it from Sejwick
*/
template<typename T>
inline void
KDTree<T>::fixUp(KDQuery<T> &queryData) {
    // Ripple the node (qdat_s.foundN) upward. There are qdat_s.foundN + 1 nodes
    // in the tree
    int son;
    int parent;
    double tmpDist;
    T *tmpData;

    son = queryData.getFoundN();
    parent = (son - 1) >> 1;  // Root of tree == index 0 so parent = any son - 1 / 2

    while ( (son > 0) && queryData.getDistances()[parent] < queryData.getDistances()[son] ) {
        tmpDist = queryData.getDistances()[parent];
        tmpData = queryData.getResults()[parent];

        queryData.getDistances()[parent] = queryData.getDistances()[son];
        queryData.getResults()[parent] = queryData.getResults()[son];

        queryData.getDistances()[son] = tmpDist;
        queryData.getResults()[son] = tmpData;

        son = parent;
        parent = (son - 1) >> 1;
    }
}

template<typename T>
inline void
KDTree<T>::mhInsert(KDQuery<T> &queryData, T *data, double dist) {
    queryData.getDistances()[queryData.getFoundN()] = dist;
    queryData.getResults()[queryData.getFoundN()] = data;

    KDTree<T>::fixUp(queryData);

    // If all the photons are filled, we can use the actual maximum distance
    queryData.setFoundN(queryData.getFoundN() + 1);
    if ( queryData.getFoundN() == queryData.getWantedN() ) {
        queryData.setMaximumDistance(queryData.getDistances()[0]);
        queryData.setNotFilled(false);
    }
}

template<typename T>
inline void
KDTree<T>::fixDown(KDQuery<T> &queryData) {
    // Ripple the top node, which may not be max anymore downwards
    // There are qdat_s.foundN nodes in the tree, starting at index 0
    int son;
    int parent;
    double tmpDist;
    T *tmpData;

    int max = queryData.getFoundN();

    parent = 0;
    son = 1;

    while ( son < max ) {
        if ( queryData.getDistances()[son] <= queryData.getDistances()[parent] ) {
            if ((++son >= max) || queryData.getDistances()[son] <= queryData.getDistances()[parent] ) {
                return; // Node in place, left son and right son smaller
            }
        } else {
            if ((son + 1 < max) && queryData.getDistances()[son + 1] > queryData.getDistances()[son] ) {
                son++; // Take maximum of the two sons
            }
        }

        // Swap because son > parent
        tmpDist = queryData.getDistances()[parent];
        tmpData = queryData.getResults()[parent];

        queryData.getDistances()[parent] = queryData.getDistances()[son];
        queryData.getResults()[parent] = queryData.getResults()[son];

        queryData.getDistances()[son] = tmpDist;
        queryData.getResults()[son] = tmpData;

        parent = son;
        son = (parent << 1) + 1;
    }
}

template<typename T>
inline void
KDTree<T>::mhReplaceMax(KDQuery<T> &queryData, T *data, double dist) {
    // Top = maximum element. Replace it with new and ripple down
    // The heap is full (foundN == wantedN), but this is not required

    queryData.getDistances()[0] = dist; // Top
    queryData.getResults()[0] = data;

    KDTree<T>::fixDown(queryData);

    queryData.setMaximumDistance(queryData.getDistances()[0]); // Max = top of heap
}

/**
Query_rec for the unbalanced kd tree part
*/
template<typename T>
template<bool FilterFlags>
void
KDTree<T>::queryRec(const KDTreeNode<T> *node, KDQuery<T> &queryData) {
    int discriminator = node->discriminator();
    double dist;
    const KDTreeNode<T> *nearNode;
    const KDTreeNode<T> *farNode;

    dist = sqrDistance3D(node->getData(), queryData.getPoint());

    if ( dist < queryData.getMaximumDistance() && (!FilterFlags || (node->getFlags() & queryData.getExcludeFlags()) == 0) ) {
        if ( queryData.isNotFilled() ) {
            // Add this point anyway, because we haven't got enough positions yet.
            // We have to check for the radius only here, since if N positions
            // are added, maximumDistance <= radius
            mhInsert(queryData, node->getData(), dist);
        } else {
            // Add point if distance < maximumDistance
            mhReplaceMax(queryData, node->getData(), dist);
        }
    }

    // Reuse distance
    dist = coordinate(node->getData(), discriminator) - queryData.getPoint()[discriminator];

    if ( dist >= 0.0 ) {
        nearNode = node->getLoson();
        farNode = node->getHison();
    } else {
        nearNode = node->getHison();
        farNode = node->getLoson();
    }

    // Always call near node recursively
    if ( nearNode ) {
        queryRec<FilterFlags>(nearNode, queryData);
    }

    dist *= dist; // Square distance to the separator plane
    if ( farNode && (((queryData.getFoundN() < queryData.getWantedN()) &&
        (dist < queryData.getSqrRadius())) ||
        (dist < queryData.getMaximumDistance())) ) {
        // Discriminator line closer than maximumDistance : nearer positions can lie
        // on the far side. Or there are still not enough nodes found
        queryRec<FilterFlags>(farNode, queryData);
    }
}

/**
Query_rec for the unbalanced kd tree part
*/
template<typename T>
template<bool FilterFlags>
void
KDTree<T>::balancedQueryRec(int index, KDQuery<T> &queryData) {
    const BalancedKDTreeNode<T> &node = balancedRootNode[index];
    int discr = node.discriminator();
    double dist;
    int nearIndex;
    int farIndex;

    // Recursive call to the child nodes

    // Test discr (reuse distance)
    if ( index < firstLeaf ) {
        dist = coordinate(node.getData(), discr) - queryData.getPoint()[discr];

        if ( dist >= 0.0 ) {
            nearIndex = (index << 1) + 1; // node loson
            farIndex = nearIndex + 1; // node hison
        } else {
            farIndex = (index << 1) + 1; // node loson
            nearIndex = farIndex + 1; // node hison
        }

        // Always call near node recursively
        if ( nearIndex < balancedCount ) {
            balancedQueryRec<FilterFlags>(nearIndex, queryData);
        }

        dist *= dist; // Square distance to the separator plane
        if ((farIndex < balancedCount) && (((queryData.isNotFilled()) && // qdat_s.foundN < qdat_s.wantedN
                                            (dist < queryData.getSqrRadius())) ||
                                         (dist < queryData.getMaximumDistance())) ) {
            // Discriminator line closer than maximumDistance : nearer positions can lie
            // on the far side. Or there are still not enough nodes found
            balancedQueryRec<FilterFlags>(farIndex, queryData);
        }
    }

    dist = sqrDistance3D(node.getData(), queryData.getPoint());

    if ( dist < queryData.getMaximumDistance() && (!FilterFlags || (node.getFlags() & queryData.getExcludeFlags()) == 0) ) {
        if ( queryData.isNotFilled() ) {
            // Add this point anyway, because we haven't got enough positions yet.
            // We have to check for the radius only here, since if N positions
            // are added, maximumDistance <= radius
            mhInsert(queryData, node.getData(), dist);
        } else {
            // Add point if distance < maximumDistance
            mhReplaceMax(queryData, node.getData(), dist);
        }
    }
}

template<typename T>
void
KDTreeNode<T>::findMinMaxDepth(int depth, int *minDepth, int *maxDepth) const {
    if ( (loson == nullptr) && (hison == nullptr) ) {
        *maxDepth = java::Math::max(*maxDepth, depth);
        *minDepth = java::Math::min(*minDepth, depth);
    } else {
        if ( loson ) {
            loson->findMinMaxDepth(depth + 1, minDepth, maxDepth);
        }
        if ( hison ) {
            hison->findMinMaxDepth(depth + 1, minDepth, maxDepth);
        }
    }
}

/**
This Quick select routine is adapted from the algorithm described in
"Numerical recipes in C", Second Edition,
Cambridge University Press, 1992, Section 8.5, ISBN 0-521-43108-5
*/
template<typename T>
inline void
KDTree<T>::bkdswap(BalancedKDTreeNode<T> root[], int a, int b) {
    BalancedKDTreeNode<T> tmp = root[a];
    root[a] = root[b];
    root[b] = tmp;
}

template<typename T>
inline double
KDTree<T>::bkdval(BalancedKDTreeNode<T> root[], int index, int discr) {
    return coordinate(root[index].getData(), discr);
}

template<typename T>
inline void
KDTree<T>::eSwap(BalancedKDTreeNode<T> broot[], int a, int b) {
    KDTree<T>::bkdswap(broot, a, b);
}

template<typename T>
inline double
KDTree<T>::eVal(BalancedKDTreeNode<T> broot[], int index, int discr) {
    return KDTree<T>::bkdval(broot, index, discr);
}

template<typename T>
int
KDTree<T>::getBalancedMedian(int low, int high) {
    int N = high - low + 1;  // High inclusive

    if ( N <= 1 ) {
        return low;
    }

    int FL;
    // Add 0.1 because integer powers of 2 sometimes gave a smaller FL (8 -> 2)
    FL = static_cast<int>(java::Math::log(N + 0.1) / M_LN2);

    int P2FL = (1 << FL); // 2^FL
    int LASTN = N - (P2FL - 1);  // Number of elements on last level
    int LASTS_2 = P2FL / 2; // Half the room for elements on last level
    int left;

    if ( LASTN < LASTS_2 ) {
        // All in left subtree
        left = LASTN + (LASTS_2 - 1);
    } else {
        // Full bottom level in left subtree
        left = LASTS_2 + LASTS_2 - 1;
        // Rest in right subtree
    }

    return low + left;
}

/**
Return index of median element
*/
template<typename T>
int
KDTree<T>::quickSelect(BalancedKDTreeNode<T> broot[], int low, int high, int discr) {
    int median;
    int middle;
    int ll;
    int hh;

    median = KDTree<T>::getBalancedMedian(low, high);

    for ( ;; ) {
        if ( high <= low ) {
            // One element only
            return median;
        }

        if ( high == low + 1 ) {
            // Two elements only
            if ( eVal(broot, low, discr) > eVal(broot, high, discr) ) {
                eSwap(broot, low, high);
            }
            return median;
        }

        // Find median of low, middle and high volumeListsOfItems; swap into position low
        middle = (low + high + 1) / 2;
        if ( eVal(broot, middle, discr) > eVal(broot, high, discr) ) {
            eSwap(broot, middle, high);
        }
        if ( eVal(broot, low, discr) > eVal(broot, high, discr) ) {
            eSwap(broot, low, high);
        }
        if ( eVal(broot, middle, discr) > eVal(broot, low, discr) ) {
            eSwap(broot, middle, low);
        }

        // Swap low item (now in position middle) into position (low + 1)
        eSwap(broot, middle, low + 1);

        // Nibble from each end towards middle, swapping volumeListsOfItems when stuck
        ll = low + 1;
        hh = high;
        for ( ;; ) {
            do {
                ll++;
            } while ( eVal(broot, low, discr) > eVal(broot, ll, discr) );
            do {
                hh--;
            } while ( eVal(broot, hh, discr) > eVal(broot, low, discr) );

            if ( hh < ll ) {
                break;
            }

            eSwap(broot, ll, hh);
        }

        // Swap middle item (in position low) back into correct position
        eSwap(broot, low, hh);

        // Re-set active partition
        if ( hh <= median ) {
            low = ll;
        }
        if ( hh >= median ) {
            high = hh - 1;
        }
    }
}

/**
Balance the kd tree
*/
template<typename T>
void
KDTree<T>::copyUnbalancedRec(KDTreeNode<T> *node, BalancedKDTreeNode<T> *broot, int *pindex) {
    if ( node ) {
        broot[(*pindex)++].copy(*node);
        KDTree<T>::copyUnbalancedRec(node->getLoson(), broot, pindex);
        KDTree<T>::copyUnbalancedRec(node->getHison(), broot, pindex);
    }
}

template<typename T>
int
KDTree<T>::bestDiscriminator(BalancedKDTreeNode<T> broot[], int low, int high) {
    double bMin[3] = {java::Float::MAX_VALUE, java::Float::MAX_VALUE, java::Float::MAX_VALUE};
    double bMax[3] = {-java::Float::MAX_VALUE, -java::Float::MAX_VALUE, -java::Float::MAX_VALUE};
    double tmp;

    for ( int i = low; i <= high; i++ ) {
        tmp = bkdval(broot, i, 0);
        if ( bMin[0] > tmp ) {
            bMin[0] = tmp;
        }
        if ( bMax[0] < tmp ) {
            bMax[0] = tmp;
        }

        tmp = bkdval(broot, i, 1);
        if ( bMin[1] > tmp ) {
            bMin[1] = tmp;
        }
        if ( bMax[1] < tmp ) {
            bMax[1] = tmp;
        }

        tmp = bkdval(broot, i, 2);
        if ( bMin[2] > tmp ) {
            bMin[2] = tmp;
        }
        if ( bMax[2] < tmp ) {
            bMax[2] = tmp;
        }
    }

    int discr = 0;
    double spread = bMax[0] - bMin[0]; // X spread

    tmp = bMax[1] - bMin[1];
    if ( tmp > spread ) {
        discr = 1;
        spread = tmp;
    }

    tmp = bMax[2] - bMin[2];
    if ( tmp > spread ) {
        discr = 2;
    }

    return discr;
}

/**
balance the tree recursively
*/
template<typename T>
void
KDTree<T>::balanceRec(
    BalancedKDTreeNode<T> broot[],
    BalancedKDTreeNode<T> dest[],
    int destIndex,
    int low,
    int high) // High inclusive!
{
    if ( low == high ) {
        // Put it in dest
        dest[destIndex] = broot[low];
        dest[destIndex].setDiscriminator(0); // Don't care
        return;
    }

    int discr = bestDiscriminator(broot, low, high);
    // Find the balance median element
    int median = quickSelect(broot, low, high, discr);

    // Put it in dest
    dest[destIndex] = broot[median];
    dest[destIndex].setDiscriminator(discr);

    // Recurse low and high array
    if ( low < median ) {
        // High inclusive!
        balanceRec(broot, dest, (destIndex << 1) + 1, low, median - 1);
    }
    if ( high > median )
        balanceRec(broot, dest, (destIndex << 1) + 2, median + 1, high);  // High inclusive!
}

/**
Balance the tree, it is possible that a part is already balanced!
*/
template<typename T>
void
KDTree<T>::balance() {
    // Make an unsorted BalancedKDTreeNode<T> array pointing to the nodes
    if ( unbalancedCount == 0 ) {
        // No balancing needed.
        return;
    }

    java::System::err.printf("Balancing kd-tree: %i nodes...\n", numberOfNodes);

    BalancedKDTreeNode<T> *broot = new BalancedKDTreeNode<T>[numberOfNodes + 1];
    BalancedKDTreeNode<T> *dest;
    try {
        dest = new BalancedKDTreeNode<T>[numberOfNodes + 1];
    } catch ( ... ) {
        delete[] broot;
        throw;
    }

    broot[numberOfNodes].setData(nullptr);
    broot[numberOfNodes].setFlags(128);

    int index = 0;

    // Copy balanced
    for ( int i = 0; i < balancedCount; i++ ) {
        broot[index++] = balancedRootNode[i];
    }

    // Copy unbalanced
    copyUnbalancedRec(root, broot, &index);

    // Clear old balanced and unbalanced part (but no data delete)
    deleteNodes(root, false);
    root = nullptr;
    unbalancedCount = 0;

    deleteBNodes(false);

    balancedCount = numberOfNodes;

    dest[numberOfNodes].setData(nullptr);
    dest[numberOfNodes].setFlags(64);

    // Now balance the tree recursively
    balanceRec(broot, dest, 0, 0, numberOfNodes - 1);  // High inclusive!

    balancedRootNode = dest;
    delete[] broot;

    firstLeaf = (balancedCount + 1) / 2;

    java::System::err.printf("done\n");
}
