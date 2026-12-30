#ifndef K_D_TREE__
#define K_D_TREE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/dataStructures/KDQuery.h"
#include "vsdk/toolkit/common/dataStructures/KDTreeNode.h"
#include "vsdk/toolkit/common/dataStructures/BalancedKDTreeNode.h"

// T provides const Vector3Dd &getKDPosition() const. Radius arguments and
// returned distances are squared distances. The tree may own copies of T.
template<typename T>
class KDTree {
  private:
    int numberOfNodes;
    int unbalancedCount;
    /// OWN: root of the unbalanced part; deleted with all its nodes in `deleteNodes`, called by the
    /// destructor.
    KDTreeNode<T> *root;
    int balancedCount;
    int firstLeaf;
    /// OWN: array of nodes; deleted in `deleteBNodes`, called by the destructor and by `balance`.
    BalancedKDTreeNode<T> *balancedRootNode;
    /// OWN: copies of the data made by `addPoint`, empty when the tree refers to the data of the
    /// caller (`copyData` false in the constructor); elements deleted in the destructor.
    java::ArrayList<T*> ownedData;
    bool copyData;

    /// BORROW: `dataRef`: valid during the call; never deleted here.
    static double coordinate(const T *dataRef, int axis) {
        const Vector3Dd &position = dataRef->getKDPosition();
        return position.component(axis);
    }
    /// BORROW: `dataRef`, `pointRef`: valid during the call; never deleted here.
    static double sqrDistance3D(const T *dataRef, const double *pointRef);
    static void fixUp(KDQuery<T> &queryData);
    /// BORROW: `dataRef`: element of the tree, kept in the results of the query; never deleted
    /// here.
    static void mhInsert(KDQuery<T> &queryData, T *dataRef, double dist);
    static void fixDown(KDQuery<T> &queryData);
    /// BORROW: `dataRef`: element of the tree, kept in the results of the query; never deleted
    /// here.
    static void mhReplaceMax(KDQuery<T> &queryData, T *dataRef, double dist);
    /// BORROW: `rootRef`: valid during the call; never deleted here.
    static void bkdswap(BalancedKDTreeNode<T> rootRef[], int a, int b);
    /// BORROW: `rootRef`: valid during the call; never deleted here.
    static double bkdval(BalancedKDTreeNode<T> rootRef[], int index, int discr);
    /// BORROW: `rootRef`: valid during the call; never deleted here.
    static void eSwap(BalancedKDTreeNode<T> rootRef[], int a, int b);
    /// BORROW: `rootRef`: valid during the call; never deleted here.
    static double eVal(BalancedKDTreeNode<T> rootRef[], int index, int discr);
    static int getBalancedMedian(int low, int high);
    /// BORROW: `rootRef`: valid during the call; never deleted here.
    static int quickSelect(BalancedKDTreeNode<T> rootRef[], int low, int high, int discr);
    /// BORROW: `nodeRef`, `rootRef`, `indexRef`: valid during the call; never deleted here.
    static void copyUnbalancedRec(KDTreeNode<T> *nodeRef, BalancedKDTreeNode<T> *rootRef, int *indexRef);
    /// BORROW: `rootRef`: valid during the call; never deleted here.
    static int bestDiscriminator(BalancedKDTreeNode<T> rootRef[], int low, int high);
    /// OWN: `node`: deleted by the callee.
    void deleteNodes(KDTreeNode<T> *node);
    void deleteBNodes();
    /// BORROW: `nodeRef`: valid during the call; never deleted here.
    template<bool FilterFlags>
    void queryRec(const KDTreeNode<T> *nodeRef, KDQuery<T> &queryData);
    template<bool FilterFlags>
    void balancedQueryRec(int node, KDQuery<T> &queryData);
    /// BORROW: `rootRef`, `destRef`: valid during the call; never deleted here.
    void balanceRec(BalancedKDTreeNode<T> rootRef[], BalancedKDTreeNode<T> destRef[], int index, int low, int high);

  public:
    static constexpr double KD_MAX_RADIUS = 1e10;
    explicit KDTree(bool copyData = true);
    ~KDTree();
    KDTree(const KDTree &) = delete;
    KDTree &operator=(const KDTree &) = delete;
    /// BORROW: `dataRef`: element of the caller; the tree keeps its own copy if `copyData`, or this
    /// pointer, which must then outlive the tree.
    void addPoint(T *dataRef, short flags);
    void balance();
    template<typename Visitor>
    void iterateNodes(Visitor &visitor);
    /// BORROW: `resultsRef`: array of the caller, filled with data that stays in the tree; valid
    /// during the call; never deleted here.
    /// BORROW: `distancesRef`: array of the caller to fill, or null; valid during the call; never
    /// deleted here.
    int query(const Vector3Dd &position, int count, T **resultsRef, double *distancesRef = nullptr,
              double radius = KD_MAX_RADIUS, short excludeFlags = 0);
    int getBalancedCount() const { return balancedCount; }
    int getUnbalancedCount() const { return unbalancedCount; }
    int getFirstLeaf() const { return firstLeaf; }
    const BalancedKDTreeNode<T> &getBalancedNode(int index) const { return balancedRootNode[index]; }
    /// BORROW: result: attribute `root`, the unbalanced part, or null; valid until the tree
    /// changes; never deleted by the caller.
    const KDTreeNode<T> *getUnbalancedRoot() const { return root; }
};

#include "vsdk/toolkit/common/dataStructures/KDTree.txx"

#endif
