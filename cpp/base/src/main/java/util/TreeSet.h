#ifndef __JAVA_TREE_SET__
#define __JAVA_TREE_SET__

#include "java/util/ArrayList.h"
#include "java/util/Iterator.h"
#include "java/util/NoSuchElementException.h"
#include "java/util/Set.h"
#include "java/util/TreeMap.h"

namespace java {

/**
Emulation of `java.util.TreeSet`: the keys of a `TreeMap`, sorted with their
natural order (`compareTo`, or `operator<` for the primitive types), and
`iterator()` gives them in that order.
*/
template <class T>
class TreeSet final: public Set<T> {
  private:
    TreeMap<T, bool> map;

    /// ARENA: `nodeRef`: entry of the map of a set.
    static const T &elementOf(const _TreeMapNode *nodeRef);

  public:
    TreeSet();
    TreeSet(const TreeSet &other);
    ~TreeSet();

    TreeSet &operator=(const TreeSet &other);

    void clear() override;
    long size() const override;
    bool isEmpty() const override;
    bool contains(const T &element) const override;

    /**
    @return true if the element was not present before
    */
    bool add(const T &element) override;

    /**
    @return true if the element was present
    */
    bool remove(const T &element) override;

    /**
    @return true if both sets have the same elements (Java `Set.equals`)
    */
    bool equals(const TreeSet &other) const;

    /**
    As Java `TreeSet.iterator`: the elements in ascending order.
    */
    Iterator<T> iterator() const;
    ArrayList<T> toArray() const override;

    /**
    @throws NoSuchElementException when the set is empty
    */
    const T &first() const;

    /**
    @throws NoSuchElementException when the set is empty
    */
    const T &last() const;

    /**
    Adds an element that is greater than all the other ones, without comparing
    it (internal to `TreeMap`).
    */
    void _addLast(const T &element);
};

}

#endif
