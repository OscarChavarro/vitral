#ifndef __ALGBRC_EXPRSN_BNRY_OPRTR_ND__
#define __ALGBRC_EXPRSN_BNRY_OPRTR_ND__

#include "vsdk/toolkit/mathCore/symbolicAlgebra/_AlgebraicExpressionNode.h"

class AlgebraicExpression;

class _AlgebraicExpressionBinaryOperatorNode : public _AlgebraicExpressionNode {
private:
    /// BORROW: expression that owns the tree of this node, and outlives it; never deleted here.
    const AlgebraicExpression* parentRef;
    char operatorChar;
    /// OWN: deleted in `_AlgebraicExpressionBinaryOperatorNode::setLeftOperand`,
    /// `_AlgebraicExpressionBinaryOperatorNode::~_AlgebraicExpressionBinaryOperatorNode`.
    _AlgebraicExpressionNode* leftOperand;
    /// OWN: deleted in `_AlgebraicExpressionBinaryOperatorNode::setRightOperand`,
    /// `_AlgebraicExpressionBinaryOperatorNode::~_AlgebraicExpressionBinaryOperatorNode`.
    _AlgebraicExpressionNode* rightOperand;

    _AlgebraicExpressionBinaryOperatorNode(
        const _AlgebraicExpressionBinaryOperatorNode& other);
    _AlgebraicExpressionBinaryOperatorNode& operator=(
        const _AlgebraicExpressionBinaryOperatorNode& other);

public:
    /// BORROW: `parentRef`: expression that owns the tree of this node, and outlives it; never
    /// deleted here.
    _AlgebraicExpressionBinaryOperatorNode(const AlgebraicExpression* parentRef,
                                           char op);
    virtual ~_AlgebraicExpressionBinaryOperatorNode();

    /**
    @param operand left operand, owned by this node
    */
    /// OWN: `operand`: ownership passes to this node; deleted in the destructor, or when it is
    /// replaced.
    void setLeftOperand(_AlgebraicExpressionNode* operand);

    /**
    @param operand right operand, owned by this node
    */
    /// OWN: `operand`: ownership passes to this node; deleted in the destructor, or when it is
    /// replaced.
    void setRightOperand(_AlgebraicExpressionNode* operand);
    virtual double eval() const;
    virtual String toString() const;
};

#endif
