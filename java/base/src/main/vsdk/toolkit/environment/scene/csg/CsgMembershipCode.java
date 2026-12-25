package vsdk.toolkit.environment.scene.csg;

import java.util.ArrayList;
import java.util.Arrays;

/**
The boolean expression of a CSG solid as flat postfix code over the states
of its leaves, in the leaf order of CsgRayLeafQuery: for the evaluators that
ask it many times along one ray, without visiting the tree. A code that is
not negative pushes the state of that leaf; a negative one combines the two
values on the top of the stack, whose values are bits of one word.
*/
public class CsgMembershipCode {
    private static final int MAXIMUM_DEPTH = 64;
    private static final int UNION_CODE = -1;
    private static final int INTERSECTION_CODE = -2;
    private static final int DIFFERENCE_CODE = -3;

    private int[] codes; // The first codeCount ones
    private int codeCount;
    private int leafCount;

    public CsgMembershipCode() {
        codes=new int[16];
        codeCount=0;
        leafCount=0;
    }

    private void addCode(int code) {
        if (codeCount==codes.length) codes=Arrays.copyOf(codes,2*codeCount);
        codes[codeCount++]=code;
    }

    // depth: values already on the stack when the node starts
    private boolean compileNode(CsgExpression expression, int depth) {
        final CsgOperation operation=expression.getOperation();
        final int code=operation==CsgOperation.UNION ? UNION_CODE :
            operation==CsgOperation.INTERSECTION ? INTERSECTION_CODE : DIFFERENCE_CODE;
        for (long i=0;i<expression.getOperandCount();++i) {
            final int operandDepth=i==0 ? depth : depth+1;
            if (operandDepth>=MAXIMUM_DEPTH) return false;
            /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this method.
            final CsgExpression childRef=expression.getOperand(i).getChildExpression();
            if (childRef != null) {
                if (!compileNode(childRef,operandDepth)) return false;
            }
            else addCode(leafCount++);
            if (i>0) addCode(code);
        }
        return true;
    }

    // False when the expression is too deep for the stack.
    public boolean compile(CsgExpression expression) {
        codeCount=0;
        leafCount=0;
        return compileNode(expression,0);
    }

    // The answer of CsgRothRayClassifier.isInside.
    public boolean isInside(ArrayList<Boolean> states) {
        long stack=0;
        for (int i=0;i<codeCount;++i) {
            final int code=codes[i];
            if (code>=0) {
                stack=(stack<<1)|(states.get(code) ? 1L : 0L);
                continue;
            }
            final long top=stack&1L;
            stack>>>=1;
            if (code==UNION_CODE) stack|=top;
            else if (code==INTERSECTION_CODE) stack&=~1L|top;
            else stack&=~top;
        }
        return (stack&1L)!=0;
    }
}
