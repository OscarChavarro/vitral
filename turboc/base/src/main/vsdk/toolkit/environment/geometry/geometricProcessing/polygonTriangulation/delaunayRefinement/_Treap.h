// References:
// [SEID1996] Seidel, R. and Aragon, C. R. "Randomized Search Trees".
//     Algorithmica 16(4/5), 1996, pp. 464-497.

#ifndef CGAL_TREAP_H
#define CGAL_TREAP_H

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Random.h"

// Node of a _Treap.
//
// C++ port note: it is not nested in the tree, as the legacy compilers do not
// find the classes that are inside of a template.
template <class T>
class _TreapNode {
private:
  T value;
  int priority;
  _TreapNode<T>* parent;
  _TreapNode<T>* left;
  _TreapNode<T>* right;

public:
  _TreapNode(const T& v, int p, _TreapNode<T>* parentNode)
    : value(v), priority(p), parent(parentNode), left(NULL), right(NULL) {}

  const T &getValue() const { return value; }
  void setValue(const T &value) { this->value = value; }
  int getPriority() const { return priority; }
  void setPriority(int value) { priority = value; }
  _TreapNode<T> *getParent() const { return parent; }
  void setParent(_TreapNode<T> *value) { parent = value; }
  _TreapNode<T> *getLeft() const { return left; }
  void setLeft(_TreapNode<T> *value) { left = value; }
  _TreapNode<T> *getRight() const { return right; }
  void setRight(_TreapNode<T> *value) { right = value; }
};

// Order that gives the place of a value when it is added to a _Treap.
//
// C++ port note: in cpp it is a parameter of the method of the tree.
template <class T>
class _TreapOrder {
public:
  virtual ~_TreapOrder() {}

  virtual BOOLEAN goesBefore(const T& a, const T& b) const = 0;
};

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
  _Treap() : root(NULL), random(1) {}

  ~_Treap() { clear(); }

  BOOLEAN isEmpty() const { return root == NULL; }

  void clear()
  {
    removeAll(root);
    root = NULL;
  }

  // The sequence must not be empty.
  _TreapNode<T>* first() const { return leftmost(root); }

  // Null for the last node.
  _TreapNode<T>* next(_TreapNode<T>* node) const
  {
    if(node->getRight() != NULL)
      return leftmost(node->getRight());
    while(node->getParent() != NULL && node == node->getParent()->getRight())
      node = node->getParent();
    return node->getParent();
  }

  /**
   * Adds a value before the first one for which goesBefore(value, first one) is true, or at the
   * end. It must also be true for all the ones that follow it. It is the search of the leaf
   * position of section [SEID1996].5.2.
   */
  _TreapNode<T>* add(const T& value, const _TreapOrder<T>& order)
  {
    _TreapNode<T>* parent = NULL;
    BOOLEAN atLeft = FALSE;
    for(_TreapNode<T>* node = root; node != NULL; node = atLeft ? node->getLeft() : node->getRight()) {
      parent = node;
      atLeft = order.goesBefore(value, node->getValue());
    }
    return addLeaf(value, parent, atLeft);
  }

  /**
   * Adds a value just before the one of the given node. It is the insertion with a handle of
   * section [SEID1996].5.3: when the node already has a left subtree, the leaf position is at the
   * end of the right spine of that subtree.
   */
  _TreapNode<T>* addBefore(const T& value, _TreapNode<T>* position)
  {
    if(position->getLeft() == NULL)
      return addLeaf(value, position, TRUE);
    _TreapNode<T>* previous = position->getLeft();
    while(previous->getRight() != NULL)
      previous = previous->getRight();
    return addLeaf(value, previous, FALSE);
  }

  /**
   * Deletion with a handle, from section [SEID1996].5.3: the node does not have to be searched. It
   * is rotated down until it is a leaf, and then it is clipped. At each rotation, the child with
   * the larger priority goes up (section [SEID1996].5.2).
   */
  void remove(_TreapNode<T>* node)
  {
    while(node->getLeft() != NULL || node->getRight() != NULL) {
      if(node->getRight() == NULL ||
         (node->getLeft() != NULL && node->getLeft()->getPriority() > node->getRight()->getPriority()))
        rotateUp(node->getLeft());
      else
        rotateUp(node->getRight());
    }
    replaceChild(node->getParent(), node, NULL);
    delete node;
  }

private:
  _Treap(const _Treap<T>&);
  _Treap<T>& operator=(const _Treap<T>&);

  static _TreapNode<T>* leftmost(_TreapNode<T>* node)
  {
    while(node->getLeft() != NULL)
      node = node->getLeft();
    return node;
  }

  static void removeAll(_TreapNode<T>* node)
  {
    if(node == NULL)
      return;
    removeAll(node->getLeft());
    removeAll(node->getRight());
    delete node;
  }

  /**
   * Second part of an insertion, from sections [SEID1996].2 and [SEID1996].5.2: the new leaf is
   * rotated up while its parent has a smaller priority.
   */
  _TreapNode<T>* addLeaf(const T& value, _TreapNode<T>* parent, BOOLEAN atLeft)
  {
    _TreapNode<T>* node = new _TreapNode<T>(value, random.nextInt(), parent);
    if(parent == NULL)
      root = node;
    else if(atLeft)
      parent->setLeft(node);
    else
      parent->setRight(node);

    while(node->getParent() != NULL && node->getParent()->getPriority() < node->getPriority())
      rotateUp(node);
    return node;
  }

  void replaceChild(_TreapNode<T>* parent, _TreapNode<T>* child, _TreapNode<T>* replacement)
  {
    if(parent == NULL)
      root = replacement;
    else if(parent->getLeft() == child)
      parent->setLeft(replacement);
    else
      parent->setRight(replacement);
    if(replacement != NULL)
      replacement->setParent(parent);
  }

  /**
   * Exchanges the levels of a node and its parent, with the same sequence: the rotation of figure
   * [SEID1996].1. The nodes have a pointer to their parent, that the operations with handles need
   * (section [SEID1996].5.3).
   */
  void rotateUp(_TreapNode<T>* node)
  {
    _TreapNode<T>* parent = node->getParent();
    _TreapNode<T>* moved = node == parent->getLeft() ? node->getRight() : node->getLeft();

    replaceChild(parent->getParent(), parent, node);
    if(node == parent->getLeft()) {
      parent->setLeft(moved);
      node->setRight(parent);
    }
    else {
      parent->setRight(moved);
      node->setLeft(parent);
    }
    if(moved != NULL)
      moved->setParent(parent);
    parent->setParent(node);
  }

  _TreapNode<T>* root;
  Random random;
};

#endif // CGAL_TREAP_H
