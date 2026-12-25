import type { ArrayList } from "../../../../../java/util/ArrayList.js";
import { RayBoundary } from "../../geometry/element/RayBoundary.js";
import type { Ray } from "../../geometry/element/Ray.js";
import type { RayCrossingQuery } from "../../geometry/element/RayCrossingQuery.js";
import { RaySolidQueryStatus } from "../../geometry/element/RaySolidQueryStatus.js";
import type { CsgExpression } from "./CsgExpression.js";
import { CsgMembershipRule } from "./CsgMembershipRule.js";
import type { CsgRayClassification } from "./CsgRayClassification.js";
import { CsgRayEventQuery } from "./CsgRayEventQuery.js";
import { CsgRayLeafQuery } from "./CsgRayLeafQuery.js";
import { CsgRayWorkspace } from "./CsgRayWorkspace.js";

// [ROTH1982] section 3.3 ray classification: every leaf is classified as IN/OUT
// segments and the segments are combined through the expression with the
// union, intersection and difference rows of Table 3. Events with exactly
// equal parameters are applied together before the combined state is read,
// so coincident faces and touching operands yield the regularized result and
// point contacts produce no boundary. ON neighbourhoods (section 6.1) are not
// modelled. Uncertain or unsupported leaves fail the whole query.
export class CsgRothRayClassifier {
    private static evaluate(expression: CsgExpression, states: ArrayList<boolean>, leafIndex: number[]): boolean {
        const operation = expression.getOperation();
        let result = false;
        for (let i = 0; i < expression.getOperandCount(); ++i) {
            /// BORROW: result of `CsgExpression.getOperand`; valid in this function
            const operandRef = expression.getOperand(i)!;
            /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this function
            const childRef = operandRef.getChildExpression();
            // Every operand is visited so that the leaf order stays aligned.
            const inside =
                childRef !== null
                    ? CsgRothRayClassifier.evaluate(childRef, states, leafIndex)
                    : states.get(leafIndex[0]!++);
            result = i === 0 ? inside : CsgMembershipRule.combine(operation, result, inside);
        }
        return result;
    }

    // Membership of the expression for given per-leaf states, in the leaf order
    // of CsgRayLeafQuery. The expression must be the one that produced them.
    public static isInside(expression: CsgExpression, states: ArrayList<boolean>): boolean {
        const leafIndex: number[] = [0];
        return CsgRothRayClassifier.evaluate(expression, states, leafIndex);
    }

    public static classify(
        expression: CsgExpression,
        ray: Ray,
        query: RayCrossingQuery,
        result: CsgRayClassification,
    ): RaySolidQueryStatus;
    // Same query with caller-owned scratch storage; with a reused workspace
    // and result it allocates only inside leaf classification.
    public static classify(
        expression: CsgExpression,
        ray: Ray,
        query: RayCrossingQuery,
        workspace: CsgRayWorkspace,
        result: CsgRayClassification,
    ): RaySolidQueryStatus;
    public static classify(
        expression: CsgExpression,
        ray: Ray,
        query: RayCrossingQuery,
        workspaceOrResult: CsgRayWorkspace | CsgRayClassification,
        output?: CsgRayClassification,
    ): RaySolidQueryStatus {
        if (!(workspaceOrResult instanceof CsgRayWorkspace)) {
            const workspace = new CsgRayWorkspace();
            return CsgRothRayClassifier.classify(expression, ray, query, workspace, workspaceOrResult);
        }
        const workspace = workspaceOrResult;
        const result = output!;
        result.clear();
        let status = CsgRayLeafQuery.query(expression, ray, query, workspace, result.getLeaves());
        if (status === RaySolidQueryStatus.Supported)
            status = CsgRayEventQuery.validate(result.getLeaves(), workspace.getCursors());
        if (status === RaySolidQueryStatus.Supported)
            status = CsgRothRayClassifier.combine(expression, workspace, result);
        if (status === RaySolidQueryStatus.Supported && !result.getVersions().capture(expression))
            status = RaySolidQueryStatus.Indeterminate;
        if (status !== RaySolidQueryStatus.Supported) result.clear();
        return status;
    }

    // The membership of `combine` (cpp: a lambda in it)
    private static isInsideCombined(
        compiled: boolean,
        expression: CsgExpression,
        workspace: CsgRayWorkspace,
        leafStates: ArrayList<boolean>,
    ): boolean {
        return compiled
            ? workspace.getMembership().isInside(leafStates)
            : CsgRothRayClassifier.isInside(expression, leafStates);
    }

    private static combine(
        expression: CsgExpression,
        workspace: CsgRayWorkspace,
        result: CsgRayClassification,
    ): RaySolidQueryStatus {
        const leaves = result.getLeaves();
        const states = workspace.getStates();
        const previous = workspace.getPrevious();
        const trial = workspace.getTrial();
        // Read several times per boundary: as postfix code, unless it is too deep
        const compiled = workspace.getMembership().compile(expression);
        states.clear();
        previous.clear();
        trial.clear();
        for (let i = 0; i < leaves.size(); ++i) {
            const initial = leaves.get(i)!.getClassification().getInsideSegments().get(0);
            if (!states.add(initial) || !previous.add(initial) || !trial.add(initial))
                return RaySolidQueryStatus.Indeterminate;
        }
        const solid = result.getSolid();
        let inside = CsgRothRayClassifier.isInsideCombined(compiled, expression, workspace, states);
        if (!solid.getInsideSegments().add(inside)) return RaySolidQueryStatus.Indeterminate;
        const t: number[] = [0];
        const group = workspace.getGroup();
        while (CsgRayEventQuery.nextGroup(leaves, workspace.getCursors(), t, group)) {
            for (let i = 0; i < states.size(); ++i) previous.set(i, states.get(i));
            for (let k = 0; k < group.size(); ++k)
                states.set(
                    group.get(k).getLeafIndex(),
                    leaves
                        .get(group.get(k).getLeafIndex())!
                        .getClassification()
                        .getInsideSegments()
                        .get(group.get(k).getBoundaryIndex() + 1),
                );
            const next = CsgRothRayClassifier.isInsideCombined(compiled, expression, workspace, states);
            if (next === inside) continue;
            // Owners are the leaves whose transition in this group, applied alone
            // to the previous states, already yields the new membership. When no
            // single leaf suffices (e.g. coincident faces of an intersection), the
            // owners are all changed leaves oriented like the combined transition.
            if (!result.beginOwners()) return RaySolidQueryStatus.Indeterminate;
            let ownerCount = 0;
            let source = 0;
            for (let pass = 0; pass < 2 && ownerCount === 0; ++pass) {
                for (let k = 0; k < group.size(); ++k) {
                    const leaf = group.get(k).getLeafIndex();
                    if (k + 1 < group.size() && group.get(k + 1).getLeafIndex() === leaf) continue;
                    if (states.get(leaf) === previous.get(leaf)) continue;
                    if (pass === 0) {
                        for (let i = 0; i < previous.size(); ++i) trial.set(i, previous.get(i));
                        trial.set(leaf, states.get(leaf));
                        if (CsgRothRayClassifier.isInsideCombined(compiled, expression, workspace, trial) !== next)
                            continue;
                    } else if ((states.get(leaf) !== leaves.get(leaf)!.getPath().isReversed()) !== next) continue;
                    if (!result.addOwner(group.get(k))) return RaySolidQueryStatus.Indeterminate;
                    if (ownerCount++ === 0) source = k;
                }
            }
            const reference = group.get(source);
            // Append an empty boundary and assign into it, so the slot's
            // provenance storage is reused instead of copied by value.
            if (!solid.getBoundaries().add(new RayBoundary()) || !solid.getInsideSegments().add(next))
                return RaySolidQueryStatus.Indeterminate;
            solid
                .getBoundaries()
                .get(solid.getBoundaries().size() - 1)
                .assign(
                    leaves
                        .get(reference.getLeafIndex())!
                        .getClassification()
                        .getBoundaries()
                        .get(reference.getBoundaryIndex()),
                );
            inside = next;
        }
        return RaySolidQueryStatus.Supported;
    }
}
