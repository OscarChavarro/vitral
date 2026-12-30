#ifndef __ALGEBRAIC_EXPRESSION__
#define __ALGEBRAIC_EXPRESSION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"

class _AlgebraicExpressionNode;

/**
A `AlgebraicExpression` is an algebraic expression composed of algebraic
variables, unary and binary operators (including basic logarithmic,
exponential, and trigonometric functions) with a set of values for algebraic
variables that can be evaluated, giving as a result a `double` value.

This class establishes a Facade (Facade design pattern for all regular
expression operations) and plays a user role in a composite design pattern
with _AlgebraicExpression*Node classes.

The tokenization (`java.io.StreamTokenizer` as configured by the Java
version) and the construction of the expression tree follow the Java version
exactly, so both ports accept, reject and evaluate the same expressions.
*/
class AlgebraicExpression {
private:
    /// OWN: deleted in the destructor, and in `setExpression` when it is replaced.
    _AlgebraicExpressionNode* root;
    HashMap<String, double> values;

    static BOOLEAN isOperator(const String& cad);
    static ArrayList<String> tokenize(const String& text);
    /// OWN (return): new object; the caller deletes it.
    _AlgebraicExpressionNode* buildExpressionTree(
        ArrayList<String>& tokens) const;

    AlgebraicExpression(const AlgebraicExpression& other);
    AlgebraicExpression& operator=(const AlgebraicExpression& other);

public:
    AlgebraicExpression();
    virtual ~AlgebraicExpression();

    void defineValue(const String& name, double val);
    String toString() const;

    /**
    @throws AlgebraicExpressionException if the variable is not defined
    */
    double getVariableValue(const String& name) const;

    /**
    Changes the expression. The binary operators are, from higher to lower
    precedence, `^` (right associative), `*` and `/`, `+` and `-` (left
    associative). The sign `-` of an operand goes after `^`, so `-2^2` is -4.
    @param regexp text of the expression
    @throws AlgebraicExpressionException if the expression can not be parsed
    */
    void setExpression(const String& regexp);

    /**
    @throws AlgebraicExpressionException if the expression can not be
    evaluated
    */
    double eval() const;
};

#endif
