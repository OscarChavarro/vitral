package vsdk.toolkit.environment.scene.csg;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;

/**
The POV-Ray 1.0 CSG heuristic: leaf boundary events are filtered by the
membership of the event point in sibling operands. A union keeps every
operand event, so internal surfaces remain. An intersection keeps an event
of operand i when every other operand contains the point. A difference keeps
a minuend event when no subtrahend contains it, and a subtrahend event when
the minuend contains it and no other subtrahend does. Membership is
measured in the coordinates of the node whose operands are tested, with the
test chosen by setMembershipTest (see CsgMembershipTest): by default the
sign of each primitive at the point, as POV-Ray 1.0 does, and otherwise the
certified classification of the tolerance ball (also the fallback when the
sign cannot be taken). Boundary counts as contained for an intersection
operand and for the complement of a subtrahend, as in POV. An event is kept
only when membership is decided and dropped when one sibling excludes it;
otherwise the query fails with that sibling's status.
*/
public class CsgCrossingMembershipFilter {
    private static CsgMembershipTest membershipTest=CsgMembershipTest.SIGN;
    // Deepest nesting of expressions that the sign test follows
    private static final int MAX_SIGN_DEPTH=64;

    // SIGN by default
    public static void setMembershipTest(CsgMembershipTest test) {
        membershipTest=test;
    }

    public static CsgMembershipTest getMembershipTest() {
        return membershipTest;
    }

    // POV-Ray 1.0 inside test of an operand: Inside, Outside or Boundary, or
    // Indeterminate when it cannot decide (the certified test is used then).
    private static GeometryContainment signContainment(CsgOperandView operand, Vector3Dd point, int depth) {
        if (depth>MAX_SIGN_DEPTH) return GeometryContainment.Indeterminate;
        Matrix4x4d[] forward={new Matrix4x4d()},inverse={new Matrix4x4d()};
        if (operand.queryAffinePlacement(forward,inverse)!=AffinePlacementStatus.Valid)
            return GeometryContainment.Indeterminate;
        final Vector3Dd local=inverse[0].multiply(point);
        /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this method.
        final CsgExpression childRef=operand.getChildExpression();
        if (childRef == null) {
            /// BORROW: result of `CsgOperandView.getGeometry`; valid in this method.
            final Geometry geometryRef=operand.getGeometry();
            return geometryRef != null ? geometryRef.classifyPoint(local,0) : GeometryContainment.Indeterminate;
        }
        final CsgOperation operation=childRef.getOperation();
        boolean inside=false;
        for (long j=0;j<childRef.getOperandCount();++j) {
            if (j>0 && CsgMembershipRule.isDecided(operation,inside)) break;
            /// BORROW: result of `CsgExpression.getOperand`; valid in this method.
            final CsgOperandView nextRef=childRef.getOperand(j);
            if (nextRef == null) return GeometryContainment.Indeterminate;
            final GeometryContainment c=signContainment(nextRef,local,depth+1);
            if (c!=GeometryContainment.Inside && c!=GeometryContainment.Outside &&
                c!=GeometryContainment.Boundary) return GeometryContainment.Indeterminate;
            final boolean operandInside=c!=GeometryContainment.Outside;
            inside=j==0 ? operandInside : CsgMembershipRule.combine(operation,inside,operandInside);
        }
        return inside ? GeometryContainment.Inside : GeometryContainment.Outside;
    }

    // The membership of a sibling operand under the configured test.
    private static GeometryContainment classifySibling(CsgOperandView sibling, Vector3Dd point,
        double tolerance, CsgPointWorkspace workspace) {
        if (membershipTest==CsgMembershipTest.SIGN) {
            final GeometryContainment c=signContainment(sibling,point,0);
            if (c==GeometryContainment.Inside || c==GeometryContainment.Outside ||
                c==GeometryContainment.Boundary) return c;
        }
        return CsgPointClassification.classifyOperandContainment(sibling,point,tolerance,workspace);
    }

    private static RaySolidQueryStatus toStatus(GeometryContainment containment) {
        if (containment==GeometryContainment.InvalidInput) return RaySolidQueryStatus.InvalidInput;
        if (containment==GeometryContainment.Unsupported) return RaySolidQueryStatus.Unsupported;
        return RaySolidQueryStatus.Indeterminate;
    }

    // Certified world classification of a single operand in its parent space.
    public static GeometryContainment classifyOperand(CsgOperandView operand,
        Vector3Dd point, double tolerance) {
        CsgPointWorkspace workspace = new CsgPointWorkspace();
        return CsgPointClassification.classifyOperandContainment(operand,point,tolerance,workspace);
    }

    public static RaySolidQueryStatus select(CsgExpression expression, Ray ray,
        RayCrossingQuery query, double tolerance, CsgRaySurfaceEvents result) {
        CsgPointWorkspace workspace = new CsgPointWorkspace();
        return select(expression,ray,query,tolerance,workspace,result);
    }

    // The same selection with caller-owned scratch storage: after warm-up it
    // allocates nothing beyond the leaf queries.
    public static RaySolidQueryStatus select(CsgExpression expression, Ray ray,
        RayCrossingQuery query, double tolerance, CsgPointWorkspace workspace,
        CsgRaySurfaceEvents result) {
        result.clear();
        workspace.clear();
        if (!Double.isFinite(tolerance) || tolerance<0) return RaySolidQueryStatus.InvalidInput;
        RaySolidQueryStatus status=CsgRayLeafQuery.query(expression,ray,query,workspace.getRay(),result.getLeaves());
        long[] leafIndex={0};
        if (status==RaySolidQueryStatus.Supported)
            status=select(expression,ray,tolerance,result.getLeaves(),leafIndex,workspace);
        for (int i=0;status==RaySolidQueryStatus.Supported && i<workspace.getEvents().size();++i)
            if (!result.add(workspace.getEvents().get(i))) status=RaySolidQueryStatus.Indeterminate;
        if (status==RaySolidQueryStatus.Supported && !result.getVersions().capture(expression))
            status=RaySolidQueryStatus.Indeterminate;
        if (status!=RaySolidQueryStatus.Supported) result.clear();
        return status;
    }

    /** `keep` is a one-element output holder. */
    private static RaySolidQueryStatus decide(CsgExpression expression,
        long operandIndex, Vector3Dd point, double tolerance, CsgPointWorkspace workspace,
        boolean[] keep) {
        final CsgOperation operation=expression.getOperation();
        boolean excluded=false;
        RaySolidQueryStatus uncertain=RaySolidQueryStatus.Supported;
        for (long j=0;j<expression.getOperandCount() && !excluded;++j) {
            if (j==operandIndex) continue;
            final boolean mustContain=CsgMembershipRule.requiresContainment(operation,operandIndex,j);
            /// BORROW: result of `CsgExpression.getOperand`; valid in this method.
            final CsgOperandView siblingRef=expression.getOperand(j);
            final GeometryContainment c=siblingRef != null ?
                classifySibling(siblingRef,point,tolerance,workspace) :
                GeometryContainment.InvalidInput;
            if (c==GeometryContainment.InvalidInput) return RaySolidQueryStatus.InvalidInput;
            if (c==GeometryContainment.Boundary) continue;
            if (c==GeometryContainment.Inside) { excluded=!mustContain; continue; }
            if (c==GeometryContainment.Outside) { excluded=mustContain; continue; }
            if (uncertain==RaySolidQueryStatus.Supported) uncertain=toStatus(c);
        }
        keep[0]=false;
        if (excluded) return RaySolidQueryStatus.Supported;
        if (uncertain!=RaySolidQueryStatus.Supported) return uncertain;
        keep[0]=true;
        return RaySolidQueryStatus.Supported;
    }

    // Appends the kept events of the expression to the workspace event stack.
    // `leafIndex` is a one-element in/out holder.
    private static RaySolidQueryStatus select(CsgExpression expression, Ray ray,
        double tolerance, CsgRayLeafBatch leaves, long[] leafIndex,
        CsgPointWorkspace workspace) {
        final CsgOperation operation=expression.getOperation();
        ArrayList<CsgRayEventReference> events=workspace.getEvents();
        for (long i=0;i<expression.getOperandCount();++i) {
            /// BORROW: result of `CsgExpression.getOperand`; valid in this method.
            final CsgOperandView operandRef=expression.getOperand(i);
            /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this method.
            final CsgExpression childRef=operandRef.getChildExpression();
            // This operand's events occupy the stack from `first` on.
            final int first=events.size();
            if (childRef != null) {
                // The leaf query has already validated this placement.
                Matrix4x4d[] forward={new Matrix4x4d()},inverse={new Matrix4x4d()};
                if (operandRef.queryAffinePlacement(forward,inverse)!=AffinePlacementStatus.Valid)
                    return RaySolidQueryStatus.Indeterminate;
                final Ray childRay=Ray.fromAffine(inverse[0].multiply(ray.getOrigin()),
                    inverse[0].withoutTranslation().multiply(ray.getDirection()),ray.getT());
                final RaySolidQueryStatus status=select(childRef,childRay,tolerance,leaves,leafIndex,workspace);
                if (status!=RaySolidQueryStatus.Supported) return status;
            }
            else {
                /// BORROW: element of `leaves`; valid in this method.
                final CsgRayLeaf leafRef=leaves.get(leafIndex[0]);
                if (leafRef == null) return RaySolidQueryStatus.Indeterminate;
                for (long k=0;k<leafRef.getClassification().getBoundaries().size();++k)
                    if (!events.add(new CsgRayEventReference(leafIndex[0],k))) return RaySolidQueryStatus.Indeterminate;
                ++leafIndex[0];
            }
            if (!CsgMembershipRule.filtersEvents(operation)) continue;
            // Keep the selected events in order, compacting them in place.
            int kept=first;
            final int last=events.size();
            for (int k=first;k<last;++k) {
                boolean[] keep={true};
                final CsgRayEventReference event=events.get(k);
                final double t=leaves.get(event.getLeafIndex()).getClassification().getBoundaries().get((int)event.getBoundaryIndex()).getT();
                final Vector3Dd point=ray.getOrigin().add(ray.getDirection().multiply(t));
                final RaySolidQueryStatus status=decide(expression,i,point,tolerance,workspace,keep);
                if (status!=RaySolidQueryStatus.Supported) return status;
                if (keep[0]) events.set(kept++,event);
            }
            while (events.size()>kept) events.remove(events.size()-1);
        }
        return RaySolidQueryStatus.Supported;
    }
}
