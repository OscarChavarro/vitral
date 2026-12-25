// References:
// [SEID1996] Seidel, R. and Aragon, C. R. "Randomized Search Trees".
//     Algorithmica 16(4/5), 1996, pp. 464-497.

#ifndef CGAL_TREAP_H
#define CGAL_TREAP_H

#include "java/util/Random.h"

/**
 * Sequence of values in a binary tree, in which values can be added and removed anywhere in
 * logarithmic time.
 *
 * It is the randomized search tree of section [SEID1996].3: a treap whose priorities are random.
 * From section [SEID1996].2, a treap is a binary tree that is in order with respect to its keys,
 * and where no node has a lower priority than its children. The priorities only have an effect on
 * the shape of the tree, not on the sequence. The expected times are the ones of theorem 3.1 of
 * section [SEID1996].3: O(log n) to add a value, and O(1) when its place is known, or to remove a
 * node.
 *
 * With respect to the article, the nodes do not have a key: their order is given when they are
 * added.
 */
template <class T>
class _Treap
{
public:
  struct Node {
  private:
    T value;
    int priority;
    /// ARENA: node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
    Node* parentRef;
    /// ARENA: node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
    Node* leftRef;
    /// ARENA: node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
    Node* rightRef;

  public:
    const T &getValue() const { return value; }
    void setValue(const T &value) { this->value = value; }
    int getPriority() const { return priority; }
    void setPriority(int value) { priority = value; }
    /// ARENA (return): node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
    Node *getParent() const { return parentRef; }
    /// ARENA: `valueRef`: node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
    void setParent(Node *valueRef) { parentRef = valueRef; }
    /// ARENA (return): node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
    Node *getLeft() const { return leftRef; }
    /// ARENA: `valueRef`: node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
    void setLeft(Node *valueRef) { leftRef = valueRef; }
    /// ARENA (return): node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
    Node *getRight() const { return rightRef; }
    /// ARENA: `valueRef`: node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
    void setRight(Node *valueRef) { rightRef = valueRef; }
  };

  _Treap() : root(nullptr), random(1) {}
  _Treap(const _Treap&) = delete;
  _Treap& operator=(const _Treap&) = delete;

  ~_Treap() { clear(); }

  bool isEmpty() const { return root == nullptr; }

  void clear()
  {
    removeAll(root);
    root = nullptr;
  }

  // The sequence must not be empty.
  /// ARENA (return): node of this treap, null when there is none; deleted in `remove` or `clear`.
  Node* first() const { return leftmost(root); }

  // Null for the last node.
  /// BORROW: `nodeRef`: valid during the call; never deleted here.
  /// ARENA (return): node of this treap, null when there is none; deleted in `remove` or `clear`.
  Node* next(Node* nodeRef) const
  {
    if(nodeRef->getRight() != nullptr)
      return leftmost(nodeRef->getRight());
    while(nodeRef->getParent() != nullptr && nodeRef == nodeRef->getParent()->getRight())
      nodeRef = nodeRef->getParent();
    return nodeRef->getParent();
  }

  /**
   * Adds a value before the first one for which goesBefore(value, first one) is true, or at the
   * end. It must also be true for all the ones that follow it. It is the search of the leaf
   * position of section [SEID1996].5.2.
   */
  /// ARENA (return): node of this treap; deleted in `remove` or `clear`.
  template <class Order>
  Node* add(const T& value, const Order& goesBefore)
  {
    /// BORROW: `nodeRef`; valid in this function; never deleted here.
    Node* parentRef = nullptr;
    bool atLeft = false;
    /// ARENA: node of this treap; deleted in `remove` or `clear`.
    for(Node* nodeRef = root; nodeRef != nullptr; nodeRef = atLeft ? nodeRef->getLeft() : nodeRef->getRight()) {
      parentRef = nodeRef;
      atLeft = goesBefore(value, nodeRef->getValue());
    }
    return addLeaf(value, parentRef, atLeft);
  }

  /**
   * Adds a value just before the one of the given node. It is the insertion with a handle of
   * section [SEID1996].5.3: when the node already has a left subtree, the leaf position is at the
   * end of the right spine of that subtree.
   */
  /// ARENA: `positionRef`: node of this treap; deleted in `remove` or `clear`.
  /// ARENA (return): node of this treap; deleted in `remove` or `clear`.
  Node* addBefore(const T& value, Node* positionRef)
  {
    if(positionRef->getLeft() == nullptr)
      return addLeaf(value, positionRef, true);
    /// ARENA: node of this treap; deleted in `remove` or `clear`.
    Node* previousRef = positionRef->getLeft();
    while(previousRef->getRight() != nullptr)
      previousRef = previousRef->getRight();
    return addLeaf(value, previousRef, false);
  }

  /**
   * Deletion with a handle, from section [SEID1996].5.3: the node does not have to be searched. It
   * is rotated down until it is a leaf, and then it is clipped. At each rotation, the child with
   * the larger priority goes up (section [SEID1996].5.2).
   */
  /// OWN: `node`: deleted by the callee.
  void remove(Node* node)
  {
    while(node->getLeft() != nullptr || node->getRight() != nullptr) {
      if(node->getRight() == nullptr ||
         (node->getLeft() != nullptr && node->getLeft()->getPriority() > node->getRight()->getPriority()))
        rotateUp(node->getLeft());
      else
        rotateUp(node->getRight());
    }
    replaceChild(node->getParent(), node, nullptr);
    delete node;
  }

private:
  /// ARENA: `nodeRef`: node of this treap; deleted in `remove` or `clear`.
  /// ARENA (return): node of this treap; deleted in `remove` or `clear`.
  static Node* leftmost(Node* nodeRef)
  {
    while(nodeRef->getLeft() != nullptr)
      nodeRef = nodeRef->getLeft();
    return nodeRef;
  }

  /// OWN: `node`: deleted by the callee.
  static void removeAll(Node* node)
  {
    if(node == nullptr)
      return;
    removeAll(node->getLeft());
    removeAll(node->getRight());
    delete node;
  }

  /**
   * Second part of an insertion, from sections [SEID1996].2 and [SEID1996].5.2: the new leaf is
   * rotated up while its parent has a smaller priority.
   */
  /// ARENA: `parentRef`: node of this treap; deleted in `remove` or `clear`.
  /// ARENA (return): node of this treap; deleted in `remove` or `clear`.
  Node* addLeaf(const T& value, Node* parentRef, bool atLeft)
  {
    /// OWN: linked to the tree of this treap; deleted in `remove` or `clear`.
    Node* node = new Node();
    node->setValue(value);
    node->setPriority(random.nextInt());
    node->setParent(parentRef);
    node->setLeft(nullptr);
    node->setRight(nullptr);
    if(parentRef == nullptr)
      root = node;
    else if(atLeft)
      parentRef->setLeft(node);
    else
      parentRef->setRight(node);

    while(node->getParent() != nullptr && node->getParent()->getPriority() < node->getPriority())
      rotateUp(node);
    return node;
  }

  /// ARENA: `parentRef`, `replacementRef`: node of this treap; deleted in `remove` or `clear`.
  /// BORROW: `childRef`: valid during the call; never deleted here.
  void replaceChild(Node* parentRef, Node* childRef, Node* replacementRef)
  {
    if(parentRef == nullptr)
      root = replacementRef;
    else if(parentRef->getLeft() == childRef)
      parentRef->setLeft(replacementRef);
    else
      parentRef->setRight(replacementRef);
    if(replacementRef != nullptr)
      replacementRef->setParent(parentRef);
  }

  /**
   * Exchanges the levels of a node and its parent, with the same sequence: the rotation of figure
   * [SEID1996].1. The nodes have a pointer to their parent, that the operations with handles need
   * (section [SEID1996].5.3).
   */
  /// ARENA: `nodeRef`: node of this treap; deleted in `remove` or `clear`.
  void rotateUp(Node* nodeRef)
  {
    /// ARENA: node of this treap; deleted in `remove` or `clear`.
    Node* parentRef = nodeRef->getParent();
    /// ARENA: node of this treap; deleted in `remove` or `clear`.
    Node* movedRef = nodeRef == parentRef->getLeft() ? nodeRef->getRight() : nodeRef->getLeft();

    replaceChild(parentRef->getParent(), parentRef, nodeRef);
    if(nodeRef == parentRef->getLeft()) {
      parentRef->setLeft(movedRef);
      nodeRef->setRight(parentRef);
    }
    else {
      parentRef->setRight(movedRef);
      nodeRef->setLeft(parentRef);
    }
    if(movedRef != nullptr)
      movedRef->setParent(parentRef);
    parentRef->setParent(nodeRef);
  }

  /// OWN: root of the tree; every node is deleted in `remove` or `clear`, also called by the
  /// destructor.
  Node* root;
  java::Random random;
};

#endif // CGAL_TREAP_H
