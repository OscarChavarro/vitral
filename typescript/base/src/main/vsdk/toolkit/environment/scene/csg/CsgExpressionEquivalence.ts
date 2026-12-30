import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { AffinePlacementStatus } from "../AffinePlacementStatus.js";
import type { CsgExpression } from "./CsgExpression.js";
import type { CsgOperandView } from "./CsgOperandView.js";
import { CsgOperation } from "./CsgOperation.js";
import { CsgPlacedExpression } from "./CsgPlacedExpression.js";
import { CsgTree } from "./CsgTree.js";

// Sufficient structural equality; unknown or cyclic expressions are rejected.
export class CsgExpressionEquivalence {
    // C++ `typeid(value) == typeid(type)`.
    private static isType(value: object, type: abstract new (...args: never[]) => object): boolean {
        return value.constructor === type;
    }

    public static same(a: CsgOperandView, b: CsgOperandView): boolean {
        const pathA = new ArrayList<CsgExpression>();
        const pathB = new ArrayList<CsgExpression>();
        return CsgExpressionEquivalence.sameView(a, b, pathA, pathB);
    }

    private static sameView(
        a: CsgOperandView,
        b: CsgOperandView,
        pathA: ArrayList<CsgExpression>,
        pathB: ArrayList<CsgExpression>,
    ): boolean {
        /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this function
        const childARef = a.getChildExpression();
        /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this function
        const childBRef = b.getChildExpression();
        if (childARef === null || childBRef === null)
            return childARef === null && childBRef === null && a.isSameSolid(b) && b.isSameSolid(a);
        // Arbitrary application views may add inversion, clipping or other
        // semantics not represented by their child and placement. Only the known
        // shared structural views can be compared by unpacking their children.
        const structuralA =
            CsgExpressionEquivalence.isType(a, CsgTree) || CsgExpressionEquivalence.isType(a, CsgPlacedExpression);
        const structuralB =
            CsgExpressionEquivalence.isType(b, CsgTree) || CsgExpressionEquivalence.isType(b, CsgPlacedExpression);
        if (!structuralA || !structuralB) return false;
        const forwardA: Matrix4x4d[] = [new Matrix4x4d()];
        const inverseA: Matrix4x4d[] = [new Matrix4x4d()];
        const forwardB: Matrix4x4d[] = [new Matrix4x4d()];
        const inverseB: Matrix4x4d[] = [new Matrix4x4d()];
        if (
            a.queryAffinePlacement(forwardA, inverseA) !== AffinePlacementStatus.Valid ||
            b.queryAffinePlacement(forwardB, inverseB) !== AffinePlacementStatus.Valid
        )
            return false;
        for (let i = 0; i < 4; ++i)
            for (let j = 0; j < 4; ++j) if (forwardA[0]!.get(i, j) !== forwardB[0]!.get(i, j)) return false;
        return CsgExpressionEquivalence.sameExpression(childARef, childBRef, pathA, pathB);
    }

    private static collectOperand(
        view: CsgOperandView,
        operation: CsgOperation,
        path: ArrayList<CsgExpression>,
        output: ArrayList<CsgOperandView>,
    ): boolean {
        /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this function
        const childRef = view.getChildExpression();
        const knownView =
            CsgExpressionEquivalence.isType(view, CsgTree) ||
            CsgExpressionEquivalence.isType(view, CsgPlacedExpression);
        if (
            childRef === null ||
            !knownView ||
            !CsgExpressionEquivalence.isType(childRef, CsgTree) ||
            childRef.getOperation() !== operation
        )
            return output.add(view);
        const forward: Matrix4x4d[] = [new Matrix4x4d()];
        const inverse: Matrix4x4d[] = [new Matrix4x4d()];
        if (view.queryAffinePlacement(forward, inverse) !== AffinePlacementStatus.Valid) return false;
        let identity = true;
        for (let i = 0; i < 4; ++i)
            for (let j = 0; j < 4; ++j) if (forward[0]!.get(i, j) !== (i === j ? 1.0 : 0.0)) identity = false;
        if (!identity) return output.add(view);
        if (path.contains(childRef) || childRef.getOperandCount() <= 0 || !path.add(childRef)) return false;
        let valid = true;
        for (let i = 0; i < childRef.getOperandCount() && valid; ++i) {
            /// BORROW: result of `CsgExpression.getOperand`; valid in this function
            const itemRef = childRef.getOperand(i);
            valid = itemRef !== null && CsgExpressionEquivalence.collectOperand(itemRef, operation, path, output);
        }
        path.remove(path.size() - 1);
        return valid;
    }

    private static sameSets(
        a: ArrayList<CsgOperandView>,
        b: ArrayList<CsgOperandView>,
        pathA: ArrayList<CsgExpression>,
        pathB: ArrayList<CsgExpression>,
    ): boolean {
        // Union and intersection are idempotent as solid-set operations. Check
        // both directions without consuming matches so duplicates are harmless.
        for (let direction = 0; direction < 2; ++direction) {
            const from = direction === 0 ? a : b;
            const to = direction === 0 ? b : a;
            for (let i = 0; i < from.size(); ++i) {
                let found = false;
                for (let j = 0; j < to.size() && !found; ++j)
                    found =
                        direction === 0
                            ? CsgExpressionEquivalence.sameView(from.get(i), to.get(j), pathA, pathB)
                            : CsgExpressionEquivalence.sameView(to.get(j), from.get(i), pathA, pathB);
                if (!found) return false;
            }
        }
        return true;
    }

    private static sameExpression(
        a: CsgExpression,
        b: CsgExpression,
        pathA: ArrayList<CsgExpression>,
        pathB: ArrayList<CsgExpression>,
    ): boolean {
        if (pathA.contains(a) || pathB.contains(b)) return false;
        if (!CsgExpressionEquivalence.isType(a, CsgTree) || !CsgExpressionEquivalence.isType(b, CsgTree)) return false;
        const op = a.getOperation();
        if (
            a.getOperandCount() <= 0 ||
            b.getOperandCount() <= 0 ||
            op !== b.getOperation() ||
            (op !== CsgOperation.UNION && op !== CsgOperation.INTERSECTION && op !== CsgOperation.DIFFERENCE)
        )
            return false;
        if (!pathA.add(a)) return false;
        if (!pathB.add(b)) {
            pathA.remove(pathA.size() - 1);
            return false;
        }
        let equal = true;
        let start = 0;
        if (op === CsgOperation.DIFFERENCE) {
            /// BORROW: result of `CsgExpression.getOperand`; valid in this function
            const firstARef = a.getOperand(0);
            /// BORROW: result of `CsgExpression.getOperand`; valid in this function
            const firstBRef = b.getOperand(0);
            equal =
                firstARef !== null &&
                firstBRef !== null &&
                CsgExpressionEquivalence.sameView(firstARef, firstBRef, pathA, pathB);
            start = 1;
        }
        const itemsA = new ArrayList<CsgOperandView>();
        const itemsB = new ArrayList<CsgOperandView>();
        const associative = op === CsgOperation.DIFFERENCE ? CsgOperation.UNION : op;
        for (let i = start; equal && i < a.getOperandCount(); ++i) {
            /// BORROW: result of `CsgExpression.getOperand`; valid in this function
            const itemRef = a.getOperand(i);
            equal = itemRef !== null && CsgExpressionEquivalence.collectOperand(itemRef, associative, pathA, itemsA);
        }
        for (let i = start; equal && i < b.getOperandCount(); ++i) {
            /// BORROW: result of `CsgExpression.getOperand`; valid in this function
            const itemRef = b.getOperand(i);
            equal = itemRef !== null && CsgExpressionEquivalence.collectOperand(itemRef, associative, pathB, itemsB);
        }
        if (equal) equal = CsgExpressionEquivalence.sameSets(itemsA, itemsB, pathA, pathB);
        pathA.remove(pathA.size() - 1);
        pathB.remove(pathB.size() - 1);
        return equal;
    }
}
