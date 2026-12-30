#include "java/util/ArrayList.txx"
#include "java/util/regex/_PosixExpression.h"
#include "java/util/regex/_PosixParser.h"
#include "java/util/regex/_PosixSearch.h"

namespace java {
namespace util {
namespace regex {

_PosixExpression::_PosixExpression() :
    states(), sets(), start(0), numberOfGroups(0), backReferences(false), emptyMatches(false),
    firstCharacters(), sources(), firstSources()
{
}

const char *
_PosixExpression::compile(const char *regexRef, int length)
{
    _PosixParser parser(regexRef, length);
    /// BORROW: string constant; never deleted here.
    const char *problemRef = parser.parse();
    if ( problemRef != nullptr ) {
        return problemRef;
    }
    parser.getTree().lowerGroups();
    numberOfGroups = parser.getTree().getNumberOfGroups();
    backReferences = parser.getTree().hasBackReferences();
    sets = parser.getTree().getSets();
    makeStates(parser.getTree());
    findSources();
    findFirstCharacters();
    return nullptr;
}

static void
fill(java::ArrayList<int> &list, int size, int value)
{
    list.clear();
    list.ensureCapacity(size);
    for ( int i = 0; i < size; i++ ) {
        list.add(value);
    }
}

void
_PosixExpression::makeStates(const _PosixTree &tree)
{
    java::ArrayList<int> list;
    tree.listFrom(tree.getRoot(), list);

    // The states, in the order of the nodes, and the first one of each node
    java::ArrayList<int> first;
    fill(first, tree.getNumberOfNodes(), 0);
    states.clear();
    long i;
    for ( i = 0; i < list.size(); i++ ) {
        const _PosixNode &node = tree.getNode(list.get(i));
        if ( node.getNodeType() == _PosixNodeType::Concatenation ) {
            first.set(list.get(i), first.get(node.getLeft()));
        }
        else {
            first.set(list.get(i), getNumberOfStates());
            states.add(_PosixState(node.getNodeType(), node.getValue(), node.isOptional()));
        }
    }
    start = first.get(tree.getRoot());

    // The state after each node, from the top
    java::ArrayList<int> after;
    fill(after, tree.getNumberOfNodes(), 0);
    for ( i = list.size() - 1; i >= 0; i-- ) {
        const int index = list.get(i);
        const _PosixNode &node = tree.getNode(index);
        const int ownNext = after.get(index);
        const int left = node.getLeft() == _PosixNode::NONE ? ownNext : first.get(node.getLeft());
        const int right = node.getRight() == _PosixNode::NONE ? ownNext : first.get(node.getRight());
        int nextOfLeft = ownNext;
        if ( node.getNodeType() == _PosixNodeType::Concatenation ) {
            nextOfLeft = right;
        }
        else if ( node.getNodeType() == _PosixNodeType::Asterisk ) {
            nextOfLeft = first.get(index);
        }
        if ( node.getLeft() != _PosixNode::NONE ) {
            after.set(node.getLeft(), nextOfLeft);
        }
        if ( node.getRight() != _PosixNode::NONE ) {
            after.set(node.getRight(), ownNext);
        }
        if ( node.getNodeType() == _PosixNodeType::Concatenation || node.getNodeType() == _PosixNodeType::End ) {
            continue;
        }
        _PosixState &state = states.get(first.get(index));
        if ( node.getNodeType() == _PosixNodeType::Asterisk ||
             node.getNodeType() == _PosixNodeType::Alternative ) {
            // The preferred one is the first one of the expression
            state.setNext(left < right ? left : right);
            if ( left != right ) {
                state.setOtherNext(left < right ? right : left);
            }
        }
        else {
            state.setNext(ownNext);
        }
    }
}

void
_PosixExpression::findSources()
{
    // Counts the ones of each state, and leaves in its place the end of its
    // list, that goes back to its start as the list is filled
    const int numberOfStates = getNumberOfStates();
    fill(firstSources, numberOfStates + 1, 0);
    int i;
    for ( i = 0; i < numberOfStates; i++ ) {
        const _PosixState &state = states.get(i);
        if ( state.getNext() != _PosixState::NONE ) {
            firstSources.get(state.getNext())++;
        }
        if ( state.getOtherNext() != _PosixState::NONE ) {
            firstSources.get(state.getOtherNext())++;
        }
    }
    int total = 0;
    for ( i = 0; i <= numberOfStates; i++ ) {
        total += firstSources.get(i);
        firstSources.set(i, total);
    }
    fill(sources, total, 0);
    for ( i = 0; i < numberOfStates; i++ ) {
        const _PosixState &state = states.get(i);
        if ( state.getNext() != _PosixState::NONE ) {
            sources.set(--firstSources.get(state.getNext()), i);
        }
        if ( state.getOtherNext() != _PosixState::NONE ) {
            sources.set(--firstSources.get(state.getOtherNext()), i);
        }
    }
}

void
_PosixExpression::findFirstCharacters()
{
    java::ArrayList<int> isFound;
    java::ArrayList<int> pending;
    fill(isFound, getNumberOfStates(), 0);
    pending.add(start);
    firstCharacters = _CharacterSet();
    emptyMatches = false;
    while ( !pending.isEmpty() ) {
        const int index = pending.remove(pending.size() - 1);
        if ( isFound.set(index, 1) == 1 ) {
            continue;
        }
        const _PosixState &state = states.get(index);
        if ( state.getNodeType() == _PosixNodeType::Character ) {
            firstCharacters.addAll(sets.get(state.getValue()));
            continue;
        }
        if ( state.getNodeType() == _PosixNodeType::End || state.getNodeType() == _PosixNodeType::BackReference ) {
            emptyMatches = true;
            return;
        }
        pending.add(state.getNext());
        if ( state.getOtherNext() != _PosixState::NONE ) {
            pending.add(state.getOtherNext());
        }
    }
}

bool
_PosixExpression::execute(const char *textRef, int length, bool isLineStart,
                          java::ArrayList<_PosixMatch> &groups) const
{
    _PosixSearch search(this, textRef, length, isLineStart);
    return search.find(groups);
}

}
}
}
