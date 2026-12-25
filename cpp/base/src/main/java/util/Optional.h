#ifndef __JAVA_OPTIONAL__
#define __JAVA_OPTIONAL__

#include <new>

#include "java/lang/NullPointerException.h"
#include "java/util/NoSuchElementException.h"
#include "java/util/Objects.h"

namespace java {

/**
What `Optional` keeps for the result of a function (internal to
`Optional.map`): its type without reference nor `const`.
*/
template <class T>
class _OptionalValue {
  public:
    using type = T;
};

template <class T>
class _OptionalValue<const T> {
  public:
    using type = T;
};

template <class T>
class _OptionalValue<T &> {
  public:
    using type = typename _OptionalValue<T>::type;
};

/**
Emulation of `java.util.Optional`: a value or nothing. Its methods do not
change it; another one is assigned instead.

C++ port notes: the value is inside of the object, and no memory is taken for
it. It does not derive from `Object`, so an optional number is as cheap as a
number and a flag. `get` gives a reference to the value, as the lists of this
layer. `ofNullable` takes a pointer. Java `or` is a word of C++ and it is not
here, nor `stream`. A value that is a null pointer is the null of Java.
*/
template <class T>
class Optional final {
  private:
    // The value is made and destroyed by this class: without it, only its
    // place exists
    union {
        char nothing;
        T value;
    };
    bool present;

    template <class V>
    static bool
    isNull(const V &)
    {
        return false;
    }

    template <class V>
    static bool
    isNull(V *const &valueRef)
    {
        return valueRef == nullptr;
    }

    void
    checkPresent() const
    {
        if ( !present ) {
            throw NoSuchElementException("No value present");
        }
    }

    void
    destroy()
    {
        if ( present ) {
            present = false;
            value.~T();
        }
    }

  public:
    /**
    As `Optional.empty()`.
    */
    Optional(): nothing(0), present(false) {}

    Optional(const Optional &other): nothing(0), present(false)
    {
        if ( other.present ) {
            new (&value) T(other.value);
            present = true;
        }
    }

    Optional(Optional &&other): nothing(0), present(false)
    {
        if ( other.present ) {
            new (&value) T(static_cast<T &&>(other.value));
            present = true;
        }
    }

    ~Optional() { destroy(); }

    Optional &
    operator=(const Optional &other)
    {
        if ( present && other.present ) {
            value = other.value;
        }
        else if ( other.present ) {
            new (&value) T(other.value);
            present = true;
        }
        else {
            destroy();
        }
        return *this;
    }

    Optional &
    operator=(Optional &&other)
    {
        if ( present && other.present ) {
            value = static_cast<T &&>(other.value);
        }
        else if ( other.present ) {
            new (&value) T(static_cast<T &&>(other.value));
            present = true;
        }
        else {
            destroy();
        }
        return *this;
    }

    static Optional empty() { return Optional(); }

    /**
    @throws NullPointerException when the value is a null pointer
    */
    static Optional
    of(T value)
    {
        if ( isNull(value) ) {
            throw NullPointerException();
        }
        Optional optional;
        new (&optional.value) T(static_cast<T &&>(value));
        optional.present = true;
        return optional;
    }

    /**
    @param valueRef address of the value, which is copied; the optional is
    empty when it is null, or when the value is a null pointer
    */
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static Optional
    ofNullable(const T *valueRef)
    {
        return valueRef == nullptr || isNull(*valueRef) ? Optional() : of(*valueRef);
    }

    bool isPresent() const { return present; }
    bool isEmpty() const { return !present; }

    /**
    @throws NoSuchElementException when there is no value
    */
    const T &
    get() const
    {
        checkPresent();
        return value;
    }

    /**
    @throws NoSuchElementException when there is no value
    */
    T &
    get()
    {
        checkPresent();
        return value;
    }

    /**
    @throws NoSuchElementException when there is no value
    */
    const T &orElseThrow() const { return get(); }

    T
    orElse(T other) const
    {
        if ( present ) {
            return value;
        }
        return other;
    }

    /**
    @param supplier function without parameters, called only without a value
    */
    template <class S>
    T
    orElseGet(const S &supplier) const
    {
        if ( present ) {
            return value;
        }
        return supplier();
    }

    template <class C>
    void
    ifPresent(const C &action) const
    {
        if ( present ) {
            action(value);
        }
    }

    /**
    @param emptyAction function without parameters, called without a value
    */
    template <class C, class R>
    void
    ifPresentOrElse(const C &action, const R &emptyAction) const
    {
        if ( present ) {
            action(value);
        }
        else {
            emptyAction();
        }
    }

    /**
    @return this value when the predicate is true for it, or an empty optional
    */
    template <class P>
    Optional
    filter(const P &predicate) const
    {
        return present && predicate(value) ? *this : Optional();
    }

    /**
    @return the result of the function for the value; an empty optional
    without a value, or when the result is a null pointer
    */
    template <class F>
    auto
    map(const F &mapper) const
        -> Optional<typename _OptionalValue<decltype(mapper(*static_cast<const T *>(nullptr)))>::type>
    {
        using Result = typename _OptionalValue<decltype(mapper(*static_cast<const T *>(nullptr)))>::type;
        if ( !present ) {
            return Optional<Result>();
        }
        const Result result = mapper(value);
        return Optional<Result>::ofNullable(&result);
    }

    bool
    equals(const Optional &other) const
    {
        return present == other.present && (!present || Objects::equals(value, other.value));
    }

    /**
    @return the hash of the value, or 0 when there is none
    */
    int hashCode() const { return present ? Objects::hashCode(value) : 0; }
};

}

#endif
