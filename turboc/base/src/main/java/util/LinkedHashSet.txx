#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/LinkedHashSet.h"

template <class E>
BOOLEAN
LinkedHashSet<E>::containsAll(const LinkedHashSet<E> &other) const {
    _LinkedKeyIterator<E, BOOLEAN> elements(other.table);
    while ( elements.hasNext() ) {
        if ( !contains(elements.next()) ) {
            return FALSE;
        }
    }
    return TRUE;
}

template <class E>
BOOLEAN
LinkedHashSet<E>::add(const E &element) {
    BOOLEAN isNew = FALSE;
    const BOOLEAN present = TRUE;
    table.findOrAdd(element, present, isNew);
    return isNew;
}

template <class E>
BOOLEAN
LinkedHashSet<E>::addAll(const LinkedHashSet<E> &other) {
    const long previousSize = size();
    _LinkedKeyIterator<E, BOOLEAN> elements(other.table);
    while ( elements.hasNext() ) {
        add(elements.next());
    }
    return size() != previousSize;
}

template <class E>
long
LinkedHashSet<E>::hashCode() const {
    unsigned long hash = 0;
    _LinkedKeyIterator<E, BOOLEAN> elements(table);
    while ( elements.hasNext() ) {
        hash = (hash + (unsigned long)Objects<E>::hashCode(elements.next())) & 0xFFFFFFFFUL;
    }
    return vsdkJavaInt(hash);
}

template <class E>
ArrayList<E>
LinkedHashSet<E>::toArray() const {
    ArrayList<E> list(size());
    _LinkedKeyIterator<E, BOOLEAN> elements(table);
    while ( elements.hasNext() ) {
        list.add(elements.next());
    }
    return list;
}
