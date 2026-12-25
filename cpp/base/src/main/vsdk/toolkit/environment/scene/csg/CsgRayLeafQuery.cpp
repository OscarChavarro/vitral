#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperandView.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeafBatch.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeafQuery.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayWorkspace.h"

RaySolidQueryStatus CsgRayLeafQuery::query(const CsgExpression& expression, const Ray& ray,
    const RayCrossingQuery& query, CsgRayLeafBatch& result)
{
    CsgRayWorkspace workspace;
    return CsgRayLeafQuery::query(expression,ray,query,workspace,result);
}

RaySolidQueryStatus CsgRayLeafQuery::query(const CsgExpression& expression, const Ray& ray,
    const RayCrossingQuery& query, CsgRayWorkspace& workspace, CsgRayLeafBatch& result)
{
    result.clear();
    const Vector3Dd& origin=ray.getOrigin();
    const Vector3Dd& direction=ray.getDirection();
    if (!java::Double::isFinite(origin.x()) || !java::Double::isFinite(origin.y()) ||
        !java::Double::isFinite(origin.z()) || !java::Double::isFinite(direction.x()) ||
        !java::Double::isFinite(direction.y()) || !java::Double::isFinite(direction.z()) ||
        (direction.x()==0 && direction.y()==0 && direction.z()==0) ||
        java::Double::isNaN(query.getMinT()) || java::Double::isNaN(query.getMaxT()) || query.getMinT()>=query.getMaxT() ||
        query.getMinimumChordSquared()!=0 || query.getMinimumExteriorApproach()!=java::Double::NEGATIVE_INFINITY)
        return RaySolidQueryStatus::InvalidInput;
    workspace.getPath().clear();
    const RaySolidQueryStatus status=collect(expression,ray,query,workspace.getPath(),result);
    if (status!=RaySolidQueryStatus::Supported) result.clear();
    return status;
}

RaySolidQueryStatus CsgRayLeafQuery::collect(const CsgExpression& expression, const Ray& ray,
    const RayCrossingQuery& query, java::ArrayList<const CsgExpression*>& path, CsgRayLeafBatch& result)
{
    if (path.contains(&expression)) return RaySolidQueryStatus::InvalidInput;
    const CsgOperation operation=expression.getOperation();
    const long int count=expression.getOperandCount();
    if (count<=0 || (operation!=CsgOperation::UNION && operation!=CsgOperation::INTERSECTION &&
        operation!=CsgOperation::DIFFERENCE)) return RaySolidQueryStatus::InvalidInput;
    if (!path.add(&expression)) return RaySolidQueryStatus::Indeterminate;
    for (long int i=0;i<count;++i) {
        /// BORROW: result of `CsgExpression::getOperand`; valid in this function; never deleted
        /// here.
        const CsgOperandView* operandRef=expression.getOperand(i);
        if (!operandRef) { path.remove(path.size()-1); return RaySolidQueryStatus::InvalidInput; }
        const long int first=result.size();
        /// BORROW: result of `CsgOperandView::getChildExpression`; valid in this function; never
        /// deleted here.
        const CsgExpression* childRef=operandRef->getChildExpression();
        Matrix4x4d forward,inverse;
        RaySolidQueryStatus status=RaySolidQueryStatus::Supported;
        if (childRef && (!operandRef->isStructuralTraversalSafe() || !childRef->isStructuralTraversalSafe())) status=RaySolidQueryStatus::Unsupported;
        else if (childRef) {
            const AffinePlacementStatus placement=operandRef->queryAffinePlacement(forward,inverse);
            if (placement==AffinePlacementStatus::Invalid) status=RaySolidQueryStatus::InvalidInput;
            else if (placement==AffinePlacementStatus::Unsupported) status=RaySolidQueryStatus::Unsupported;
            else if (placement!=AffinePlacementStatus::Valid) status=RaySolidQueryStatus::Indeterminate;
            else {
                const Vector3Dd origin=inverse.multiply(ray.getOrigin());
                const Vector3Dd direction=inverse.withoutTranslation().multiply(ray.getDirection());
                if (!java::Double::isFinite(origin.x()) || !java::Double::isFinite(origin.y()) ||
                    !java::Double::isFinite(origin.z()) || !java::Double::isFinite(direction.x()) ||
                    !java::Double::isFinite(direction.y()) || !java::Double::isFinite(direction.z()) ||
                    (direction.x()==0 && direction.y()==0 && direction.z()==0))
                    status=RaySolidQueryStatus::Indeterminate;
                else status=collect(*childRef,Ray::fromAffine(origin,direction,ray.getT()),query,path,result);
            }
        }
        else {
            /// BORROW: result of `CsgRayLeafBatch::acquire`; valid in this function; never deleted
            /// here.
            CsgRayLeaf* leafRef=result.acquire();
            if (!leafRef) status=RaySolidQueryStatus::Indeterminate;
            else status=operandRef->classifyRay(ray,query,leafRef->getClassification());
            if (status==RaySolidQueryStatus::Supported) {
                const RaySolidClassification& classification=leafRef->getClassification();
                if (classification.getInsideSegments().size()!=classification.getBoundaries().size()+1)
                    status=RaySolidQueryStatus::Indeterminate;
                for (long int k=0;status==RaySolidQueryStatus::Supported && k<classification.getBoundaries().size();++k) {
                    const double t=classification.getBoundaries().get(k).getT();
                    if (!classification.getBoundaries().get(k).getGeometry() || !java::Double::isFinite(t) ||
                        t<query.getMinT() || t>query.getMaxT() || (k>0 && t<classification.getBoundaries().get(k-1).getT()) ||
                        classification.getInsideSegments().get(k)==classification.getInsideSegments().get(k+1))
                        status=RaySolidQueryStatus::Indeterminate;
                }
            }
        }
        if (status!=RaySolidQueryStatus::Supported) { path.remove(path.size()-1); return status; }
        for (long int j=first;j<result.size();++j) {
            /// BORROW: result of `CsgRayLeafBatch::get`; valid in this function; never deleted
            /// here.
            CsgRayLeaf* leafRef=result.get(j);
            if (!leafRef->prependOperand(operandRef) || (childRef && !leafRef->appendPlacement(operandRef,forward,inverse))) {
                path.remove(path.size()-1); return RaySolidQueryStatus::Indeterminate;
            }
            if (operation==CsgOperation::DIFFERENCE && i>0) leafRef->reverseOrientation();
        }
    }
    path.remove(path.size()-1);
    return RaySolidQueryStatus::Supported;
}
