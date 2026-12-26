#ifndef __JAVA_OBJECTS__
#define __JAVA_OBJECTS__

#include <cstdint>
#include <cstring>

namespace java {

/**
Emulation of `java.util.Objects`.
*/
class Objects {
  private:
    template <class A, class B>
    static auto
    equalsOf(const A &a, const B &b, int) -> decltype(a.equals(b))
    {
        return a.equals(b);
    }

    template <class A, class B>
    static auto
    equalsOf(const A &a, const B &b, long) -> decltype(static_cast<bool>(a == b))
    {
        return a == b;
    }

    // As the `equals` of `java.lang.Object`: it is the same object
    template <class A, class B>
    static bool
    equalsOf(const A &a, const B &b, ...)
    {
        return static_cast<const void *>(&a) == static_cast<const void *>(&b);
    }

    template <class A>
    static auto
    hashCodeOf(const A &a, int) -> decltype(a.hashCode())
    {
        return a.hashCode();
    }

    template <class A>
    static int
    hashCodeOf(const A &a, long)
    {
        return boxedHashCode(a);
    }

    // As the `hashCode` of the class that boxes each primitive type in Java
    static int boxedHashCode(bool value) { return value ? 1231 : 1237; }
    static int boxedHashCode(char value) { return value; }
    static int boxedHashCode(signed char value) { return value; }
    static int boxedHashCode(unsigned char value) { return value; }
    static int boxedHashCode(short value) { return value; }
    static int boxedHashCode(unsigned short value) { return value; }
    static int boxedHashCode(int value) { return value; }
    static int boxedHashCode(unsigned int value) { return static_cast<int>(value); }
    static int boxedHashCode(long value) { return boxedHashCode(static_cast<unsigned long long>(value)); }
    static int boxedHashCode(unsigned long value) { return boxedHashCode(static_cast<unsigned long long>(value)); }
    static int boxedHashCode(long long value) { return boxedHashCode(static_cast<unsigned long long>(value)); }

    static int
    boxedHashCode(unsigned long long value)
    {
        return static_cast<int>(static_cast<unsigned int>(value ^ (value >> 32)));
    }

    static int
    boxedHashCode(float value)
    {
        if ( value != value ) {
            return 0x7fc00000;
        }
        int bits;
        std::memcpy(&bits, &value, sizeof(bits));
        return bits;
    }

    static int
    boxedHashCode(double value)
    {
        if ( value != value ) {
            return 0x7ff80000;
        }
        unsigned long long bits;
        std::memcpy(&bits, &value, sizeof(bits));
        return boxedHashCode(bits);
    }

    /**
    A pointer is a Java reference without `hashCode`: an identity hash, from
    its address. The lowest bits, equal in all the addresses, are dropped.
    */
    /// BORROW: `valueRef`: only its address is used; never deleted here.
    static int
    boxedHashCode(const void *valueRef)
    {
        return boxedHashCode(static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(valueRef) >> 4));
    }

    [[noreturn]] static void throwIndexOutOfBounds(long int index, long int length);

  public:
    /**
    As Java `Objects.equals`: `a.equals(b)` for the types that have
    `equals` (the emulations of Java classes), and `==` for the primitive
    types and pointers (Java references compared by identity). An object
    of any other type is only equal to itself, as in Java.
    */
    template <class A, class B>
    static bool
    equals(const A &a, const B &b)
    {
        return equalsOf(a, b, 0);
    }

    /**
    As Java `Double.equals`, for elements and keys that Java boxes: NaN is
    equal to NaN, and 0.0 is not equal to -0.0.
    */
    static bool
    equals(const double &a, const double &b)
    {
        return a == b ? (a != 0.0 || std::memcmp(&a, &b, sizeof(a)) == 0) : (a != a && b != b);
    }

    /**
    As Java `Float.equals`, see the one of `double`.
    */
    static bool
    equals(const float &a, const float &b)
    {
        return a == b ? (a != 0.0f || std::memcmp(&a, &b, sizeof(a)) == 0) : (a != a && b != b);
    }

    /**
    As Java `Objects.hashCode`: `a.hashCode()` for the types that have it,
    the hash of the Java class that boxes the primitive types, and an
    identity hash for pointers. Any other type does not compile: a class
    used as a key must declare `equals` and `hashCode`, as in Java.
    */
    template <class A>
    static int
    hashCode(const A &a)
    {
        return hashCodeOf(a, 0);
    }

    /**
    As Java `Objects.checkIndex`.
    @return `index`
    @throws IndexOutOfBoundsException when `index < 0` or `index >= length`
    */
    static long int
    checkIndex(long int index, long int length)
    {
        // One comparison: a negative index is a very large unsigned one
        if ( static_cast<unsigned long>(index) >= static_cast<unsigned long>(length) ) {
            throwIndexOutOfBounds(index, length);
        }
        return index;
    }
};

}

#endif
