import { Double } from "../../../../../java/lang/Double.js";
import type { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Ray } from "../../geometry/element/Ray.js";
import type { RayCrossingQuery } from "../../geometry/element/RayCrossingQuery.js";
import { RaySolidQueryStatus } from "../../geometry/element/RaySolidQueryStatus.js";
import { AffinePlacementStatus } from "../AffinePlacementStatus.js";
import type { CsgExpression } from "./CsgExpression.js";
import { CsgOperation } from "./CsgOperation.js";
import type { CsgRayLeafBatch } from "./CsgRayLeafBatch.js";
import { CsgRayWorkspace } from "./CsgRayWorkspace.js";

// Collects typed leaf intervals, preserving ties; it does not combine them into
// a CSG solid. Failure clears the output and never exposes partial leaves.
export class CsgRayLeafQuery {
    public static query(
        expression: CsgExpression,
        ray: Ray,
        query: RayCrossingQuery,
        result: CsgRayLeafBatch,
    ): RaySolidQueryStatus;
    // Same query with caller-owned scratch storage.
    public static query(
        expression: CsgExpression,
        ray: Ray,
        query: RayCrossingQuery,
        workspace: CsgRayWorkspace,
        result: CsgRayLeafBatch,
    ): RaySolidQueryStatus;
    public static query(
        expression: CsgExpression,
        ray: Ray,
        query: RayCrossingQuery,
        workspaceOrResult: CsgRayWorkspace | CsgRayLeafBatch,
        output?: CsgRayLeafBatch,
    ): RaySolidQueryStatus {
        if (!(workspaceOrResult instanceof CsgRayWorkspace)) {
            const workspace = new CsgRayWorkspace();
            return CsgRayLeafQuery.query(expression, ray, query, workspace, workspaceOrResult);
        }
        const workspace = workspaceOrResult;
        const result = output!;
        result.clear();
        const origin = ray.getOrigin();
        const direction = ray.getDirection();
        if (
            !Double.isFinite(origin.x()) ||
            !Double.isFinite(origin.y()) ||
            !Double.isFinite(origin.z()) ||
            !Double.isFinite(direction.x()) ||
            !Double.isFinite(direction.y()) ||
            !Double.isFinite(direction.z()) ||
            (direction.x() === 0 && direction.y() === 0 && direction.z() === 0) ||
            Double.isNaN(query.getMinT()) ||
            Double.isNaN(query.getMaxT()) ||
            query.getMinT() >= query.getMaxT() ||
            query.getMinimumChordSquared() !== 0 ||
            query.getMinimumExteriorApproach() !== Double.NEGATIVE_INFINITY
        )
            return RaySolidQueryStatus.InvalidInput;
        workspace.getPath().clear();
        const status = CsgRayLeafQuery.collect(expression, ray, query, workspace.getPath(), result);
        if (status !== RaySolidQueryStatus.Supported) result.clear();
        return status;
    }

    private static collect(
        expression: CsgExpression,
        ray: Ray,
        query: RayCrossingQuery,
        path: ArrayList<CsgExpression>,
        result: CsgRayLeafBatch,
    ): RaySolidQueryStatus {
        if (path.contains(expression)) return RaySolidQueryStatus.InvalidInput;
        const operation = expression.getOperation();
        const count = expression.getOperandCount();
        if (
            count <= 0 ||
            (operation !== CsgOperation.UNION &&
                operation !== CsgOperation.INTERSECTION &&
                operation !== CsgOperation.DIFFERENCE)
        )
            return RaySolidQueryStatus.InvalidInput;
        if (!path.add(expression)) return RaySolidQueryStatus.Indeterminate;
        for (let i = 0; i < count; ++i) {
            /// BORROW: result of `CsgExpression.getOperand`; valid in this function
            const operandRef = expression.getOperand(i);
            if (operandRef === null) {
                path.remove(path.size() - 1);
                return RaySolidQueryStatus.InvalidInput;
            }
            const first = result.size();
            /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this function
            const childRef = operandRef.getChildExpression();
            const forward: Matrix4x4d[] = [new Matrix4x4d()];
            const inverse: Matrix4x4d[] = [new Matrix4x4d()];
            let status = RaySolidQueryStatus.Supported;
            if (childRef !== null && (!operandRef.isStructuralTraversalSafe() || !childRef.isStructuralTraversalSafe()))
                status = RaySolidQueryStatus.Unsupported;
            else if (childRef !== null) {
                const placement = operandRef.queryAffinePlacement(forward, inverse);
                if (placement === AffinePlacementStatus.Invalid) status = RaySolidQueryStatus.InvalidInput;
                else if (placement === AffinePlacementStatus.Unsupported) status = RaySolidQueryStatus.Unsupported;
                else if (placement !== AffinePlacementStatus.Valid) status = RaySolidQueryStatus.Indeterminate;
                else {
                    const origin = inverse[0]!.multiply(ray.getOrigin());
                    const direction = inverse[0]!.withoutTranslation().multiply(ray.getDirection());
                    if (
                        !Double.isFinite(origin.x()) ||
                        !Double.isFinite(origin.y()) ||
                        !Double.isFinite(origin.z()) ||
                        !Double.isFinite(direction.x()) ||
                        !Double.isFinite(direction.y()) ||
                        !Double.isFinite(direction.z()) ||
                        (direction.x() === 0 && direction.y() === 0 && direction.z() === 0)
                    )
                        status = RaySolidQueryStatus.Indeterminate;
                    else
                        status = CsgRayLeafQuery.collect(
                            childRef,
                            Ray.fromAffine(origin, direction, ray.getT()),
                            query,
                            path,
                            result,
                        );
                }
            } else {
                /// BORROW: result of `CsgRayLeafBatch.acquire`; valid in this function
                const leafRef = result.acquire();
                if (leafRef === null) status = RaySolidQueryStatus.Indeterminate;
                else status = operandRef.classifyRay(ray, query, leafRef.getClassification());
                if (status === RaySolidQueryStatus.Supported) {
                    const classification = leafRef!.getClassification();
                    if (classification.getInsideSegments().size() !== classification.getBoundaries().size() + 1)
                        status = RaySolidQueryStatus.Indeterminate;
                    for (
                        let k = 0;
                        status === RaySolidQueryStatus.Supported && k < classification.getBoundaries().size();
                        ++k
                    ) {
                        const t = classification.getBoundaries().get(k).getT();
                        if (
                            classification.getBoundaries().get(k).getGeometry() === null ||
                            !Double.isFinite(t) ||
                            t < query.getMinT() ||
                            t > query.getMaxT() ||
                            (k > 0 &&
                                t <
                                    classification
                                        .getBoundaries()
                                        .get(k - 1)
                                        .getT()) ||
                            classification.getInsideSegments().get(k) === classification.getInsideSegments().get(k + 1)
                        )
                            status = RaySolidQueryStatus.Indeterminate;
                    }
                }
            }
            if (status !== RaySolidQueryStatus.Supported) {
                path.remove(path.size() - 1);
                return status;
            }
            for (let j = first; j < result.size(); ++j) {
                /// BORROW: result of `CsgRayLeafBatch.get`; valid in this function
                const leafRef = result.get(j)!;
                if (
                    !leafRef.prependOperand(operandRef) ||
                    (childRef !== null && !leafRef.appendPlacement(operandRef, forward[0]!, inverse[0]!))
                ) {
                    path.remove(path.size() - 1);
                    return RaySolidQueryStatus.Indeterminate;
                }
                if (operation === CsgOperation.DIFFERENCE && i > 0) leafRef.reverseOrientation();
            }
        }
        path.remove(path.size() - 1);
        return RaySolidQueryStatus.Supported;
    }
}
