package vsdk.toolkit.common.dataStructures;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
Direct coverage for the array-backed circular list that backs every face,
loop, edge, vertex and half-edge collection of PolyhedralBoundedSolid. The
first cases are the ones of the linked list it replaced, unchanged: the
order of elements and the preconditions are the same.

<p>Traceability: this container replaces the intrusive nxt/prv pointers of
[MANT1988] Ch. 10.2-10.3 and the list procedures of Ch. 11.2 (addlist,
dellist). The cases marked "hidden defect" were found by the Fable 5.2
kernel analysis (doc/polyhedralBoundedSolidDevelopment/Fable5.2Analysis.md,
defects L-01 to L-03).</p>
 */
class CircularArrayListTest
{
    @Test
    void given_threeElements_when_traversed_then_orderAndNeighborsAreCircular()
    {
        // 1. Arrange
        CircularArrayList<String> list = abc();

        // Action
        String next = list.nextOf("c");
        String previous = list.previousOf("a");

        // Assert
        assertThat(list.size()).isEqualTo(3);
        assertThat(list.get(0)).isEqualTo("a");
        assertThat(list.get(2)).isEqualTo("c");
        assertThat(next).isEqualTo("a");
        assertThat(previous).isEqualTo("c");
    }

    @Test
    void given_threeElements_when_insertBeforeHead_then_newElementBecomesHead()
    {
        // 1. Arrange
        CircularArrayList<String> list = abc();

        // Action
        list.insertBefore("x", "a");
        String next = list.nextOf("x");
        String previous = list.previousOf("x");

        // Assert
        assertThat(list.size()).isEqualTo(4);
        assertThat(list.get(0)).isEqualTo("x");
        assertThat(next).isEqualTo("a");
        assertThat(previous).isEqualTo("c");
    }

    @Test
    void given_threeElements_when_reverse_then_orderIsMirrored()
    {
        // 1. Arrange
        CircularArrayList<String> list = abc();

        // Action
        list.reverse();

        // Assert
        assertThat(list.get(0)).isEqualTo("c");
        assertThat(list.get(1)).isEqualTo("b");
        assertThat(list.get(2)).isEqualTo("a");
    }

    /**
    Defect L-01 (fixed): removeElemAtWindow() leaves `head` pointing at the
    removed node when the list becomes empty, so the next add() links the new
    element behind a stale node and get(0) resurrects the removed element.
    This is exactly the sequence lkev() performs when it kills the last edge
    of a loop (unlist both half-edges, then re-add the surviving one).
    */
    @Test
    void given_listEmptiedByRemove_when_add_then_onlyTheNewElementIsVisible()
    {
        // 1. Arrange
        CircularArrayList<String> list =
            new CircularArrayList<String>();
        list.add("a");

        // Action
        list.remove(0);

        list.add("b");
        String next = list.nextOf("b");
        String previous = list.previousOf("b");

        // Assert
        assertThat(list.size()).isEqualTo(1);
        assertThat(list.get(0)).isEqualTo("b");
        assertThat(next).isEqualTo("b");
        assertThat(previous).isEqualTo("b");
    }

    /**
    Defect L-01 (fixed, continued): after the stale-head corruption the ring
    holds a phantom node, so neighbor queries disagree with indexed access.
    */
    @Test
    void given_listEmptiedByRemove_when_addAndInsertBefore_then_neighborsMatchIndexOrder()
    {
        // 1. Arrange
        CircularArrayList<String> list =
            new CircularArrayList<String>();
        list.add("a");

        // Action
        list.remove(0);
        list.add("b");

        list.insertBefore("c", "b");
        String firstNext = list.nextOf("c");
        String secondNext = list.nextOf("b");

        // Assert
        assertThat(list.size()).isEqualTo(2);
        assertThat(list.get(0)).isEqualTo("c");
        assertThat(list.get(1)).isEqualTo("b");
        assertThat(firstNext).isEqualTo("b");
        assertThat(secondNext).isEqualTo("c");
    }

    /**
    Defect L-02 (fixed): remove(index) with an out-of-range index used to
    delete whatever element the window was left on by an unrelated earlier
    call. It is now a hard error that leaves the list unchanged.
    */
    @Test
    void given_windowLeftOnAnElement_when_removeWithInvalidIndex_then_errorAndNothingIsRemoved()
    {
        // 1. Arrange
        CircularArrayList<String> list = abc();

        // Action
        list.locateWindowAtElem("b");

        // Action / Assert
        assertThatThrownBy(() -> list.remove(7))
            .isInstanceOf(IndexOutOfBoundsException.class);

        // Assert
        assertThat(list.size()).isEqualTo(3);
        assertThat(list.get(1)).isEqualTo("b");
    }

    /**
    Defect L-03 (fixed): insertBefore(newElem, pivot) with a pivot that is
    not in the list used to insert at the head silently. It is now a hard
    error that leaves the list unchanged. Euler operators rely on this call (addhe) to place new
    half-edges, so a wrong pivot corrupts a loop without any diagnostic.
    */
    @Test
    void given_missingPivot_when_insertBefore_then_errorAndListIsNotModified()
    {
        // 1. Arrange
        CircularArrayList<String> list = abc();

        // Action / Assert
        assertThatThrownBy(() -> list.insertBefore("x", "not-in-list"))
            .isInstanceOf(IllegalArgumentException.class);

        // Assert
        assertThat(list.size()).isEqualTo(3);
        assertThat(list.get(0)).isEqualTo("a");
    }

    @Test
    void given_linkableElements_when_reorderedAndRemoved_then_neighborsStayConsistent()
    {
        // 1. Arrange
        CircularArrayList<Item> list = new CircularArrayList<>();
        Item a = new Item();
        Item b = new Item();
        Item c = new Item();
        list.add(a);
        list.add(b);
        list.add(c);

        // Action
        list.reverse();
        Item firstNext = list.nextOf(c);
        Item previous = list.previousOf(c);

        // Assert
        assertThat(firstNext).isSameAs(b);
        assertThat(previous).isSameAs(a);

        // Action
        list.swapElements(a, c);
        Item secondNext = list.nextOf(a);

        // Assert
        assertThat(list.get(0)).isSameAs(a);
        assertThat(secondNext).isSameAs(b);

        // Action
        list.locateWindowAtElem(b);
        list.removeElemAtWindow();
        Item thirdNext = list.nextOf(a);
        Item fourthNext = list.nextOf(c);

        // Assert
        assertThat(list.contains(b)).isFalse();
        assertThat(b.getListOwner()).isNull();
        assertThat(thirdNext).isSameAs(c);
        assertThat(fourthNext).isSameAs(a);

        // Action
        CircularArrayList<Item> other = new CircularArrayList<>();
        other.add(a);
        Item fifthNext = list.nextOf(a);
        Item sixthNext = other.nextOf(a);

        // Assert
        assertThat(fifthNext).as("falls back to a scan").isSameAs(c);
        assertThat(sixthNext).isSameAs(a);
    }

    /**
    Reading does not write: two index loops interleaved over the same list
    (the pattern of every "all pairs" pass of the kernel) see every pair,
    and several threads reading at once see the same elements.
    */
    @Test
    void given_sharedList_when_readFromSeveralThreads_then_everyReaderSeesTheSameOrder()
        throws Exception
    {
        // 1. Arrange
        CircularArrayList<Item> list = new CircularArrayList<>();
        Item[] items = new Item[2000];
        for ( int i = 0; i < items.length; i++ ) {
            items[i] = new Item();
            list.add(items[i]);
        }
        java.util.concurrent.ExecutorService pool =
            java.util.concurrent.Executors.newFixedThreadPool(8);
        java.util.List<java.util.concurrent.Future<Integer>> results =
            new java.util.ArrayList<>();

        // Action
        for ( int t = 0; t < 8; t++ ) {
            final int stride = t + 1;
            results.add(pool.submit(() -> {
                int mismatches = 0;
                for ( int round = 0; round < 50; round++ ) {
                    for ( int i = 0; i < items.length; i += stride ) {
                        if ( list.get(i) != items[i] ) mismatches++;
                        if ( list.nextOf(items[i]) !=
                             items[(i + 1) % items.length] ) mismatches++;
                        if ( list.get(items.length - 1 - i) !=
                             items[items.length - 1 - i] ) mismatches++;
                    }
                }
                return mismatches;
            }));
        }
        pool.shutdown();

        // Assert
        for ( java.util.concurrent.Future<Integer> r : results ) {
            assertThat(r.get()).isZero();
        }
    }

    @Test
    void given_linkableElements_when_everyKindOfEdit_then_handlesMatchIndexes()
    {
        // 1. Arrange
        CircularArrayList<Item> list = new CircularArrayList<>();
        Item[] items = new Item[40];
        for ( int i = 0; i < items.length; i++ ) {
            items[i] = new Item();
        }

        // Action
        for ( int i = 0; i < 20; i++ ) list.add(items[i]);

        // Assert
        assertHandles(list);

        // Action
        for ( int i = 20; i < 30; i++ ) list.insertBefore(items[i], items[i - 20]);

        // Assert
        assertHandles(list);

        // Action
        for ( int i = 30; i < 40; i++ ) list.push(items[i]);

        // Assert
        assertHandles(list);

        // Action
        list.remove(0);
        list.remove(list.size() - 1);
        list.remove(7);

        // Assert
        assertHandles(list);

        // Action
        list.locateWindowAtElem(items[5]);
        list.removeElemAtWindow();

        // Assert
        assertThat(items[5].getListOwner()).isNull();
        assertHandles(list);

        // Action
        list.swapElements(items[1], items[25]);
        list.reverse();

        // Assert
        assertHandles(list);

        // Action
        list.clear();

        // Assert
        assertThat(list.size()).isZero();
        for ( Item item : items ) {
            assertThat(item.getListOwner()).isNull();
        }
    }

    @Test
    void given_cursor_when_iteratedBothWays_then_itWrapsAround()
    {
        // 1. Arrange
        CircularArrayList<String> list = abc();

        // Action
        String firstNext = list.next();
        String secondNext = list.next();
        String thirdNext = list.next();
        String fourthNext = list.next();

        // Assert
        assertThat(firstNext).isEqualTo("a");
        assertThat(secondNext).isEqualTo("b");
        assertThat(thirdNext).isEqualTo("c");
        assertThat(fourthNext).isEqualTo("a");

        // Action
        list.locateWindowAtIndex(0);
        String firstPrevious = list.previous();
        String secondPrevious = list.previous();

        // Assert
        assertThat(firstPrevious).isEqualTo("a");
        assertThat(secondPrevious).isEqualTo("c");
        assertThat(list.getWindow()).isEqualTo("b");

        // Action
        list.push("z");

        // Assert
        assertThat(list.get(0)).isEqualTo("z");
        assertThat(list.getWindow()).isEqualTo("a");
    }

    private static void assertHandles(CircularArrayList<Item> list)
    {
        for ( int i = 0; i < list.size(); i++ ) {
            Item item = list.get(i);
            assertThat(item.getListOwner()).isSameAs(list);
            assertThat(item.getListIndex()).isEqualTo(i);
            assertThat(list.indexOf(item)).isEqualTo(i);
            assertThat(list.nextOf(item)).isSameAs(list.get((i + 1) % list.size()));
        }
    }

    private static final class Item implements ArrayLinkable
    {
        private Object listOwner;
        private int listIndex = -1;

        @Override
        public Object getListOwner()
        {
            return listOwner;
        }

        @Override
        public int getListIndex()
        {
            return listIndex;
        }

        @Override
        public void setListSlot(Object owner, int index)
        {
            listOwner = owner;
            listIndex = index;
        }
    }

    private static CircularArrayList<String> abc()
    {
        CircularArrayList<String> list =
            new CircularArrayList<String>();
        list.add("a");
        list.add("b");
        list.add("c");
        return list;
    }

    @Test
    void given_emptyList_when_cursorIsUsed_then_nothingIsReturnedNorRemoved()
    {
        // 1. Arrange
        CircularArrayList<String> list = new CircularArrayList<String>();

        // Action
        String next = list.next();
        String previous = list.previous();
        String window = list.getWindow();
        list.removeElemAtWindow();

        // Assert
        assertThat(next).isNull();
        assertThat(previous).isNull();
        assertThat(window).isNull();
        assertThat(list.size()).isZero();
    }

    @Test
    void given_clearedCursor_when_used_then_itStartsAtTheFirstElement()
    {
        // 1. Arrange
        CircularArrayList<String> forNext = abc();
        CircularArrayList<String> forPrevious = abc();
        CircularArrayList<String> forWindow = abc();
        forNext.locateWindowAtElem("missing");
        forPrevious.locateWindowAtElem("missing");
        boolean isFound = forWindow.locateWindowAtElem("missing");

        // Action
        String next = forNext.next();
        String previous = forPrevious.previous();
        String window = forWindow.getWindow();

        // Assert
        assertThat(isFound).isFalse();
        assertThat(next).isEqualTo("a");
        assertThat(previous).isEqualTo("a");
        assertThat(window).isEqualTo("a");
        assertThat(forNext.getWindow()).isEqualTo("b");
        assertThat(forPrevious.getWindow()).isEqualTo("c");
    }

    @Test
    void given_indexOutOfRange_when_locateWindowAtIndex_then_cursorStaysWhereItWas()
    {
        // 1. Arrange
        CircularArrayList<String> list = abc();
        boolean isFound = list.locateWindowAtElem("b");

        // Action
        list.locateWindowAtIndex(-1);
        String afterNegative = list.getWindow();
        list.locateWindowAtIndex(3);
        String afterTooLarge = list.getWindow();
        list.locateWindowAtIndex(2);
        String afterValid = list.getWindow();

        // Assert
        assertThat(isFound).isTrue();
        assertThat(afterNegative).isEqualTo("b");
        assertThat(afterTooLarge).isEqualTo("b");
        assertThat(afterValid).isEqualTo("c");
    }

    @Test
    void given_missingElement_when_swappedOrAskedForItsNeighbors_then_nothingChanges()
    {
        // 1. Arrange
        CircularArrayList<String> list = abc();

        // Action
        list.swapElements("a", "missing");
        list.swapElements("missing", "a");
        String previous = list.previousOf("missing");

        // Assert
        assertThat(previous).isNull();
        assertThat(list.get(0)).isEqualTo("a");
        assertThat(list.get(1)).isEqualTo("b");
        assertThat(list.get(2)).isEqualTo("c");
    }

    @Test
    void given_clearedCursor_when_removeElemAtWindow_then_nothingIsRemoved()
    {
        // 1. Arrange
        CircularArrayList<String> list = abc();
        list.locateWindowAtElem("missing");

        // Action
        list.removeElemAtWindow();

        // Assert
        assertThat(list.size()).isEqualTo(3);
    }

    @Test
    void given_indexOutOfRange_when_get_then_fatalErrorIsRaised()
    {
        // 1. Arrange
        CircularArrayList<String> list = abc();

        // Action / Assert
        assertThatThrownBy(() -> list.get(3))
            .isInstanceOf(VSDKFatalException.class)
            .hasMessageContaining("index 3")
            .hasMessageContaining("3 elements");
        assertThatThrownBy(() -> list.get(-1)).isInstanceOf(VSDKFatalException.class);
    }

    @Test
    void given_emptyList_when_push_then_cursorIsClearedAndLaterPushesKeepThePreviousFirst()
    {
        // 1. Arrange
        CircularArrayList<String> list = new CircularArrayList<String>();

        // Action
        list.push("b");
        list.removeElemAtWindow();
        int sizeAfterFirstPush = list.size();
        list.push("a");
        String window = list.getWindow();

        // Assert
        assertThat(sizeAfterFirstPush).isEqualTo(1);
        assertThat(list.get(0)).isEqualTo("a");
        assertThat(window).isEqualTo("b");
    }
}
