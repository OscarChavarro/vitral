import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { CsgExpression } from "./CsgExpression.js";
import { CsgOperation } from "./CsgOperation.js";

// The boolean expression of a CSG solid as flat postfix code over the states
// of its leaves, in the leaf order of CsgRayLeafQuery: for the evaluators that
// ask it many times along one ray, without visiting the tree. A code that is
// not negative pushes the state of that leaf; a negative one combines the two
// values on the top of the stack, whose values are bits of one word (two
// halves of 32 bits in TypeScript).
export class CsgMembershipCode {
    private static readonly MAXIMUM_DEPTH = 64;
    private static readonly UNION_CODE = -1;
    private static readonly INTERSECTION_CODE = -2;
    private static readonly DIFFERENCE_CODE = -3;
    private readonly codes: ArrayList<number>;
    private leafCount: number;

    public constructor() {
        this.codes = new ArrayList<number>();
        this.leafCount = 0;
    }

    // False when the expression is too deep for the stack.
    public compile(expression: CsgExpression): boolean {
        this.codes.clear();
        this.leafCount = 0;
        return this.compileNode(expression, 0);
    }

    // depth: values already on the stack when the node starts
    private compileNode(expression: CsgExpression, depth: number): boolean {
        const operation = expression.getOperation();
        const code =
            operation === CsgOperation.UNION
                ? CsgMembershipCode.UNION_CODE
                : operation === CsgOperation.INTERSECTION
                  ? CsgMembershipCode.INTERSECTION_CODE
                  : CsgMembershipCode.DIFFERENCE_CODE;
        for (let i = 0; i < expression.getOperandCount(); ++i) {
            const operandDepth = i === 0 ? depth : depth + 1;
            if (operandDepth >= CsgMembershipCode.MAXIMUM_DEPTH) return false;
            /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this function
            const childRef = expression.getOperand(i)!.getChildExpression();
            if (childRef !== null) {
                if (!this.compileNode(childRef, operandDepth)) return false;
            } else this.codes.add(this.leafCount++);
            if (i > 0) this.codes.add(code);
        }
        return true;
    }

    // The answer of CsgRothRayClassifier.isInside.
    public isInside(states: ArrayList<boolean>): boolean {
        let low = 0;
        let high = 0;
        const n = this.codes.size();
        for (let i = 0; i < n; ++i) {
            const code = this.codes.get(i);
            if (code >= 0) {
                high = (high << 1) | (low >>> 31);
                low = (low << 1) | (states.get(code) ? 1 : 0);
                continue;
            }
            const top = low & 1;
            low = (low >>> 1) | (high << 31);
            high = high >>> 1;
            if (code === CsgMembershipCode.UNION_CODE) low |= top;
            else if (code === CsgMembershipCode.INTERSECTION_CODE) low &= ~1 | top;
            else low &= ~top;
        }
        return (low & 1) !== 0;
    }
}
