#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExpression.h"
#include "vsdk/toolkit/environment/scene/AffineToleranceMap.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointWitness.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointProof.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointAttribution.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointCandidate.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperandView.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"

GeometryContainment::Value CsgPointClassification::classify(const CsgExpression& expression,
    const Vector3Dd& point, double tolerance)
{
    CsgPointWitness ignored;
    return classifyWithWitness(expression,point,tolerance,ignored);
}

GeometryContainment::Value CsgPointClassification::classifyWithWitness(const CsgExpression& expression,
    const Vector3Dd& point, double tolerance, CsgPointWitness& witness)
{
    witness.clear();
    if (!Double::isFinite(point.x()) || !Double::isFinite(point.y()) ||
        !Double::isFinite(point.z()) || !Double::isFinite(tolerance) || tolerance < 0)
        return GeometryContainment::InvalidInput;
    ArrayList<const CsgExpression*> path;
    return classifyExpression(expression, point, tolerance, path, &witness, NULL, NULL);
}

GeometryContainment::Value CsgPointClassification::classifyWithProof(const CsgExpression& expression,
    const Vector3Dd& point, double tolerance, CsgPointProof& proof)
{
    proof.clear();
    if (!Double::isFinite(point.x()) || !Double::isFinite(point.y()) ||
        !Double::isFinite(point.z()) || !Double::isFinite(tolerance) || tolerance<0)
        return GeometryContainment::InvalidInput;
    ArrayList<const CsgExpression*> path;
    const GeometryContainment::Value result=classifyExpression(expression,point,tolerance,path,NULL,&proof,NULL);
    if (proof.isAvailable() && !proof.getVersions().capture(expression)) proof.clear();
    return result;
}

GeometryContainment::Value CsgPointClassification::classifyWithAttribution(const CsgExpression& expression,
    const Vector3Dd& point, double tolerance, CsgPointAttribution& attribution)
{
    attribution.clear();
    if (!Double::isFinite(point.x()) || !Double::isFinite(point.y()) ||
        !Double::isFinite(point.z()) || !Double::isFinite(tolerance) || tolerance<0)
        return GeometryContainment::InvalidInput;
    ArrayList<const CsgExpression*> path;
    const GeometryContainment::Value result=classifyExpression(expression,point,tolerance,path,NULL,NULL,&attribution);
    if (attribution.isComplete() && !attribution.getVersions().capture(expression)) attribution.clear();
    return result;
}

GeometryContainment::Value CsgPointClassification::classifyExpression(const CsgExpression& expression,
    const Vector3Dd& point, double tolerance, ArrayList<const CsgExpression*>& path,
    CsgPointWitness* witnessRef, CsgPointProof* proofRef, CsgPointAttribution* attributionRef)
{ long int i;
    if (path.contains(&expression)) return GeometryContainment::InvalidInput;
    const long int count = expression.getOperandCount();
    const CsgOperation::Value operation = expression.getOperation();
    if (count <= 0 || (operation != CsgOperation::UNION && operation != CsgOperation::INTERSECTION &&
        operation != CsgOperation::DIFFERENCE)) return GeometryContainment::InvalidInput;
    if (!path.add(&expression)) return GeometryContainment::Indeterminate;
    BOOLEAN hasInside = FALSE, hasOutside = FALSE;
    long int boundaryCount = 0;
    BOOLEAN hasUnsupported = FALSE, hasIndeterminate = FALSE, hasInvalid = FALSE;
    GeometryContainment::Value first = GeometryContainment::Indeterminate;
    CsgPointWitness firstWitness, decisiveWitness, boundaryWitness;
    CsgPointProof firstProof, decisiveProof, allProof, selfProof;
    CsgPointAttribution firstAttribution, boundaryAttribution;
    allProof.begin(); boundaryAttribution.begin();
    ArrayList<GeometryContainment::Value> priorResults;
    BOOLEAN subtractsSelf=FALSE, hasConflict=FALSE;
    ArrayList<CsgPointCandidate> candidates;
    for (i = 0; i < count; ++i) {
        /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
        /// here.
        const CsgOperandView* operandRef = expression.getOperand(i);
        GeometryContainment::Value result = GeometryContainment::InvalidInput;
        CsgPointWitness candidate;
        CsgPointProof candidateProof;
        CsgPointAttribution candidateAttribution;
        if (operandRef) {
            /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function;
            /// never deleted here.
            const CsgExpression* childRef = operandRef->getChildExpression();
            if (childRef && (!operandRef->isStructuralTraversalSafe() || !childRef->isStructuralTraversalSafe())) {
                result=GeometryContainment::Unsupported;
            }
            else if (childRef) {
                Matrix4x4d forward, inverse;
                const AffinePlacementStatus::Value placement = operandRef->queryAffinePlacement(forward, inverse);
                if (placement == AffinePlacementStatus::Invalid) result = GeometryContainment::InvalidInput;
                else if (placement == AffinePlacementStatus::Unsupported) result = GeometryContainment::Unsupported;
                else if (placement != AffinePlacementStatus::Valid) result = GeometryContainment::Indeterminate;
                else {
                    BOOLEAN identity = TRUE;
                    for (int row = 0; row < 4; ++row) for (int column = 0; column < 4; ++column)
                        if (forward.get(row,column) != (row == column ? 1.0 : 0.0)) identity = FALSE;
                    if (identity) result=classifyExpression(*childRef,point,tolerance,path,&candidate,&candidateProof,&candidateAttribution);
                    else {
                        Vector3Dd childPoint;
                        double childTolerance=0, childInnerTolerance=-1;
                        const AffinePlacementStatus::Value mapped=AffineToleranceMap::map(
                            forward,point,tolerance,childPoint,childTolerance,&childInnerTolerance);
                        if (mapped==AffinePlacementStatus::Invalid) result=GeometryContainment::InvalidInput;
                        else if (mapped==AffinePlacementStatus::Unsupported) result=GeometryContainment::Unsupported;
                        else if (mapped!=AffinePlacementStatus::Valid) result=GeometryContainment::Indeterminate;
                        else {
                            result=classifyExpression(*childRef,childPoint,childTolerance,path,&candidate,&candidateProof,&candidateAttribution);
                            // An outer-ball boundary is insufficient. A boundary
                            // within the certified inner ball is also within the
                            // original parent-space tolerance ball.
                            if (result==GeometryContainment::Boundary || result==GeometryContainment::Indeterminate) {
                                candidate.clear();
                                candidateProof.clear();
                                candidateAttribution.clear();
                                if (childInnerTolerance>0) {
                                    CsgPointWitness innerWitness;
                                    CsgPointProof innerProof;
                                    CsgPointAttribution innerAttribution;
                                    const GeometryContainment::Value inner=classifyExpression(*childRef,childPoint,
                                        childInnerTolerance,path,&innerWitness,&innerProof,&innerAttribution);
                                    if (inner==GeometryContainment::Boundary) {
                                        result=inner;
                                        candidate=innerWitness;
                                        candidateProof=innerProof;
                                        candidateAttribution=innerAttribution;
                                    }
                                    else if (inner==GeometryContainment::InvalidInput ||
                                        inner==GeometryContainment::Unsupported) result=inner;
                                    else result=GeometryContainment::Indeterminate;
                                }
                                else result=GeometryContainment::Indeterminate;
                            }
                        }
                    }
                }
            }
            else {
                // Conservative culling: a solid whose certified bounds miss the
                // tolerance ball is outside; uncertain bounds never cull.
                GeometryBounds bounds;
                operandRef->getSolidBounds(bounds);
                result = bounds.excludesBall(point,tolerance) ? GeometryContainment::Outside :
                    operandRef->classifyPointCertified(point,tolerance);
                if (result==GeometryContainment::Inside || result==GeometryContainment::Outside ||
                    result==GeometryContainment::Boundary) {
                    if (candidate.prepend(operandRef)) {
                        candidateProof.begin();
                        candidateProof.add(CsgPointEvidence(candidate,result,point,tolerance));
                        if (result==GeometryContainment::Boundary) {
                            candidateAttribution.begin(); candidateAttribution.add(candidate);
                        }
                    }
                }
            }
            if (childRef && candidate.isAvailable() && !candidate.prepend(operandRef)) candidate.clear();
            if (childRef && candidateProof.isAvailable() && !candidateProof.prepend(operandRef)) candidateProof.clear();
            if (childRef && candidateAttribution.isComplete() && !candidateAttribution.prepend(operandRef)) candidateAttribution.clear();
        }
        if (result != GeometryContainment::Inside && result != GeometryContainment::Outside &&
            result != GeometryContainment::Boundary && result != GeometryContainment::Unsupported &&
            result != GeometryContainment::Indeterminate && result != GeometryContainment::InvalidInput)
            result = GeometryContainment::InvalidInput;
        if (result!=GeometryContainment::Inside && result!=GeometryContainment::Outside &&
            result!=GeometryContainment::Boundary) { candidate.clear(); candidateProof.clear(); candidateAttribution.clear(); }
        CsgPointCandidate stored;
        stored.setResult(result); stored.setWitness(candidate); stored.setProof(candidateProof); stored.setAttribution(candidateAttribution);
        if (!candidates.add(stored)) { path.remove(path.size()-1); return GeometryContainment::Indeterminate; }
    }
    // A certified sibling can supply a classification for an equivalent view.
    // A composite recipient does not inherit leaf attribution: its owner paths
    // must be independently resolved. Invalid or opaque views are never used.
    for (i =0;i<count;++i) {
        CsgPointCandidate& target=candidates.get(i);
        /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
        /// here.
        const CsgOperandView* destinationRef=expression.getOperand(i);
        if ((target.getResult()!=GeometryContainment::Unsupported && target.getResult()!=GeometryContainment::Indeterminate) || !destinationRef) continue;
        /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function; never
        /// deleted here.
        const CsgExpression* destinationChildRef=destinationRef->getChildExpression();
        if (destinationChildRef ? (!destinationRef->isStructuralTraversalSafe() || !destinationChildRef->isStructuralTraversalSafe()) : !destinationRef->getGeometry()) continue;
        for (long int j=0;j<count;++j) {
            /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
            /// here.
            const CsgOperandView* sourceRef=expression.getOperand(j);
            const CsgPointCandidate& known=candidates.get(j);
            if (i==j || !sourceRef || (known.getResult()!=GeometryContainment::Inside && known.getResult()!=GeometryContainment::Outside &&
                 known.getResult()!=GeometryContainment::Boundary) || !known.getProof().isAvailable() ||
                !destinationRef->isSameSolid(*sourceRef) || !sourceRef->isSameSolid(*destinationRef)) continue;
            /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function;
            /// never deleted here.
            const CsgExpression* sourceChildRef=sourceRef->getChildExpression();
            if (sourceChildRef ? (!sourceRef->isStructuralTraversalSafe() || !sourceChildRef->isStructuralTraversalSafe()) : !sourceRef->getGeometry()) continue;
            CsgPointWitness sourceView,recipient;
            if (!sourceView.prepend(sourceRef) || !recipient.prepend(destinationRef)) break;
            target.setProof(known.getProof());
            if (!target.getProof().add(CsgPointEvidence(sourceView,recipient,point,tolerance))) { target.getProof().clear(); break; }
            target.setResult(known.getResult());
            if (!destinationChildRef) {
                target.setWitness(recipient);
                if (target.getResult()==GeometryContainment::Boundary) {
                    target.getAttribution().begin(); target.getAttribution().add(recipient);
                }
            }
            break;
        }
    }
    for (i =0;i<count;++i) {
        /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
        /// here.
        const CsgOperandView* operandRef=expression.getOperand(i);
        GeometryContainment::Value result=candidates.get(i).getResult();
        CsgPointWitness candidate=candidates.get(i).getWitness();
        CsgPointProof candidateProof=candidates.get(i).getProof();
        CsgPointAttribution candidateAttribution=candidates.get(i).getAttribution();
        if (i == 0) { first = result; firstWitness=candidate; firstProof=candidateProof; firstAttribution=candidateAttribution; }
        BOOLEAN samePriorBoundary=FALSE, matchesFirst=FALSE;
        for (long int j=0;j<i;++j) {
            /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
            /// here.
            const CsgOperandView* earlierRef=expression.getOperand(j);
            if (operandRef && earlierRef && operandRef->isSameSolid(*earlierRef) && earlierRef->isSameSolid(*operandRef)) {
                if (priorResults.get(j)!=result) hasConflict=TRUE;
                if (result==GeometryContainment::Boundary && priorResults.get(j)==result) samePriorBoundary=TRUE;
                if (operation==CsgOperation::DIFFERENCE && j==0 && priorResults.get(j)==result &&
                    (result==GeometryContainment::Inside || result==GeometryContainment::Outside ||
                     result==GeometryContainment::Boundary)) { subtractsSelf=TRUE; matchesFirst=TRUE; }
            }
        }
        if (!priorResults.add(result)) { path.remove(path.size()-1); return GeometryContainment::Indeterminate; }
        if (operation == CsgOperation::DIFFERENCE && i > 0) {
            if (result == GeometryContainment::Inside) result = GeometryContainment::Outside;
            else if (result == GeometryContainment::Outside) result = GeometryContainment::Inside;
            candidate.reverseOrientation();
            candidateProof.reverseOrientation();
            candidateAttribution.reverseOrientation();
        }
        if (matchesFirst && firstProof.isAvailable() && candidateProof.isAvailable() && !selfProof.isAvailable()) {
            selfProof=firstProof;
            if (!selfProof.append(candidateProof)) selfProof.clear();
        }
        if (!decisiveProof.isAvailable() && candidateProof.isAvailable() &&
            ((operation==CsgOperation::UNION && result==GeometryContainment::Inside) ||
             (operation!=CsgOperation::UNION && result==GeometryContainment::Outside)))
            decisiveProof=candidateProof;
        if (!allProof.append(candidateProof)) allProof.clear();
        if (!decisiveWitness.isAvailable() && candidate.isAvailable() &&
            ((operation==CsgOperation::UNION && result==GeometryContainment::Inside) ||
             (operation!=CsgOperation::UNION && result==GeometryContainment::Outside)))
            decisiveWitness=candidate;
        hasInside |= result == GeometryContainment::Inside;
        hasOutside |= result == GeometryContainment::Outside;
        if (result == GeometryContainment::Boundary && !boundaryAttribution.append(candidateAttribution))
            boundaryAttribution.clear();
        if (result == GeometryContainment::Boundary && !samePriorBoundary) {
            ++boundaryCount;
            if (boundaryCount==1) boundaryWitness=candidate;
        }
        else if (result == GeometryContainment::Boundary && boundaryCount==1 &&
            !boundaryWitness.isAvailable() && candidate.isAvailable()) boundaryWitness=candidate;
        hasUnsupported |= result == GeometryContainment::Unsupported;
        hasIndeterminate |= result == GeometryContainment::Indeterminate;
        hasInvalid |= result == GeometryContainment::InvalidInput;
    }
    path.remove(path.size()-1);
    if (hasInvalid) return GeometryContainment::InvalidInput;
    if (hasConflict) return GeometryContainment::Indeterminate;
    if (subtractsSelf) { if (proofRef && selfProof.isAvailable()) *proofRef=selfProof; return GeometryContainment::Outside; }
    if (count == 1) {
        if (witnessRef) *witnessRef=firstWitness;
        if (proofRef) *proofRef=firstProof;
        if (attributionRef && first==GeometryContainment::Boundary) *attributionRef=firstAttribution;
        return first;
    }
    // A definite result requires a full tolerance ball in or out of the solid.
    // A boundary of one operand need not be a boundary of the composition.
    if (operation == CsgOperation::UNION && hasInside) {
        if (witnessRef) *witnessRef=decisiveWitness;
        if (proofRef) *proofRef=decisiveProof;
        return GeometryContainment::Inside;
    }
    if (operation != CsgOperation::UNION && hasOutside) {
        if (witnessRef) *witnessRef=decisiveWitness;
        if (proofRef) *proofRef=decisiveProof;
        return GeometryContainment::Outside;
    }
    if (hasUnsupported) return GeometryContainment::Unsupported;
    if (hasIndeterminate) return GeometryContainment::Indeterminate;
    // With exactly one boundary and every other operand certified on the
    // non-interfering side throughout the tolerance ball, that operand's
    // boundary is exposed in the composite. Multiple boundaries can coincide
    // or hide one another, so their combination remains indeterminate.
    if (boundaryCount==1) {
        if (witnessRef) *witnessRef=boundaryWitness;
        if (proofRef) *proofRef=allProof;
        if (attributionRef) *attributionRef=boundaryAttribution;
        return GeometryContainment::Boundary;
    }
    if (boundaryCount>1) return GeometryContainment::Indeterminate;
    if (proofRef) *proofRef=allProof;
    return operation == CsgOperation::UNION ? GeometryContainment::Outside : GeometryContainment::Inside;
}

GeometryContainment::Value CsgPointClassification::classifyContainment(const CsgExpression& expression,
    const Vector3Dd& point, double tolerance, CsgPointWorkspace& workspace)
{
    if (!Double::isFinite(point.x()) || !Double::isFinite(point.y()) ||
        !Double::isFinite(point.z()) || !Double::isFinite(tolerance) || tolerance<0)
        return GeometryContainment::InvalidInput;
    workspace.getPath().clear();
    workspace.getResults().clear();
    return containmentOfExpression(expression,point,tolerance,workspace);
}

GeometryContainment::Value CsgPointClassification::classifyOperandContainment(const CsgOperandView& operand,
    const Vector3Dd& point, double tolerance, CsgPointWorkspace& workspace)
{
    if (!Double::isFinite(point.x()) || !Double::isFinite(point.y()) ||
        !Double::isFinite(point.z()) || !Double::isFinite(tolerance) || tolerance<0)
        return GeometryContainment::InvalidInput;
    workspace.getPath().clear();
    workspace.getResults().clear();
    return containmentOfOperand(&operand,point,tolerance,workspace);
}

void CsgPointClassification::truncate(CsgPointWorkspace& workspace, long int resultCount)
{
    while (workspace.getResults().size()>resultCount) workspace.getResults().remove(workspace.getResults().size()-1);
}

// Mirrors the operand step of classifyExpression.
GeometryContainment::Value CsgPointClassification::containmentOfOperand(const CsgOperandView* operandRef,
    const Vector3Dd& point, double tolerance, CsgPointWorkspace& workspace)
{
    if (!operandRef) return GeometryContainment::InvalidInput;
    GeometryContainment::Value result=GeometryContainment::InvalidInput;
    /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function; never
    /// deleted here.
    const CsgExpression* childRef=operandRef->getChildExpression();
    if (childRef && (!operandRef->isStructuralTraversalSafe() || !childRef->isStructuralTraversalSafe()))
        result=GeometryContainment::Unsupported;
    else if (childRef) {
        Matrix4x4d forward, inverse;
        const AffinePlacementStatus::Value placement=operandRef->queryAffinePlacement(forward,inverse);
        if (placement==AffinePlacementStatus::Invalid) result=GeometryContainment::InvalidInput;
        else if (placement==AffinePlacementStatus::Unsupported) result=GeometryContainment::Unsupported;
        else if (placement!=AffinePlacementStatus::Valid) result=GeometryContainment::Indeterminate;
        else {
            BOOLEAN identity=TRUE;
            for (int row=0;row<4;++row) for (int column=0;column<4;++column)
                if (forward.get(row,column)!=(row==column ? 1.0 : 0.0)) identity=FALSE;
            if (identity) result=containmentOfExpression(*childRef,point,tolerance,workspace);
            else {
                Vector3Dd childPoint;
                double childTolerance=0, childInnerTolerance=-1;
                const AffinePlacementStatus::Value mapped=AffineToleranceMap::map(
                    forward,point,tolerance,childPoint,childTolerance,&childInnerTolerance);
                if (mapped==AffinePlacementStatus::Invalid) result=GeometryContainment::InvalidInput;
                else if (mapped==AffinePlacementStatus::Unsupported) result=GeometryContainment::Unsupported;
                else if (mapped!=AffinePlacementStatus::Valid) result=GeometryContainment::Indeterminate;
                else {
                    result=containmentOfExpression(*childRef,childPoint,childTolerance,workspace);
                    // Only a boundary within the certified inner ball is a
                    // boundary within the parent-space tolerance ball.
                    if (result==GeometryContainment::Boundary || result==GeometryContainment::Indeterminate) {
                        if (childInnerTolerance>0) {
                            const GeometryContainment::Value inner=containmentOfExpression(*childRef,childPoint,
                                childInnerTolerance,workspace);
                            if (inner==GeometryContainment::Boundary || inner==GeometryContainment::InvalidInput ||
                                inner==GeometryContainment::Unsupported) result=inner;
                            else result=GeometryContainment::Indeterminate;
                        }
                        else result=GeometryContainment::Indeterminate;
                    }
                }
            }
        }
    }
    else {
        GeometryBounds bounds;
        operandRef->getSolidBounds(bounds);
        result=bounds.excludesBall(point,tolerance) ? GeometryContainment::Outside :
            operandRef->classifyPointCertified(point,tolerance);
    }
    if (result!=GeometryContainment::Inside && result!=GeometryContainment::Outside &&
        result!=GeometryContainment::Boundary && result!=GeometryContainment::Unsupported &&
        result!=GeometryContainment::Indeterminate && result!=GeometryContainment::InvalidInput)
        result=GeometryContainment::InvalidInput;
    return result;
}

// Mirrors classifyExpression; a definite operand result is the condition under
// which classifyExpression has a proof for it.
GeometryContainment::Value CsgPointClassification::containmentOfExpression(const CsgExpression& expression,
    const Vector3Dd& point, double tolerance, CsgPointWorkspace& workspace)
{ long int i;
    if (workspace.getPath().contains(&expression)) return GeometryContainment::InvalidInput;
    const long int count=expression.getOperandCount();
    const CsgOperation::Value operation=expression.getOperation();
    if (count<=0 || (operation!=CsgOperation::UNION && operation!=CsgOperation::INTERSECTION &&
        operation!=CsgOperation::DIFFERENCE)) return GeometryContainment::InvalidInput;
    if (!workspace.getPath().add(&expression)) return GeometryContainment::Indeterminate;
    const long int base=workspace.getResults().size();
    for (i =0;i<count;++i) {
        const GeometryContainment::Value result=containmentOfOperand(expression.getOperand(i),point,tolerance,workspace);
        if (!workspace.getResults().add(result)) {
            truncate(workspace,base);
            workspace.getPath().remove(workspace.getPath().size()-1);
            return GeometryContainment::Indeterminate;
        }
    }
    ArrayList<GeometryContainment::Value>& results=workspace.getResults();
    for (i =0;i<count;++i) {
        const GeometryContainment::Value target=results.get(base+i);
        /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
        /// here.
        const CsgOperandView* destinationRef=expression.getOperand(i);
        if ((target!=GeometryContainment::Unsupported && target!=GeometryContainment::Indeterminate) || !destinationRef) continue;
        /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function; never
        /// deleted here.
        const CsgExpression* destinationChildRef=destinationRef->getChildExpression();
        if (destinationChildRef ? (!destinationRef->isStructuralTraversalSafe() || !destinationChildRef->isStructuralTraversalSafe()) : !destinationRef->getGeometry()) continue;
        for (long int j=0;j<count;++j) {
            /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
            /// here.
            const CsgOperandView* sourceRef=expression.getOperand(j);
            const GeometryContainment::Value known=results.get(base+j);
            if (i==j || !sourceRef || (known!=GeometryContainment::Inside && known!=GeometryContainment::Outside &&
                 known!=GeometryContainment::Boundary) ||
                !destinationRef->isSameSolid(*sourceRef) || !sourceRef->isSameSolid(*destinationRef)) continue;
            /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function;
            /// never deleted here.
            const CsgExpression* sourceChildRef=sourceRef->getChildExpression();
            if (sourceChildRef ? (!sourceRef->isStructuralTraversalSafe() || !sourceChildRef->isStructuralTraversalSafe()) : !sourceRef->getGeometry()) continue;
            results.get(base+i)=known;
            break;
        }
    }
    BOOLEAN hasInside=FALSE, hasOutside=FALSE, hasUnsupported=FALSE, hasIndeterminate=FALSE, hasInvalid=FALSE;
    BOOLEAN subtractsSelf=FALSE, hasConflict=FALSE;
    long int boundaryCount=0;
    const GeometryContainment::Value first=results.get(base);
    for (i =0;i<count;++i) {
        /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
        /// here.
        const CsgOperandView* operandRef=expression.getOperand(i);
        GeometryContainment::Value result=results.get(base+i);
        BOOLEAN samePriorBoundary=FALSE;
        for (long int j=0;j<i;++j) {
            /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
            /// here.
            const CsgOperandView* earlierRef=expression.getOperand(j);
            const GeometryContainment::Value prior=results.get(base+j);
            if (operandRef && earlierRef && operandRef->isSameSolid(*earlierRef) && earlierRef->isSameSolid(*operandRef)) {
                if (prior!=result) hasConflict=TRUE;
                if (result==GeometryContainment::Boundary && prior==result) samePriorBoundary=TRUE;
                if (operation==CsgOperation::DIFFERENCE && j==0 && prior==result &&
                    (result==GeometryContainment::Inside || result==GeometryContainment::Outside ||
                     result==GeometryContainment::Boundary)) subtractsSelf=TRUE;
            }
        }
        if (operation==CsgOperation::DIFFERENCE && i>0) {
            if (result==GeometryContainment::Inside) result=GeometryContainment::Outside;
            else if (result==GeometryContainment::Outside) result=GeometryContainment::Inside;
        }
        hasInside |= result==GeometryContainment::Inside;
        hasOutside |= result==GeometryContainment::Outside;
        if (result==GeometryContainment::Boundary && !samePriorBoundary) ++boundaryCount;
        hasUnsupported |= result==GeometryContainment::Unsupported;
        hasIndeterminate |= result==GeometryContainment::Indeterminate;
        hasInvalid |= result==GeometryContainment::InvalidInput;
    }
    truncate(workspace,base);
    workspace.getPath().remove(workspace.getPath().size()-1);
    if (hasInvalid) return GeometryContainment::InvalidInput;
    if (hasConflict) return GeometryContainment::Indeterminate;
    if (subtractsSelf) return GeometryContainment::Outside;
    if (count==1) return first;
    if (operation==CsgOperation::UNION && hasInside) return GeometryContainment::Inside;
    if (operation!=CsgOperation::UNION && hasOutside) return GeometryContainment::Outside;
    if (hasUnsupported) return GeometryContainment::Unsupported;
    if (hasIndeterminate) return GeometryContainment::Indeterminate;
    if (boundaryCount==1) return GeometryContainment::Boundary;
    if (boundaryCount>1) return GeometryContainment::Indeterminate;
    return operation==CsgOperation::UNION ? GeometryContainment::Outside : GeometryContainment::Inside;
}
