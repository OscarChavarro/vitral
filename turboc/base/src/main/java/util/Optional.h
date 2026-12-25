#ifndef __OPTIONAL__
#define __OPTIONAL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/NullPointerException.h"
#include "java/lang/Runnable.h"
#include "java/util/NoSuchElementException.h"
#include "java/util/Objects.h"
#include "java/util/_NullValue.h"
#include "java/util/function/Consumer.h"
#include "java/util/function/Predicate.h"
#include "java/util/function/Supplier.h"

/**
Emulation of `java.util.Optional`: a value or nothing. Its methods do not
change it; another one is assigned instead.

C++ port notes: the value is inside of the object, so its type has a default
constructor, as the elements of an `ArrayList`: an empty optional has the
default value. `get` gives a reference to the value, as the lists of this
layer. `ofNullable` takes a pointer. A value that is a null pointer is the null
of Java (see `_NullValue.h`). `map` and `flatMap` are not here: they need
member templates, which the legacy compilers do not have.
*/
template <class T>
class Optional {
  private:
    T value;
    BOOLEAN present;

    void checkPresent() const
    {
        if ( !present ) {
            throw NoSuchElementException("No value present");
        }
    }

  public:
    /**
    As `Optional.empty()`.
    */
    Optional(): value(), present(FALSE) {}

    Optional(const Optional<T> &other): value(other.value), present(other.present) {}

    Optional<T> &operator=(const Optional<T> &other)
    {
        value = other.value;
        present = other.present;
        return *this;
    }

    static Optional<T> empty()
    {
        Optional<T> optional;
        return optional;
    }

    /**
    @throws NullPointerException when the value is a null pointer
    */
    static Optional<T> of(const T &inValue)
    {
        if ( vsdkIsNull(inValue) ) {
            throw NullPointerException();
        }
        Optional<T> optional;
        optional.value = inValue;
        optional.present = TRUE;
        return optional;
    }

    /**
    @param valueRef address of the value, which is copied; the optional is
    empty when it is null, or when the value is a null pointer
    */
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static Optional<T> ofNullable(const T *valueRef)
    {
        Optional<T> optional;
        if ( valueRef != NULL && !vsdkIsNull(*valueRef) ) {
            optional.value = *valueRef;
            optional.present = TRUE;
        }
        return optional;
    }

    BOOLEAN isPresent() const { return present; }
    BOOLEAN isEmpty() const { return !present; }

    /**
    @throws NoSuchElementException when there is no value
    */
    const T &get() const
    {
        checkPresent();
        return value;
    }

    /**
    @throws NoSuchElementException when there is no value
    */
    T &get()
    {
        checkPresent();
        return value;
    }

    /**
    @throws NoSuchElementException when there is no value
    */
    const T &orElseThrow() const
    {
        checkPresent();
        return value;
    }

    T orElse(const T &other) const
    {
        if ( present ) {
            return value;
        }
        return other;
    }

    /**
    @param supplier called only without a value
    */
    T orElseGet(Supplier<T> &supplier) const
    {
        if ( present ) {
            return value;
        }
        return supplier.get();
    }

    void ifPresent(Consumer<T> &action) const
    {
        if ( present ) {
            action.accept(value);
        }
    }

    /**
    @param emptyAction called without a value
    */
    void ifPresentOrElse(Consumer<T> &action, Runnable &emptyAction) const
    {
        if ( present ) {
            action.accept(value);
        }
        else {
            emptyAction.run();
        }
    }

    /**
    @return this value when the predicate is true for it, or an empty optional
    */
    Optional<T> filter(Predicate<T> &predicate) const
    {
        Optional<T> optional;
        if ( present && predicate.test(value) ) {
            optional = *this;
        }
        return optional;
    }

    BOOLEAN equals(const Optional<T> &other) const
    {
        return present == other.present && (!present || Objects<T>::equals(value, other.value));
    }

    /**
    @return the hash of the value (see `Objects`), or 0 when there is none
    */
    long hashCode() const
    {
        if ( !present ) {
            return 0;
        }
        return Objects<T>::hashCode(value);
    }
};

#endif
