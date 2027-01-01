#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/_CircularDoubleLinkedList.h"

// Checks the links, the mark of the head and the data of the list
static void expectList(const java::ArrayList<int> &expected, const _CircularDoubleLinkedList<int> &list) {
    ASSERT_EQ(expected.size(), list.size());
    const _DoubleLinkedListNode<int> *node = list.getHead();
    if ( expected.isEmpty() ) {
        ASSERT_EQ(nullptr, node);
        return;
    }
    for ( int i = 0; i < expected.size(); i++ ) {
        ASSERT_EQ(node == list.getHead(), node->isHead());
        ASSERT_EQ(node, node->getNext()->getPrevious());
        ASSERT_EQ(expected.get(i), node->getData());
        node = node->getNext();
    }
    ASSERT_EQ(list.getHead(), node);
}

static java::ArrayList<int> numbers(int n) {
    java::ArrayList<int> result;
    for ( int i = 1; i <= n; i++ ) {
        result.add(i);
    }
    return result;
}

TEST(_CircularDoubleLinkedListTest, given_randomOperations_when_applied_then_theListIsAsAnArrayList) {
    // 1. Arrange
    java::Random random(1);
    _CircularDoubleLinkedList<int> list;
    java::ArrayList<int> model;

    for ( int i = 0; i < 2000; i++ ) {
        // Action
        const int position = random.nextInt((int)model.size() + 1);
        switch ( random.nextInt(4) ) {
          case 0:
            list.add(i);
            model.add(i);
            break;
          case 1:
            list.add(position, i);
            model.add((long)position, i);
            break;
          case 2:
            if ( position < model.size() ) {
                _DoubleLinkedListNode<int> *node = list.getHead();
                for ( int j = 0; j < position; j++ ) {
                    node = node->getNext();
                }
                ASSERT_EQ(i, list.insertBefore(i, node)->getData());
                model.add((long)position, i);
            }
            break;
          default:
            if ( position < model.size() ) {
                list.remove(position);
                model.remove((long)position);
            }
            break;
        }

        // Assert
        ASSERT_NO_FATAL_FAILURE(expectList(model, list));
    }
}

TEST(_CircularDoubleLinkedListTest, given_anIndexAfterTheEnd_when_addedOrRemoved_then_itIsAppendedOrAnError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    _CircularDoubleLinkedList<int> list;
    list.add(1);
    list.add(2);

    // Action
    list.add(10, 3);

    // Assert
    expectList(numbers(3), list);
    EXPECT_THROW(list.remove(3), VSDKFatalException);
    EXPECT_THROW(list.remove(-1), VSDKFatalException);
    expectList(numbers(3), list);
}

TEST(_CircularDoubleLinkedListTest, given_theHeadOfAnotherList_when_insertingBeforeIt_then_itIsAnError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    _CircularDoubleLinkedList<int> list;
    _CircularDoubleLinkedList<int> other;
    list.add(1);
    list.add(2);
    other.add(1);

    // Action / Assert
    EXPECT_THROW(list.insertBefore(4, other.getHead()), VSDKFatalException);
    expectList(numbers(2), list);
    expectList(numbers(1), other);
}
