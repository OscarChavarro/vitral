#ifndef __CIRCULAR_DOUBLE_LINKED_LIST__
#define __CIRCULAR_DOUBLE_LINKED_LIST__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_DoubleLinkedListNode.h"
template <class E>
class _CircularDoubleLinkedList {
private:
    _DoubleLinkedListNode<E>* head;
    int currentSize;

public:
    _CircularDoubleLinkedList() : head(0), currentSize(0) {}

    ~_CircularDoubleLinkedList() {
        while (currentSize > 0) remove(0);
    }

    int size() const { return currentSize; }

    void add(const E& data) {
        _DoubleLinkedListNode<E>* newNode = new _DoubleLinkedListNode<E>();
        newNode->setData(data);
        if (head == 0) {
            newNode->setPrevious(newNode);
            newNode->setNext(newNode);
            newNode->setHead(true);
            head = newNode;
            currentSize = 1;
        }
        else {
            newNode->setPrevious(head->getPrevious());
            newNode->setNext(head);
            head->getPrevious()->setNext(newNode);
            head->setPrevious(newNode);
            ++currentSize;
        }
    }

    void add(int ind, const E& data) {
        if (head == 0 || ind >= currentSize) { add(data); return; }
        _DoubleLinkedListNode<E>* newNode = new _DoubleLinkedListNode<E>();
        newNode->setData(data);
        if (ind == 0) {
            head->getPrevious()->setNext(newNode);
            newNode->setPrevious(head->getPrevious());
            newNode->setNext(head);
            newNode->setHead(true);
            head->setHead(false);
            head->setPrevious(newNode);
            head = newNode;
            ++currentSize;
            return;
        }
        _DoubleLinkedListNode<E>* iterator = head;
        for (int i = 0; i < ind; ++i) iterator = iterator->getNext();
        iterator->getPrevious()->setNext(newNode);
        newNode->setPrevious(iterator->getPrevious());
        newNode->setNext(iterator);
        iterator->setPrevious(newNode);
        ++currentSize;
    }

    void remove(int ind) {
        // An unsigned comparison also rejects a negative index, and lets no
        // compiler fold the check of remove(size() - 1) assuming that signed
        // arithmetic does not overflow (-Wstrict-overflow of g++ 6 in 32 bits)
        if (static_cast<unsigned int>(ind) >= static_cast<unsigned int>(currentSize)) {
            Logger::reportMessage("_CircularDoubleLinkedList", Logger::FATAL_ERROR,
                "remove", "Circ double linked list error: index out of bounds for remove operation.");
            return;
        }
        if (currentSize == 1) {
            delete head;
            head = 0;
            currentSize = 0;
            return;
        }
        _DoubleLinkedListNode<E>* target;
        if (ind == 0) {
            target = head;
            head->getPrevious()->setNext(head->getNext());
            head->getNext()->setPrevious(head->getPrevious());
            head = head->getNext();
            head->setHead(true);
        }
        else {
            target = head;
            for (int i = 0; i < ind; ++i) target = target->getNext();
            target->getPrevious()->setNext(target->getNext());
            target->getNext()->setPrevious(target->getPrevious());
        }
        delete target;
        --currentSize;
    }

    _DoubleLinkedListNode<E>* insertBefore(const E& data, _DoubleLinkedListNode<E>* node) {
        if (((node->isHead()) && node != head) || head == 0) {
            Logger::reportMessage("_CircularDoubleLinkedList", Logger::FATAL_ERROR,
                "insertBefore", "Circ double linked list error: node not in this list.");
            return 0;
        }
        _DoubleLinkedListNode<E>* newNode = new _DoubleLinkedListNode<E>();
        newNode->setData(data);
        if (node == head) {
            head->getPrevious()->setNext(newNode);
            newNode->setHead(true);
            newNode->setPrevious(head->getPrevious());
            newNode->setNext(head);
            head->setHead(false);
            head->setPrevious(newNode);
            head = newNode;
        }
        else {
            node->getPrevious()->setNext(newNode);
            newNode->setPrevious(node->getPrevious());
            newNode->setNext(node);
            node->setPrevious(newNode);
        }
        ++currentSize;
        return newNode;
    }

    _DoubleLinkedListNode<E>* getHead() const { return head; }
};

#endif
