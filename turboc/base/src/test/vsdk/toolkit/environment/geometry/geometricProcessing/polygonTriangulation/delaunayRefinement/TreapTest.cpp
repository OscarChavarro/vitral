#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_Treap.h"

class IsLess : public _TreapOrder<int> {
public:
    virtual BOOLEAN goesBefore(const int& a, const int& b) const { return a < b; }
};

// Compares the tree with a sorted list, after additions and removals.
TEST(TreapTest, hasTheSequenceOfASortedList)
{
    // 1. Arrange
    _Treap<int> tree;
    ArrayList<_TreapNode<int>*> expected;
    Random random(7);

    // Action
    for (int step = 0; step < 3000; ++step) {
        const int operation = random.nextInt(4);
        if (operation == 0 && expected.size() > 0) {
            const long position = random.nextInt((int)expected.size());
            tree.remove(expected.get(position));
            expected.remove(position);
        }
        else if (operation == 1 && expected.size() > 0) {
            const long position = random.nextInt((int)expected.size());
            _TreapNode<int>* node = expected.get(position);
            expected.add(position, tree.addBefore(node->getValue(), node));
        }
        else {
            const int value = random.nextInt(50);
            long position = 0;
            while (position < expected.size() && expected.get(position)->getValue() <= value) {
                ++position;
            }
            expected.add(position, tree.add(value, IsLess()));
        }
    }

    // The sequence of the tree is the one of the list

    // Action
    BOOLEAN isEqual = !tree.isEmpty() && expected.size() > 0;
    _TreapNode<int>* node = NULL;
    if (isEqual) {
        node = tree.first();
    }
    for (long i = 0; i < expected.size(); ++i) {
        isEqual = isEqual && node == expected.get(i);
        if (node != NULL) {
            node = tree.next(node);
        }
    }

    // Assert
    // wrong sequence
    EXPECT_TRUE(isEqual && node == NULL);
}

VITRAL_TEST_MAIN()
