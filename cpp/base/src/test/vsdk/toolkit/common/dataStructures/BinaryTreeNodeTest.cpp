#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/common/dataStructures/BinaryTreeNode.h"

TEST(BinaryTreeNodeTest, given_newNode_when_linked_then_childAndSiblingAreIndependent) {
    // 1. Arrange
    BinaryTreeNode<java::String> node("node");
    BinaryTreeNode<java::String> child("child");
    BinaryTreeNode<java::String> sibling("sibling");
    const BinaryTreeNode<java::String> *initialChild = node.getChild();
    const BinaryTreeNode<java::String> *initialSibling = node.getSibling();

    // Action
    node.setChild(&child);
    node.setSibling(&sibling);
    node.setData("renamed");

    // Assert
    EXPECT_EQ(initialChild, nullptr);
    EXPECT_EQ(initialSibling, nullptr);
    EXPECT_EQ(node.getChild(), &child);
    EXPECT_EQ(node.getSibling(), &sibling);
    EXPECT_STREQ(node.getData().c_str(), "renamed");
    EXPECT_STREQ(child.getData().c_str(), "child");
}
