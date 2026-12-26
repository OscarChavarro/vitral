#ifndef __MAP__
#define __MAP__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Object.h"
#include "java/util/MapEntry.h"
#include "java/util/Optional.h"

/**
Emulation of `java.util.Map`: values with a key.

C++ port notes: `get` gives a pointer to the value, null when the key is
absent. `keySet`, `values` and `entrySet` are not here, because each map gives
objects of its own types. `Map.Entry` is the class `MapEntry`.
*/
template <class K, class V>
class Map : public Object {
  public:
    virtual ~Map() {}

    virtual long size() const = 0;
    virtual BOOLEAN isEmpty() const = 0;
    virtual BOOLEAN containsKey(const K &key) const = 0;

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

#endif
