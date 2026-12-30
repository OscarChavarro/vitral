#include "java/util/ArrayList.txx"
#include "java/util/regex/_PosixTree.h"

namespace java {
namespace util {
namespace regex {

/// The nodes that the repetitions of an expression can make
static const long MAXIMUM_NODES = 20000000L;

_PosixTree::_PosixTree() : nodes(), sets(), root(0), numberOfGroups(0), backReferences(false)
{
}

int
_PosixTree::add(_PosixNodeType nodeType, int value, int left, int right)
{
    nodes.add(_PosixNode(nodeType, value, left, right));
    return (int)nodes.size() - 1;
}

int
_PosixTree::addCharacter(const _CharacterSet &set)
{
    long index = sets.indexOf(set);
    if ( index < 0 ) {
        index = sets.size();
        sets.add(set);
    }
    return add(_PosixNodeType::Character, (int)index, _PosixNode::NONE, _PosixNode::NONE);
}

void
_PosixTree::listFrom(int from, java::ArrayList<int> &list) const
{
    // The reverse of: each node, the ones at its right, the ones at its left
    java::ArrayList<int> pending;
    pending.add(from);
    list.clear();
    while ( !pending.isEmpty() ) {
        const int index = pending.remove(pending.size() - 1);
        const _PosixNode &node = nodes.get(index);
        list.add(index);
        if ( node.getLeft() != _PosixNode::NONE ) {
            pending.add(node.getLeft());
        }
        if ( node.getRight() != _PosixNode::NONE ) {
            pending.add(node.getRight());
        }
    }
    long last = list.size() - 1;
    for ( long first = 0; first < last; first++, last-- ) {
        list.set(last, list.set(first, list.get(last)));
    }
}

int
_PosixTree::duplicate(int from)
{
    java::ArrayList<int> list;
    listFrom(from, list);
    if ( nodes.size() + list.size() > MAXIMUM_NODES ) {
        return _PosixNode::NONE;
    }
    java::ArrayList<int> copies;
    for ( long i = 0; i < list.size(); i++ ) {
        // Only the group that `markOptional` marks is optional, not its copies
        const _PosixNode node = nodes.get(list.get(i));
        int right = _PosixNode::NONE;
        if ( node.getRight() != _PosixNode::NONE ) {
            right = copies.remove(copies.size() - 1);
        }
        int left = _PosixNode::NONE;
        if ( node.getLeft() != _PosixNode::NONE ) {
            left = copies.remove(copies.size() - 1);
        }
        copies.add(add(node.getNodeType(), node.getValue(), left, right));
    }
    return copies.get(0);
}

void
_PosixTree::markOptional(int from)
{
    if ( nodes.get(from).getNodeType() != _PosixNodeType::Group ) {
        return;
    }
    const int group = nodes.get(from).getValue();
    java::ArrayList<int> list;
    listFrom(from, list);
    for ( long i = 0; i < list.size(); i++ ) {
        _PosixNode &node = nodes.get(list.get(i));
        if ( node.getNodeType() == _PosixNodeType::Group && node.getValue() == group ) {
            node.setOptional(true);
        }
    }
}

void
_PosixTree::lowerGroups()
{
    const int numberOfNodes = getNumberOfNodes();
    for ( int index = 0; index < numberOfNodes; index++ ) {
        const _PosixNode node = nodes.get(index);
        if ( node.getNodeType() != _PosixNodeType::Group ) {
            continue;
        }
        const int open = add(_PosixNodeType::OpenGroup, node.getValue(), _PosixNode::NONE, _PosixNode::NONE);
        int rest = add(_PosixNodeType::CloseGroup, node.getValue(), _PosixNode::NONE, _PosixNode::NONE);
        nodes.get(rest).setOptional(node.isOptional());
        if ( node.getLeft() != _PosixNode::NONE ) {
            rest = add(_PosixNodeType::Concatenation, 0, node.getLeft(), rest);
        }
        nodes.set(index, _PosixNode(_PosixNodeType::Concatenation, 0, open, rest));
    }
}

}
}
}
