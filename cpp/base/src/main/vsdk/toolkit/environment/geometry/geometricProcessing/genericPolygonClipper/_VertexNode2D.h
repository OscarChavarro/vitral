#ifndef __VERTEX_NODE_2_D__
#define __VERTEX_NODE_2_D__

#include "vsdk/toolkit/common/color/ColorRgb.h"
template <class E> class _DoubleLinkedListNode;

class _VertexNode2D {
private:
    double x;
    double y;
    ColorRgb color;
    unsigned char flags;
    _DoubleLinkedListNode<_VertexNode2D>* pairNode;

public:

    _VertexNode2D() : x(0), y(0), color(), flags(0), pairNode(0) {}
    _VertexNode2D(double x, double y) : x(x), y(y), color(), flags(0), pairNode(0) {}
    _VertexNode2D(double x, double y, double r, double g, double b)
        : x(x), y(y), color(r, g, b), flags(0), pairNode(0) {}
    _VertexNode2D(const _VertexNode2D& other)
        : x(other.x), y(other.y), color(other.color.r(), other.color.g(), other.color.b()),
          flags(other.flags), pairNode(other.pairNode) {}
    // Declared, as the copy constructor is: field by field
    _VertexNode2D& operator=(const _VertexNode2D& other) {
        x = other.x;
        y = other.y;
        color = other.color;
        flags = other.flags;
        pairNode = other.pairNode;
        return *this;
    }

    double getX() const { return x; }
    double getY() const { return y; }
    const ColorRgb &getColor() const { return color; }
    unsigned char getFlags() const { return flags; }
    void setFlags(unsigned char value) { flags = value; }
    _DoubleLinkedListNode<_VertexNode2D> *getPairNode() const { return pairNode; }
    void setPairNode(_DoubleLinkedListNode<_VertexNode2D> *value) { pairNode = value; }
};

#endif
