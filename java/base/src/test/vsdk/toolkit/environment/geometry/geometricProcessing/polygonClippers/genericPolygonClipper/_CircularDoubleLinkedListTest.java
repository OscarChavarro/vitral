package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.genericPolygonClipper;

import java.util.ArrayList;
import java.util.List;
import java.util.Random;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class _CircularDoubleLinkedListTest
{
    private static _CircularDoubleLinkedList<Integer> build(int... values)
    {
        _CircularDoubleLinkedList<Integer> list = new _CircularDoubleLinkedList<Integer>();
        for ( int value : values ) {
            list.add(value);
        }
        return list;
    }

    /** The data of the list, after checking the links and the mark of the head. */
    private static List<Integer> read(_CircularDoubleLinkedList<Integer> list)
    {
        List<Integer> data = new ArrayList<Integer>();
        _DoubleLinkedListNode<Integer> node = list.getHead();
        if ( node != null ) {
            do {
                assertThat(node.isHead()).isEqualTo(node == list.getHead());
                assertThat(node.getNext().getPrevious()).isSameAs(node);
                data.add(node.getData());
                node = node.getNext();
            } while ( node != list.getHead() );
        }
        assertThat(list.size()).isEqualTo(data.size());
        return data;
    }

    @Test
    void given_randomOperations_when_applied_then_theListIsAsAnArrayList()
    {
        // 1. Arrange
        Random random = new Random(1);
        _CircularDoubleLinkedList<Integer> list = build();
        List<Integer> model = new ArrayList<Integer>();

        for ( int i = 0; i < 2000; i++ ) {
            // Action
            int position = random.nextInt(model.size() + 1);
            switch ( random.nextInt(4) ) {
              case 0:
                list.add(i);
                model.add(i);
                break;
              case 1:
                list.add(position, i);
                model.add(position, i);
                break;
              case 2:
                if ( position < model.size() ) {
                    _DoubleLinkedListNode<Integer> node = list.getHead();
                    for ( int j = 0; j < position; j++ ) {
                        node = node.getNext();
                    }
                    assertThat(list.insertBefore(i, node).getData()).isEqualTo(i);
                    model.add(position, i);
                }
                break;
              default:
                if ( position < model.size() ) {
                    list.remove(position);
                    model.remove(position);
                }
                break;
            }

            // Assert
            assertThat(read(list)).isEqualTo(model);
        }
    }

    @Test
    void given_anIndexAfterTheEnd_when_addedOrRemoved_then_itIsAppendedOrAnError()
    {
        // 1. Arrange
        _CircularDoubleLinkedList<Integer> list = build(1, 2);

        // Action
        list.add(10, 3);

        // Assert
        assertThat(read(list)).containsExactly(1, 2, 3);
        assertThatThrownBy(() -> list.remove(3)).isInstanceOf(VSDKFatalException.class);
        assertThat(read(list)).containsExactly(1, 2, 3);
    }

    @Test
    void given_theHeadOfAnotherList_when_insertingBeforeIt_then_itIsAnError()
    {
        // 1. Arrange
        _CircularDoubleLinkedList<Integer> list = build(1, 2);
        _CircularDoubleLinkedList<Integer> other = build(3);

        // Action and Assert
        assertThatThrownBy(() -> list.insertBefore(4, other.getHead()))
            .isInstanceOf(VSDKFatalException.class);
        assertThat(read(list)).containsExactly(1, 2);
        assertThat(read(other)).containsExactly(3);
    }
}
