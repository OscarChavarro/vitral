#ifndef __JAVA_MAP__
#define __JAVA_MAP__

#include "java/lang/Object.h"
#include "java/util/Optional.h"

namespace java {

/**
Emulation of `java.util.Map`: values with a key.

C++ port notes: `get` gives a pointer to the value, null when the key is
absent. `keySet`, `values` and `entrySet` are not here, because each map gives
objects of its own types.
*/
template <class K, class V>
class Map : public Object {
  public:
    /**
    Emulation of `java.util.Map.Entry`: a key with its value.

    C++ port note: the entries of `LinkedHashMap.entrySet` have these methods
    without implementing this interface, so that they have no virtual methods.
    */
    class Entry {
      public:
        virtual ~Entry() {}
        virtual const K &getKey() const = 0;
        virtual const V &getValue() const = 0;

        /**
        @return the previous value
        */
        virtual V setValue(const V &value) = 0;
    };

    virtual ~Map() {}

    virtual long size() const = 0;
    virtual bool isEmpty() const = 0;
    virtual bool containsKey(const K &key) const = 0;

    /// BORROW (return): value of this map, or null; valid until its key is removed.
    virtual V *get(const K &key) = 0;
    /// BORROW (return): value of this map, or null; valid until its key is removed.
    virtual const V *get(const K &key) const = 0;

    /**
    @return the previous value of the key, empty when it had none (Java: null)
    */
    virtual Optional<V> put(const K &key, const V &value) = 0;

    /**
    @return the previous value of the key, empty when it had none (Java: null)
    */
    virtual Optional<V> remove(const K &key) = 0;

    virtual void clear() = 0;
};

}

#endif
