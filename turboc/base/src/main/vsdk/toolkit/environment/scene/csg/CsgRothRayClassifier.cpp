#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperandView.h"
#include "vsdk/toolkit/environment/scene/csg/CsgMembershipRule.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeafQuery.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayEventQuery.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayWorkspace.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeafBatch.h"

BOOLEAN CsgRothRayClassifier::evaluate(const CsgExpression& expression,
    const ArrayList<BOOLEAN>& states, long int& leafIndex)
{
    const CsgOperation::Value operation=expression.getOperation();
    BOOLEAN result=FALSE;
    for (long int i=0;i<expression.getOperandCount();++i) {
        /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
        /// here.
        const CsgOperandView* operandRef=expression.getOperand(i);
        /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function; never
        /// deleted here.
        const CsgExpression* childRef=operandRef->getChildExpression();
        // Every operand is visited so that the leaf order stays aligned.
        const BOOLEAN inside=childRef ? evaluate(*childRef,states,leafIndex) : states.get(leafIndex++);
        result=i==0 ? inside : CsgMembershipRule::combine(operation,result,inside);
    }
    return result;
}

BOOLEAN CsgRothRayClassifier::isInside(const CsgExpression& expression, const ArrayList<BOOLEAN>& states)
{
    long int leafIndex=0;
    return evaluate(expression,states,leafIndex);
}

RaySolidQueryStatus::Value CsgRothRayClassifier::classify(const CsgExpression& expression, const Ray& ray,
    const RayCrossingQuery& query, CsgRayClassification& result)
{
    CsgRayWorkspace workspace;
    return classify(expression,ray,query,workspace,result);
}

RaySolidQueryStatus::Value CsgRothRayClassifier::classify(const CsgExpression& expression, const Ray& ray,
    const RayCrossingQuery& query, CsgRayWorkspace& workspace, CsgRayClassification& result)
{
    result.clear();
    RaySolidQueryStatus::Value status=CsgRayLeafQuery::query(expression,ray,query,workspace,result.getLeaves());
    if (status==RaySolidQueryStatus::Supported)
        status=CsgRayEventQuery::validate(result.getLeaves(),workspace.getCursors());
    if (status==RaySolidQueryStatus::Supported) status=combine(expression,workspace,result);
    if (status==RaySolidQueryStatus::Supported && !result.getVersions().capture(expression))
        status=RaySolidQueryStatus::Indeterminate;
    if (status!=RaySolidQueryStatus::Supported) result.clear();
    return status;
}

// C++ port note: a lambda of `combine` in the cpp port
static BOOLEAN isInsideCompiled(const CsgExpression& expression, const CsgRayWorkspace& workspace,
    BOOLEAN compiled, const ArrayList<BOOLEAN>& leafStates)
{
    return compiled ? workspace.getMembership().isInside(leafStates) :
        CsgRothRayClassifier::isInside(expression,leafStates);
}

RaySolidQueryStatus::Value CsgRothRayClassifier::combine(const CsgExpression& expression,
    CsgRayWorkspace& workspace, CsgRayClassification& result)
{
    const CsgRayLeafBatch& leaves=result.getLeaves();
    ArrayList<BOOLEAN>& states=workspace.getStates();
    ArrayList<BOOLEAN>& previous=workspace.getPrevious();
    ArrayList<BOOLEAN>& trial=workspace.getTrial();
    // Read several times per boundary: as postfix code, unless it is too deep
    const BOOLEAN compiled=workspace.getMembership().compile(expression);
    states.clear(); previous.clear(); trial.clear();
    for (long int i=0;i<leaves.size();++i) {
        const BOOLEAN initial=leaves.get(i)->getClassification().getInsideSegments().get(0);
        if (!states.add(initial) || !previous.add(initial) || !trial.add(initial))
            return RaySolidQueryStatus::Indeterminate;
    }
    RaySolidClassification& solid=result.getSolid();
    BOOLEAN inside=isInsideCompiled(expression,workspace,compiled,states);
    if (!solid.getInsideSegments().add(inside)) return RaySolidQueryStatus::Indeterminate;
    double t=0;
    ArrayList<CsgRayEventReference>& group=workspace.getGroup();
    while (CsgRayEventQuery::nextGroup(leaves,workspace.getCursors(),t,group)) {
        for (long int i=0;i<states.size();++i) previous.set(i,states.get(i));
        for (long int k=0;k<group.size();++k)
            states.set(group.get(k).getLeafIndex(),
                leaves.get(group.get(k).getLeafIndex())->getClassification().getInsideSegments().get(group.get(k).getBoundaryIndex()+1));
        const BOOLEAN next=isInsideCompiled(expression,workspace,compiled,states);
        if (next==inside) continue;
        // Owners are the leaves whose transition in this group, applied alone
        // to the previous states, already yields the new membership. When no
        // single leaf suffices (e.g. coincident faces of an intersection), the
        // owners are all changed leaves oriented like the combined transition.
        if (!result.beginOwners()) return RaySolidQueryStatus::Indeterminate;
        long int ownerCount=0;
        long int source=0;
        for (int pass=0;pass<2 && ownerCount==0;++pass) {
            for (long int k=0;k<group.size();++k) {
                const long int leaf=group.get(k).getLeafIndex();
                if (k+1<group.size() && group.get(k+1).getLeafIndex()==leaf) continue;
                if (states.get(leaf)==previous.get(leaf)) continue;
                if (pass==0) {
                    for (long int i=0;i<previous.size();++i) trial.set(i,previous.get(i));
                    trial.set(leaf,states.get(leaf));
                    if (isInsideCompiled(expression,workspace,compiled,trial)!=next) continue;
                }
                else if ((states.get(leaf)!=leaves.get(leaf)->getPath().isReversed())!=next) continue;
                if (!result.addOwner(group.get(k))) return RaySolidQueryStatus::Indeterminate;
                if (ownerCount++==0) source=k;
            }
        }
        const CsgRayEventReference& reference=group.get(source);
        // Append an empty boundary and assign into it, so the slot's
        // provenance storage is reused instead of copied by value.
        if (!solid.getBoundaries().add(RayBoundary()) || !solid.getInsideSegments().add(next))
            return RaySolidQueryStatus::Indeterminate;
        solid.getBoundaries().get(solid.getBoundaries().size()-1)=
            leaves.get(reference.getLeafIndex())->getClassification().getBoundaries().get(reference.getBoundaryIndex());
        inside=next;
    }
    return RaySolidQueryStatus::Supported;
}
