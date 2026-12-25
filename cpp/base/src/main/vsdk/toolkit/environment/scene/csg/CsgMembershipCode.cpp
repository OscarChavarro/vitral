#include "vsdk/toolkit/environment/scene/csg/CsgExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgMembershipCode.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperandView.h"

CsgMembershipCode::CsgMembershipCode() : codes(), leafCount(0) {}

bool CsgMembershipCode::compile(const CsgExpression& expression)
{
    codes.clear();
    leafCount=0;
    return compileNode(expression,0);
}

// depth: values already on the stack when the node starts
bool CsgMembershipCode::compileNode(const CsgExpression& expression, int depth)
{
    const CsgOperation operation=expression.getOperation();
    const int code=operation==CsgOperation::UNION ? UNION_CODE :
        operation==CsgOperation::INTERSECTION ? INTERSECTION_CODE : DIFFERENCE_CODE;
    for (long int i=0;i<expression.getOperandCount();++i) {
        const int operandDepth=i==0 ? depth : depth+1;
        if (operandDepth>=MAXIMUM_DEPTH) return false;
        /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function; never
        /// deleted here.
        const CsgExpression* childRef=expression.getOperand(i)->getChildExpression();
        if (childRef) {
            if (!compileNode(*childRef,operandDepth)) return false;
        }
        else codes.add(leafCount++);
        if (i>0) codes.add(code);
    }
    return true;
}
