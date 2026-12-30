#ifndef __JAVA_POSIX_TREE__
#define __JAVA_POSIX_TREE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "java/util/regex/_CharacterSet.h"
#include "java/util/regex/_PosixNode.h"

/**
The tree of a POSIX expression: its nodes refer to each other by index.
*/
class _PosixTree {
  private:
    ArrayList<_PosixNode> nodes;
    /// The different sets of the nodes
    ArrayList<_CharacterSet> sets;
    int root;
    int numberOfGroups;
    BOOLEAN backReferences;

  public:
    _PosixTree();

    const _PosixNode &getNode(int index) const { return nodes.get(index); }
    int getNumberOfNodes() const { return (int)nodes.size(); }
    const ArrayList<_CharacterSet> &getSets() const { return sets; }
    int getRoot() const { return root; }
    void setRoot(int index) { root = index; }
    int getNumberOfGroups() const { return numberOfGroups; }

    /**
    @return the number of the new group, from 1
    */
    int addGroup() { return ++numberOfGroups; }
    BOOLEAN hasBackReferences() const { return backReferences; }
    void setBackReferences(BOOLEAN hasBackReferences) { backReferences = hasBackReferences; }

    /**
    @return the index of the new node
    */
    int add(_PosixNodeType::Value nodeType, int value, int left, int right);

    /**
    @return the index of a new node of a character of the set
    */
    int addCharacter(const _CharacterSet &set);

    BOOLEAN hasTooManyNodes() const;

    /**
    @param list receives the nodes from `from`, each one after the ones below
    it, from left to right
    */
    void listFrom(int from, ArrayList<int> &list) const;

    /**
    Copies the nodes from `from`.
    @return the index of the copy, or `_PosixNode::NONE` when there are too many
    nodes
    */
    int duplicate(int from);

    /**
    When `from` is a group, marks as optional the nodes of this group.
    */
    void markOptional(int from);

    /**
    Changes each group into the sequence of its start, its contents and its end.
    */
    void lowerGroups();
};

#endif
