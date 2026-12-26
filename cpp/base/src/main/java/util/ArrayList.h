#ifndef __ARRAY_LIST__
#define __ARRAY_LIST__

#include "java/util/Iterator.h"
#include "java/util/List.h"

namespace java {
    /**
    The type of `ArrayList::remove(Object)` (internal to `ArrayList`):
    `bool`, but no method at all for `long` elements.
    */
    template <class U>
    class _ArrayListElementRemoval {
    public:
        typedef bool type;
        typedef U element;
    };

    template <>
    class _ArrayListElementRemoval<long> {
    };

    template<class T>
    class ArrayList final : public List<T> {
    private:
        long int currentSize;
        long int maxSize;
        /// OWN: deleted in `ArrayList::add`, `ArrayList::dispose`, `ArrayList::ensureCapacity`.
        T *Data;
        // Made by the default constructor: the first storage has 10 elements
        bool defaultCapacity;

        long int newCapacity(long int minCapacity) const;
        void grow(long int minCapacity);

        void init()
        {
            if (maxSize > 0) {
                Data = new T[maxSize];
                if (!Data) {
                    maxSize = 0;
                }
            } else {
                Data = nullptr;
            }
            currentSize = 0;
        }

    public:
        ArrayList();
        /**
        @throws IllegalArgumentException when `initialCapacity` is negative
        */
        explicit ArrayList(long initialCapacity);
        ArrayList(const ArrayList& other);

        /**
        As Java `ArrayList.iterator`: the elements from index 0 on.
        */
        Iterator<T> iterator() const;

        /**
        As Java `ArrayList(Collection)`: the elements of `collection` (any
        collection with an `iterator()`, as `TreeSet`) in its iteration order.
        */
        template <class C, class I = decltype(((const C *)nullptr)->iterator())>
        explicit ArrayList(const C &collection) : ArrayList()
        {
            I iterator = collection.iterator();
            while ( iterator.hasNext() ) {
                add(iterator.next());
            }
        }

        ArrayList& operator=(const ArrayList& other);
        ArrayList(ArrayList&& other) noexcept;
        ArrayList& operator=(ArrayList&& other) noexcept;
        ~ArrayList();

        void dispose() override;

        long int size() const override;
        /**
        As Java `List.get`: the element itself (a reference), so that it can
        be changed in place, as an object of a Java list.
        @throws IndexOutOfBoundsException when `i < 0` or `i >= size()`
        */
        T &get(long int i) override;
        const T &get(long int i) const override;

        bool add(T elem) override;
        /**
        As Java `ArrayList.ensureCapacity`: room for `minCapacity` elements
        without reallocating.
        */
        void ensureCapacity(long int minCapacity);
        void add(long int pos, T elem);
        /**
        @return the removed element
        */
        T remove(long int pos) override;

        /**
        As Java `List.remove(Object)`: removes the first element equal
        (`Objects.equals`) to `data`.
        @return true if an element was removed
        Not available for an `ArrayList<long>`, where it would be the same
        call as `remove(long)` (Java tells them apart by boxing).
        */
        template <class U = T>
        typename _ArrayListElementRemoval<U>::type
        remove(const typename _ArrayListElementRemoval<U>::element &data);
        /**
        @return the element that was at `pos`
        @throws IndexOutOfBoundsException when `pos < 0` or `pos >= size()`
        */
        T set(long int pos, T elem) override;
        void clear() override;

        bool isEmpty() const override;

        /**
        @return the index of the first element equal (`Objects.equals`) to
        `elem`, or -1
        */
        long int indexOf(const T &elem) const;
        bool contains(const T &elem) const override;
        ArrayList toArray() const override { return *this; }
        /**
        As Java `ArrayList.addAll(Collection)`: appends the elements of
        `other` in their order; `list.addAll(list)` appends a copy of the list.
        @return true if this list changed
        */
        bool addAll(const ArrayList &other);

        /**
        As Java `ArrayList.addAll(int, Collection)`: inserts the elements of
        `other` in their order before the element `pos`; `pos == size()`
        appends them, and `list.addAll(pos, list)` inserts a copy of the list.
        @throws IndexOutOfBoundsException when `pos < 0` or `pos > size()`; the
        list is left unchanged
        @return true if this list changed
        */
        bool addAll(long int pos, const ArrayList &other);

        /**
        @return true if both lists have equal (`Objects.equals`) elements in the same
        order (Java `List.equals`)
        */
        bool equals(const ArrayList &other) const;

        /**
        Emulation of `java.util.List.sort`: the stable sort of Java (see
        `TimSort`). `comparator` is a `Comparator<T>`, a
        lambda `(const T &a, const T &b) -> int` with the same convention,
        or a C++ ordering predicate `(const T &a, const T &b) -> bool` (true
        when `a` goes before `b`).
        */
        template <class C>
        void sort(const C &comparator);

        /**
        As `list.sort(null)` in Java: natural order (`compareTo`, or `operator<`
        for the primitive types).
        */
        void sort(decltype(nullptr));
    };
}

#endif
