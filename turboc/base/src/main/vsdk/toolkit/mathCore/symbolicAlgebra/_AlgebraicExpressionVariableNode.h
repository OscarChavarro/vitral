#ifndef __ALGBRC_EXPRSSN_VRBL_ND__
#define __ALGBRC_EXPRSSN_VRBL_ND__

#include "vsdk/toolkit/mathCore/symbolicAlgebra/_AlgebraicExpressionNode.h"

class AlgebraicExpression;

class _AlgebraicExpressionVariableNode : public _AlgebraicExpressionNode {
private:
    /// BORROW: expression that owns the tree of this node, and outlives it; never deleted here.
    const AlgebraicExpression* parentRef;
    String name;

public:
    /// BORROW: `parentRef`: expression that owns the tree of this node, and outlives it; never
    /// deleted here.
    _AlgebraicExpressionVariableNode(const AlgebraicExpression* parentRef,
                                     const String& name);
    virtual double eval() const;
    virtual String toString() const;
};

#endif
