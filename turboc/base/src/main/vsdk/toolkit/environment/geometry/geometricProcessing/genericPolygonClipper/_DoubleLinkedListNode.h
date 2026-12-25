#ifndef __DOUBLE_LINKED_LIST_NODE__
#define __DOUBLE_LINKED_LIST_NODE__

#include "vsdk/toolkit/common/VSDK.h"

template <class E>
class _DoubleLinkedListNode {
private:
    E data;
    _DoubleLinkedListNode<E>* next;
    _DoubleLinkedListNode<E>* previous;
    BOOLEAN head;

public:
    _DoubleLinkedListNode() : next(0), previous(0), head(FALSE) {}

    const E &getData() const { return data; }
    E &getData() { return data; }
    void setData(const E &value) { data = value; }
    _DoubleLinkedListNode<E> *getNext() const { return next; }
    void setNext(_DoubleLinkedListNode<E> *value) { next = value; }
    _DoubleLinkedListNode<E> *getPrevious() const { return previous; }
    void setPrevious(_DoubleLinkedListNode<E> *value) { previous = value; }
    BOOLEAN isHead() const { return head; }
    void setHead(BOOLEAN value) { head = value; }
};

#endif
