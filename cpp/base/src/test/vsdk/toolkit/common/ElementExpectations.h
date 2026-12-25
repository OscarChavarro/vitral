#ifndef __ELEMENT_EXPECTATIONS__
#define __ELEMENT_EXPECTATIONS__

#include <initializer_list>
#include <gtest/gtest.h>

/**
Expectations over the elements of an array: any type with `[]` or `get`.
*/
template <class T>
auto elementAt(const T &elements, int i, int) -> decltype(elements.get(i))
{
    return elements.get(i);
}

template <class T>
auto elementAt(const T &elements, int i, long) -> decltype(elements[i])
{
    return elements[i];
}

/// The first elements are the expected ones, in that order
template <class T>
void expectElements(std::initializer_list<double> expected, const T &elements)
{
    int i = 0;
    for ( double value : expected ) {
        EXPECT_EQ(static_cast<double>(elementAt(elements, i, 0)), value) << "element " << i;
        i++;
    }
}

/// The same with a tolerance
template <class T>
void expectElementsNear(std::initializer_list<double> expected, const T &elements, double tolerance)
{
    int i = 0;
    for ( double value : expected ) {
        EXPECT_NEAR(static_cast<double>(elementAt(elements, i, 0)), value, tolerance) << "element " << i;
        i++;
    }
}

#endif
