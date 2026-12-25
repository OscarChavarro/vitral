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
    Node* parent;
    Node* left;
    Node* right;

  public:
    const T &getValue() const { return value; }
    void setValue(const T &value) { this->value = value; }
    int getPriority() const { return priority; }
    void setPriority(int value) { priority = value; }
    Node *getParent() const { return parent; }
    void setParent(Node *value) { parent = value; }
    Node *getLeft() const { return left; }
    void setLeft(Node *value) { left = value; }
    Node *getRight() const { return right; }
    void setRight(Node *value) { right = value; }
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
  Node* first() const { return leftmost(root); }

  // Null for the last node.
  Node* next(Node* node) const
  {
    if(node->getRight() != nullptr)
      return leftmost(node->getRight());
    while(node->getParent() != nullptr && node == node->getParent()->getRight())
      node = node->getParent();
    return node->getParent();
  }

  /**
   * Adds a value before the first one for which goesBefore(value, first one) is true, or at the
   * end. It must also be true for all the ones that follow it. It is the search of the leaf
   * position of section [SEID1996].5.2.
   */
  template <class Order>
  Node* add(const T& value, const Order& goesBefore)
  {
    Node* parent = nullptr;
    bool atLeft = false;
    for(Node* node = root; node != nullptr; node = atLeft ? node->getLeft() : node->getRight()) {
      parent = node;
      atLeft = goesBefore(value, node->getValue());
    }
    return addLeaf(value, parent, atLeft);
  }

  /**
   * Adds a value just before the one of the given node. It is the insertion with a handle of
   * section [SEID1996].5.3: when the node already has a left subtree, the leaf position is at the
   * end of the right spine of that subtree.
   */
  Node* addBefore(const T& value, Node* position)
  {
    if(position->getLeft() == nullptr)
      return addLeaf(value, position, true);
    Node* previous = position->getLeft();
    while(previous->getRight() != nullptr)
      previous = previous->getRight();
    return addLeaf(value, previous, false);
  }

  /**
   * Deletion with a handle, from section [SEID1996].5.3: the node does not have to be searched. It
   * is rotated down until it is a leaf, and then it is clipped. At each rotation, the child with
   * the larger priority goes up (section [SEID1996].5.2).
   */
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
  static Node* leftmost(Node* node)
  {
    while(node->getLeft() != nullptr)
      node = node->getLeft();
    return node;
  }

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
  Node* addLeaf(const T& value, Node* parent, bool atLeft)
  {
    Node* node = new Node();
    node->setValue(value);
    node->setPriority(random.nextInt());
    node->setParent(parent);
    node->setLeft(nullptr);
    node->setRight(nullptr);
    if(parent == nullptr)
      root = node;
    else if(atLeft)
      parent->setLeft(node);
    else
      parent->setRight(node);

    while(node->getParent() != nullptr && node->getParent()->getPriority() < node->getPriority())
      rotateUp(node);
    return node;
  }

  void replaceChild(Node* parent, Node* child, Node* replacement)
  {
    if(parent == nullptr)
      root = replacement;
    else if(parent->getLeft() == child)
      parent->setLeft(replacement);
    else
      parent->setRight(replacement);
    if(replacement != nullptr)
      replacement->setParent(parent);
  }

  /**
   * Exchanges the levels of a node and its parent, with the same sequence: the rotation of figure
   * [SEID1996].1. The nodes have a pointer to their parent, that the operations with handles need
   * (section [SEID1996].5.3).
   */
  void rotateUp(Node* node)
  {
    Node* parent = node->getParent();
    Node* moved = node == parent->getLeft() ? node->getRight() : node->getLeft();

    replaceChild(parent->getParent(), parent, node);
    if(node == parent->getLeft()) {
      parent->setLeft(moved);
      node->setRight(parent);
    }
    else {
      parent->setRight(moved);
      node->setLeft(parent);
    }
    if(moved != nullptr)
      moved->setParent(parent);
    parent->setParent(node);
  }

  Node* root;
  java::Random random;
};

#endif // CGAL_TREAP_H
