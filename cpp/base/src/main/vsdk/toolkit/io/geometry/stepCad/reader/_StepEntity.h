#ifndef __STEP_ENTITY__
#define __STEP_ENTITY__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/dataStructures/HashMapIterationOrder.h"

/**
Immutable value type representing one parsed ISO 10303-21 entity instance
from the DATA section of a STEP file.

The `name` field holds the uppercase entity type name
(e.g. "MANIFOLD_SOLID_BREP", "CARTESIAN_POINT"). For complex (ANDOR)
entity instances — those encoded as `( NAME1(...) NAME2(...) )` — the
name is "**COMPLEX**" and `params` contains a single element with the
raw body text; the topology builder ignores them during traversal.

The `params` list holds the raw top-level parameter strings as they
appear in the entity's parameter list, with no further interpretation.
Each entry may be a reference (`#id`), an aggregate (`(#1,#2,...)`),
a STEP string (`'...'`), an enumeration (`.T.`), a number, or a typed
value (`LENGTH_MEASURE(1.5E3)`).

This is an internal collaborator of `StepReader`.
*/
class _StepEntity {
public:
    /// BORROW: string constant; never deleted.
    static const char* const COMPLEX_NAME;

private:
    const int id;
    const java::String name;
    const java::ArrayList<java::String> params;

public:

    _StepEntity(int id, const java::String& name,
                const java::ArrayList<java::String>& params)
        : id(id), name(name), params(params)
    {
    }

    /**
    @return `#id=NAME[p1, p2, ...]`, as Java's `toString` (a `List` prints
    its elements between brackets, separated by ", ")
    */
    java::String toString() const
    {
        java::String out = java::String("#") + java::String::valueOf(id) +
            "=" + name + "[";
        long int i;
        for ( i = 0; i < params.size(); i++ ) {
            if ( i > 0 ) {
                out += ", ";
            }
            out += params.get(i);
        }
        out += "]";
        return out;
    }

    int getId() const { return id; }
    const java::String &getName() const { return name; }
    const java::ArrayList<java::String> &getParams() const { return params; }
};

/**
C++ port of the `Map<Integer, _StepEntity>` that `_StepTokenizer.parse`
returns (a Java `HashMap`). It owns its entities. Since `java::HashMap`
cannot be iterated, the keys are also kept in insertion order, and
`keysInJavaOrder` gives them in the order Java iterates its `HashMap`
(see `HashMapIterationOrder`), so `values()` loops visit the
entities as Java does.
*/
class _StepEntityMap {
public:
    _StepEntityMap() {}

    ~_StepEntityMap()
    {
        long int i;
        for ( i = 0; i < keysInInsertionOrder.size(); i++ ) {
            /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
            _StepEntity** eRef = map.get(keysInInsertionOrder.get(i));
            if ( eRef != nullptr ) {
                delete *eRef;
            }
        }
    }

    /**
    As Java's `put`: an entity with an existing id replaces the previous
    one, which keeps its place in the iteration order.
    @param entity entity to store, owned by the map from now on
    */
    /// OWN: `entity`: ownership passes to this map; deleted in the destructor, or in `put` when
    /// replaced.
    void put(int id, _StepEntity* entity)
    {
        /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
        _StepEntity** previousRef = map.get(id);
        if ( previousRef != nullptr ) {
            delete *previousRef;
        }
        else {
            keysInInsertionOrder.add(id);
        }
        map.put(id, entity);
    }

    /**
    @return the entity with the given id, or null
    */
    /// BORROW (return): entity owned by this map, or null; valid while the map lives; never deleted
    /// by the caller.
    _StepEntity* get(int id) const
    {
        /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
        const _StepEntity* const* eRef = map.get(id);
        return eRef != nullptr ? const_cast<_StepEntity*>(*eRef) : nullptr;
    }

    long int size() const
    {
        return keysInInsertionOrder.size();
    }

    /**
    @return the ids in the iteration order of a Java `HashMap`
    */
    java::ArrayList<int> keysInJavaOrder() const
    {
        return HashMapIterationOrder::integerKeys(keysInInsertionOrder);
    }

private:
    /// OWN: elements deleted in the destructor, or in `put` when replaced.
    java::HashMap<int, _StepEntity*> map;
    java::ArrayList<int> keysInInsertionOrder;

    _StepEntityMap(const _StepEntityMap&);
    _StepEntityMap& operator=(const _StepEntityMap&);
};

#endif
