package vsdk.toolkit.environment.scene.csg;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;

/**
Collects typed leaf intervals, preserving ties; it does not combine them into
a CSG solid. Failure clears the output and never exposes partial leaves.
*/
public class CsgRayLeafQuery {
    private static RaySolidQueryStatus collect(CsgExpression expression, Ray ray, RayCrossingQuery query, ArrayList<CsgExpression> path, CsgRayLeafBatch result) {
    if (path.contains(expression)) return RaySolidQueryStatus.InvalidInput;
    final CsgOperation operation=expression.getOperation();
    final long count=expression.getOperandCount();
    if (count<=0 || (operation!=CsgOperation.UNION && operation!=CsgOperation.INTERSECTION &&
        operation!=CsgOperation.DIFFERENCE)) return RaySolidQueryStatus.InvalidInput;
    if (!path.add(expression)) return RaySolidQueryStatus.Indeterminate;
    for (long i=0;i<count;++i) {
        /// BORROW: result of `CsgExpression.getOperand`; valid in this method.
        final CsgOperandView operandRef =expression.getOperand(i);
        if (operandRef == null) { path.remove(path.size()-1); return RaySolidQueryStatus.InvalidInput; }
        final long first=result.size();
        /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this method.
        final CsgExpression childRef =operandRef.getChildExpression();
        Matrix4x4d[] forward = {null};
        Matrix4x4d[] inverse = {null};
        RaySolidQueryStatus status=RaySolidQueryStatus.Supported;
        if (childRef != null && (!operandRef.isStructuralTraversalSafe() || !childRef.isStructuralTraversalSafe())) status=RaySolidQueryStatus.Unsupported;
        else if (childRef != null ) {
            final AffinePlacementStatus placement=operandRef.queryAffinePlacement(forward,inverse);
            if (placement==AffinePlacementStatus.Invalid) status=RaySolidQueryStatus.InvalidInput;
            else if (placement==AffinePlacementStatus.Unsupported) status=RaySolidQueryStatus.Unsupported;
            else if (placement!=AffinePlacementStatus.Valid) status=RaySolidQueryStatus.Indeterminate;
            else {
                final Vector3Dd origin=inverse[0].multiply(ray.getOrigin());
                final Vector3Dd direction=inverse[0].withoutTranslation().multiply(ray.getDirection());
                if (!Double.isFinite(origin.x()) || !Double.isFinite(origin.y()) ||
                    !Double.isFinite(origin.z()) || !Double.isFinite(direction.x()) ||
                    !Double.isFinite(direction.y()) || !Double.isFinite(direction.z()) ||
                    (direction.x()==0 && direction.y()==0 && direction.z()==0))
                    status=RaySolidQueryStatus.Indeterminate;
                else status=collect(childRef,Ray.fromAffine(origin,direction,ray.getT()),query,path,result);
            }
        }
        else {
            /// BORROW: result of `CsgRayLeafBatch.acquire`; valid in this method.
            CsgRayLeaf leafRef =result.acquire();
            if (leafRef == null) status=RaySolidQueryStatus.Indeterminate;
            else status=operandRef.classifyRay(ray,query,leafRef.getClassification());
            if (status==RaySolidQueryStatus.Supported) {
                final RaySolidClassification classification =leafRef.getClassification();
                if (classification.getInsideSegments().size()!=classification.getBoundaries().size()+1)
                    status=RaySolidQueryStatus.Indeterminate;
                for (long k=0;status==RaySolidQueryStatus.Supported && k<classification.getBoundaries().size();++k) {
                    final double t=classification.getBoundaries().get((int)(k)).getT();
                    if (classification.getBoundaries().get((int)(k)).getGeometry() == null || !Double.isFinite(t) ||
                        t<query.getMinT() || t>query.getMaxT() || (k>0 && t<classification.getBoundaries().get((int)(k-1)).getT()) ||
                        classification.getInsideSegments().get((int)(k)).booleanValue()==classification.getInsideSegments().get((int)(k+1)).booleanValue())
                        status=RaySolidQueryStatus.Indeterminate;
                }
            }
        }
        if (status!=RaySolidQueryStatus.Supported) { path.remove(path.size()-1); return status; }
        for (long j=first;j<result.size();++j) {
            /// BORROW: element of `result`; valid in this method.
            CsgRayLeaf leafRef =result.get(j);
            if (!leafRef.prependOperand(operandRef) || (childRef != null && !leafRef.appendPlacement(operandRef,forward[0],inverse[0]))) {
                path.remove(path.size()-1); return RaySolidQueryStatus.Indeterminate;
            }
            if (operation==CsgOperation.DIFFERENCE && i>0) leafRef.reverseOrientation();
        }
    }
    path.remove(path.size()-1);
    return RaySolidQueryStatus.Supported;
}

    public static RaySolidQueryStatus query(CsgExpression expression, Ray ray, RayCrossingQuery query, CsgRayLeafBatch result) {
    CsgRayWorkspace workspace = new CsgRayWorkspace();
    return CsgRayLeafQuery.query(expression,ray,query,workspace,result);
}

    // Same query with caller-owned scratch storage.
    public static RaySolidQueryStatus query(CsgExpression expression, Ray ray, RayCrossingQuery query, CsgRayWorkspace workspace, CsgRayLeafBatch result) {
    result.clear();
    final Vector3Dd origin =ray.getOrigin();
    final Vector3Dd direction =ray.getDirection();
    if (!Double.isFinite(origin.x()) || !Double.isFinite(origin.y()) ||
        !Double.isFinite(origin.z()) || !Double.isFinite(direction.x()) ||
        !Double.isFinite(direction.y()) || !Double.isFinite(direction.z()) ||
        (direction.x()==0 && direction.y()==0 && direction.z()==0) ||
        Double.isNaN(query.getMinT()) || Double.isNaN(query.getMaxT()) || query.getMinT()>=query.getMaxT() ||
        query.getMinimumChordSquared()!=0 || query.getMinimumExteriorApproach()!=Double.NEGATIVE_INFINITY)
        return RaySolidQueryStatus.InvalidInput;
    workspace.getPath().clear();
    final RaySolidQueryStatus status=collect(expression,ray,query,workspace.getPath(),result);
    if (status!=RaySolidQueryStatus.Supported) result.clear();
    return status;
}
}

