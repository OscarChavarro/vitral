#ifndef __MAP_ENTRY__
#define __MAP_ENTRY__

/**
Emulation of `java.util.Map.Entry`: a key with its value.

C++ port note: legacy compilers do not take a class nested in a template, so it
is a class apart. The entries of `LinkedHashMap.entrySet` have these methods
without implementing this interface, so that they have no virtual methods.
*/
template <class K, class V>
class MapEntry {
  public:
    virtual ~MapEntry() {}
    virtual const K &getKey() const = 0;
    virtual const V &getValue() const = 0;

    /**
    @return the previous value
    */
    virtual V setValue(const V &value) = 0;
};

#endif
