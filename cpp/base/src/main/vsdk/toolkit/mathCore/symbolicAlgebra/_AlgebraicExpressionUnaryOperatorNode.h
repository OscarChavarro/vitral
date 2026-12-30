#ifndef __ALGEBRAIC_EXPRESSION_UNARY_OPERATOR_NODE__
#define __ALGEBRAIC_EXPRESSION_UNARY_OPERATOR_NODE__

#include "vsdk/toolkit/mathCore/symbolicAlgebra/_AlgebraicExpressionNode.h"

class AlgebraicExpression;

class _AlgebraicExpressionUnaryOperatorNode : public _AlgebraicExpressionNode {
private:
    /// BORROW: expression that owns the tree of this node, and outlives it; never deleted here.
    const AlgebraicExpression* parentRef;
    java::String operatorName;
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
                                          const java::String& operatorName);
    virtual ~_AlgebraicExpressionUnaryOperatorNode();

    /**
    @param operand operand of the operator, owned by this node
    */
    /// OWN: `operand`: ownership passes to this node; deleted in the destructor, or when it is
    /// replaced.
    void setOperand(_AlgebraicExpressionNode* operand);
    virtual double eval() const override;
    virtual java::String toString() const override;
};

#endif
