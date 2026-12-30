#ifndef __ALGBRC_EXPRSN_UNRY_OPRTR_ND__
#define __ALGBRC_EXPRSN_UNRY_OPRTR_ND__

#include "vsdk/toolkit/mathCore/symbolicAlgebra/_AlgebraicExpressionNode.h"

class AlgebraicExpression;

class _AlgebraicExpressionUnaryOperatorNode : public _AlgebraicExpressionNode {
private:
    /// BORROW: expression that owns the tree of this node, and outlives it; never deleted here.
    const AlgebraicExpression* parentRef;
    String operatorName;
    /// OWN: deleted in `_AlgebraicExpressionUnaryOperatorNode::setOperand`,
    /// `_AlgebraicExpressionUnaryOperatorNode::~_AlgebraicExpressionUnaryOperatorNode`.
    _AlgebraicExpressionNode* operand;

    _AlgebraicExpressionUnaryOperatorNode(
        const _AlgebraicExpressionUnaryOperatorNode& other);
    _AlgebraicExpressionUnaryOperatorNode& operator=(
        const _AlgebraicExpressionUnaryOperatorNode& other);

public:
    /// BORROW: `parentRef`: expression that owns the tree of this node, and outlives it; never
    /// deleted here.
    _AlgebraicExpressionUnaryOperatorNode(const AlgebraicExpression* parentRef,
                                          const String& operatorName);
    virtual ~_AlgebraicExpressionUnaryOperatorNode();

    /**
    @param operand operand of the operator, owned by this node
    */
    /// OWN: `operand`: ownership passes to this node; deleted in the destructor, or when it is
    /// replaced.
    void setOperand(_AlgebraicExpressionNode* operand);
    virtual double eval() const;
    virtual String toString() const;
};

#endif
