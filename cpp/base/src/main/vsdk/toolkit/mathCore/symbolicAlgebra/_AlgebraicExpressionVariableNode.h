#ifndef __ALGEBRAIC_EXPRESSION_VARIABLE_NODE__
#define __ALGEBRAIC_EXPRESSION_VARIABLE_NODE__

#include "vsdk/toolkit/mathCore/symbolicAlgebra/_AlgebraicExpressionNode.h"

class AlgebraicExpression;

class _AlgebraicExpressionVariableNode : public _AlgebraicExpressionNode {
private:
    /// BORROW: expression that owns the tree of this node, and outlives it; never deleted here.
    const AlgebraicExpression* parentRef;
    java::String name;

public:
    /// BORROW: `parentRef`: expression that owns the tree of this node, and outlives it; never
    /// deleted here.
    _AlgebraicExpressionVariableNode(const AlgebraicExpression* parentRef,
                                     const java::String& name);
    virtual double eval() const override;
    virtual java::String toString() const override;
};

#endif
