package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement;

import static vsdk.toolkit.GTestAssertions.expectTrue;

import java.util.ArrayList;
import java.util.Random;
import java.util.function.BiPredicate;

import org.junit.jupiter.api.Test;

class TreapTest
{
    private static class IsLess implements BiPredicate<Integer, Integer>
    {
        @Override
        public boolean test(Integer a, Integer b)
        {
            return a < b;
        }
    }

    /**
    Compares the tree with a sorted list, after additions and removals.
    */
    @Test
    void hasTheSequenceOfASortedList()
    {
        // 1. Arrange
        _Treap<Integer> tree = new _Treap<>();
        ArrayList<_Treap.Node<Integer>> expected = new ArrayList<>();
        Random random = new Random(7);

        // Action
        for ( int step = 0; step < 3000; ++step ) {
            int operation = random.nextInt(4);
            if ( operation == 0 && expected.size() > 0 ) {
                int position = random.nextInt(expected.size());
                tree.remove(expected.get(position));
                expected.remove(position);
            }
            else if ( operation == 1 && expected.size() > 0 ) {
                int position = random.nextInt(expected.size());
                _Treap.Node<Integer> node = expected.get(position);
                expected.add(position, tree.addBefore(node.getValue(), node));
            }
            else {
                int value = random.nextInt(50);
                int position = 0;
                while ( position < expected.size() && expected.get(position).getValue() <= value ) {
                    ++position;
                }
                expected.add(position, tree.add(value, new IsLess()));
            }
        }

        boolean isEqual = !tree.isEmpty() && expected.size() > 0;
        _Treap.Node<Integer> node = isEqual ? tree.first() : null;
        for ( int i = 0; i < expected.size(); ++i ) {
            isEqual = isEqual && node == expected.get(i);
            node = node == null ? null : tree.next(node);
        }

        // Assert
        expectTrue(isEqual && node == null, "wrong sequence");
    }
}
