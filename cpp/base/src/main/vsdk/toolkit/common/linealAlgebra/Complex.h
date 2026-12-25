#ifndef __COMPLEX__
#define __COMPLEX__

#include "java/lang/String.h"
class Complex {
private:
    double r;
    double i;

public:

    Complex(double real, double imag) : r(real), i(imag) {}

    double abs() const;
    double phase() const;
    Complex plus(const Complex& b) const;
    Complex minus(const Complex& b) const;
    Complex times(const Complex& b) const;
    Complex times(double alpha) const;
    Complex conjugate() const;
    Complex reciprocal() const;
    Complex divides(const Complex& b) const;
    Complex exp() const;
    Complex sin() const;
    Complex cos() const;
    Complex tan() const;
    static Complex plus(const Complex& a, const Complex& b);
    /// OWN (return): new object; the caller deletes it.
    java::String* toString() const;

    double getR() const { return r; }
    double getI() const { return i; }
};

#endif
