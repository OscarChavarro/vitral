#include <typeinfo>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperandView.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExpressionEquivalence.h"
bool CsgExpressionEquivalence::same(const CsgOperandView& a, const CsgOperandView& b)
{
    java::ArrayList<const CsgExpression*> pathA,pathB;
    return sameView(a,b,pathA,pathB);
}
bool CsgExpressionEquivalence::sameView(const CsgOperandView& a, const CsgOperandView& b,
    java::ArrayList<const CsgExpression*>& pathA, java::ArrayList<const CsgExpression*>& pathB)
{
    /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function; never
    /// deleted here.
    const CsgExpression* childARef=a.getChildExpression();
    /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function; never
    /// deleted here.
    const CsgExpression* childBRef=b.getChildExpression();
    if (!childARef || !childBRef) return !childARef && !childBRef && a.isSameSolid(b) && b.isSameSolid(a);
    // Arbitrary application views may add inversion, clipping or other
    // semantics not represented by their child and placement. Only the known
    // shared structural views can be compared by unpacking their children.
    const bool structuralA=typeid(a)==typeid(CsgTree) || typeid(a)==typeid(CsgPlacedExpression);
    const bool structuralB=typeid(b)==typeid(CsgTree) || typeid(b)==typeid(CsgPlacedExpression);
    if (!structuralA || !structuralB) return false;
    Matrix4x4d forwardA,inverseA,forwardB,inverseB;
    if (a.queryAffinePlacement(forwardA,inverseA)!=AffinePlacementStatus::Valid ||
        b.queryAffinePlacement(forwardB,inverseB)!=AffinePlacementStatus::Valid) return false;
    for (int i=0;i<4;++i) for (int j=0;j<4;++j)
        if (forwardA.get(i,j)!=forwardB.get(i,j)) return false;
    return sameExpression(*childARef,*childBRef,pathA,pathB);
}
bool CsgExpressionEquivalence::collectOperand(const CsgOperandView& view, CsgOperation operation,
    java::ArrayList<const CsgExpression*>& path, java::ArrayList<const CsgOperandView*>& output)
{
    /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function; never
    /// deleted here.
    const CsgExpression* childRef=view.getChildExpression();
    const bool knownView=typeid(view)==typeid(CsgTree) || typeid(view)==typeid(CsgPlacedExpression);
    if (!childRef || !knownView || typeid(*childRef)!=typeid(CsgTree) || childRef->getOperation()!=operation)
        return output.add(&view);
    Matrix4x4d forward,inverse;
    if (view.queryAffinePlacement(forward,inverse)!=AffinePlacementStatus::Valid) return false;
    bool identity=true;
    for (int i=0;i<4;++i) for (int j=0;j<4;++j)
        if (forward.get(i,j)!=(i==j ? 1.0 : 0.0)) identity=false;
    if (!identity) return output.add(&view);
    if (path.contains(childRef) || childRef->getOperandCount()<=0 || !path.add(childRef)) return false;
    bool valid=true;
    for (long int i=0;i<childRef->getOperandCount() && valid;++i) {
        /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
        /// here.
        const CsgOperandView* itemRef=childRef->getOperand(i);
        valid=itemRef && collectOperand(*itemRef,operation,path,output);
    }
    path.remove(path.size()-1);
    return valid;
}
bool CsgExpressionEquivalence::sameSets(const java::ArrayList<const CsgOperandView*>& a,
    const java::ArrayList<const CsgOperandView*>& b,
    java::ArrayList<const CsgExpression*>& pathA, java::ArrayList<const CsgExpression*>& pathB)
{
    // Union and intersection are idempotent as solid-set operations. Check
    // both directions without consuming matches so duplicates are harmless.
    for (int direction=0;direction<2;++direction) {
        const java::ArrayList<const CsgOperandView*>& from=direction==0 ? a : b;
        const java::ArrayList<const CsgOperandView*>& to=direction==0 ? b : a;
        for (long int i=0;i<from.size();++i) {
            bool found=false;
            for (long int j=0;j<to.size() && !found;++j)
                found=direction==0 ? sameView(*from.get(i),*to.get(j),pathA,pathB) :
                    sameView(*to.get(j),*from.get(i),pathA,pathB);
            if (!found) return false;
        }
    }
    return true;
}
bool CsgExpressionEquivalence::sameExpression(const CsgExpression& a, const CsgExpression& b,
    java::ArrayList<const CsgExpression*>& pathA, java::ArrayList<const CsgExpression*>& pathB)
{
    if (pathA.contains(&a) || pathB.contains(&b)) return false;
    if (typeid(a)!=typeid(CsgTree) || typeid(b)!=typeid(CsgTree)) return false;
    const CsgOperation op=a.getOperation();
    if (a.getOperandCount()<=0 || b.getOperandCount()<=0 || op!=b.getOperation() ||
        (op!=CsgOperation::UNION && op!=CsgOperation::INTERSECTION && op!=CsgOperation::DIFFERENCE)) return false;
    if (!pathA.add(&a)) return false;
    if (!pathB.add(&b)) { pathA.remove(pathA.size()-1); return false; }
    bool equal=true;
    long int start=0;
    if (op==CsgOperation::DIFFERENCE) {
        /// BORROW: `firstARef`, `firstBRef`: result of `CsgExpression::getOperand`; valid in this
        /// function; never deleted here.
        const CsgOperandView* firstARef=a.getOperand(0); const CsgOperandView* firstBRef=b.getOperand(0);
        equal=firstARef && firstBRef && sameView(*firstARef,*firstBRef,pathA,pathB);
        start=1;
    }
    java::ArrayList<const CsgOperandView*> itemsA,itemsB;
    const CsgOperation associative=op==CsgOperation::DIFFERENCE ? CsgOperation::UNION : op;
    for (long int i=start;equal && i<a.getOperandCount();++i) {
        /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
        /// here.
        const CsgOperandView* itemRef=a.getOperand(i);
        equal=itemRef && collectOperand(*itemRef,associative,pathA,itemsA);
    }
    for (long int i=start;equal && i<b.getOperandCount();++i) {
        /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
        /// here.
        const CsgOperandView* itemRef=b.getOperand(i);
        equal=itemRef && collectOperand(*itemRef,associative,pathB,itemsB);
    }
    if (equal) equal=sameSets(itemsA,itemsB,pathA,pathB);
    pathA.remove(pathA.size()-1); pathB.remove(pathB.size()-1);
    return equal;
}
