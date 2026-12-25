#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgVersionStamp.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperandView.h"

CsgVersionStamp::CsgVersionStamp() : expressions(4), expressionVersions(4), operands(8),
    operandVersions(8), path(4), complete(FALSE), captured(FALSE) {}
CsgVersionStamp::CsgVersionStamp(const CsgVersionStamp& other) : expressions(4), expressionVersions(4),
    operands(8), operandVersions(8), path(4), complete(FALSE), captured(FALSE) { *this=other; }
CsgVersionStamp& CsgVersionStamp::operator=(const CsgVersionStamp& other)
{
    if (this!=&other) { long int i;
        clear();
        for (i =0;i<other.expressions.size();++i) {
            expressions.add(other.expressions.get(i)); expressionVersions.add(other.expressionVersions.get(i));
        }
        for (i =0;i<other.operands.size();++i) {
            operands.add(other.operands.get(i)); operandVersions.add(other.operandVersions.get(i));
        }
        complete=other.complete; captured=other.captured;
    }
    return *this;
}
CsgVersionStamp::~CsgVersionStamp() {}
void CsgVersionStamp::clear()
{
    expressions.clear(); expressionVersions.clear(); operands.clear(); operandVersions.clear();
    path.clear(); complete=FALSE; captured=FALSE;
}

BOOLEAN CsgVersionStamp::record(const CsgExpression& expression)
{
    if (path.contains(&expression) || !path.add(&expression)) return FALSE;
    long long version=0;
    if (!expression.queryStructureVersion(version)) complete=FALSE;
    if (!expressions.add(&expression) || !expressionVersions.add(version)) return FALSE;
    for (long int i=0;i<expression.getOperandCount();++i) {
        /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
        /// here.
        const CsgOperandView* operandRef=expression.getOperand(i);
        if (!operandRef) { complete=FALSE; continue; }
        long long operandVersion=0;
        if (!operandRef->queryModificationVersion(operandVersion)) complete=FALSE;
        if (!operands.add(operandRef) || !operandVersions.add(operandVersion)) return FALSE;
        /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function; never
        /// deleted here.
        const CsgExpression* childRef=operandRef->getChildExpression();
        if (childRef && !record(*childRef)) return FALSE;
    }
    path.remove(path.size()-1);
    return TRUE;
}

BOOLEAN CsgVersionStamp::capture(const CsgExpression& root)
{
    clear();
    complete=TRUE;
    if (!record(root)) { clear(); return FALSE; }
    path.clear();
    captured=TRUE;
    return TRUE;
}

BOOLEAN CsgVersionStamp::isCaptured() const { return captured; }
BOOLEAN CsgVersionStamp::isComplete() const { return captured && complete; }

BOOLEAN CsgVersionStamp::isCurrent() const
{ long int i;
    if (!isComplete()) return FALSE;
    for (i =0;i<expressions.size();++i) {
        long long version=0;
        if (!expressions.get(i)->queryStructureVersion(version) || version!=expressionVersions.get(i)) return FALSE;
    }
    for (i =0;i<operands.size();++i) {
        long long version=0;
        if (!operands.get(i)->queryModificationVersion(version) || version!=operandVersions.get(i)) return FALSE;
    }
    return TRUE;
}
