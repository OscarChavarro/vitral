package vsdk.toolkit.environment.scene.csg;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;

/**
Sufficient structural equality; unknown or cyclic expressions are rejected.
*/
public class CsgExpressionEquivalence {
    private static boolean sameView(CsgOperandView a, CsgOperandView b, ArrayList<CsgExpression> pathA, ArrayList<CsgExpression> pathB) {
    /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this method.
    final CsgExpression childARef =a.getChildExpression();
    /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this method.
    final CsgExpression childBRef =b.getChildExpression();
    if (childARef == null || childBRef == null) return childARef == null && childBRef == null && a.isSameSolid(b) && b.isSameSolid(a);
    // Arbitrary application views may add inversion, clipping or other
    // semantics not represented by their child and placement. Only the known
    // shared structural views can be compared by unpacking their children.
    final boolean structuralA=a.getClass()==CsgTree.class || a.getClass()==CsgPlacedExpression.class;
    final boolean structuralB=b.getClass()==CsgTree.class || b.getClass()==CsgPlacedExpression.class;
    if (!structuralA || !structuralB) return false;
    Matrix4x4d[] forwardA = {null};
    Matrix4x4d[] inverseA = {null};
    Matrix4x4d[] forwardB = {null};
    Matrix4x4d[] inverseB = {null};
    if (a.queryAffinePlacement(forwardA,inverseA)!=AffinePlacementStatus.Valid ||
        b.queryAffinePlacement(forwardB,inverseB)!=AffinePlacementStatus.Valid) return false;
    for (int i=0;i<4;++i) for (int j=0;j<4;++j)
        if (forwardA[0].get(i,j)!=forwardB[0].get(i,j)) return false;
    return sameExpression(childARef,childBRef,pathA,pathB);
}

    private static boolean collectOperand(CsgOperandView view, CsgOperation operation, ArrayList<CsgExpression> path, ArrayList<CsgOperandView> output) {
    /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this method.
    final CsgExpression childRef =view.getChildExpression();
    final boolean knownView=view.getClass()==CsgTree.class || view.getClass()==CsgPlacedExpression.class;
    if (childRef == null || !knownView || childRef.getClass()!=CsgTree.class || childRef.getOperation()!=operation)
        return output.add(view);
    Matrix4x4d[] forward = {null};
    Matrix4x4d[] inverse = {null};
    if (view.queryAffinePlacement(forward,inverse)!=AffinePlacementStatus.Valid) return false;
    boolean identity=true;
    for (int i=0;i<4;++i) for (int j=0;j<4;++j)
        if (forward[0].get(i,j)!=(i==j ? 1.0 : 0.0)) identity=false;
    if (!identity) return output.add(view);
    if (path.contains(childRef) || childRef.getOperandCount()<=0 || !path.add(childRef)) return false;
    boolean valid=true;
    for (long i=0;i<childRef.getOperandCount() && valid;++i) {
        /// BORROW: result of `CsgExpression.getOperand`; valid in this method.
        final CsgOperandView itemRef =childRef.getOperand(i);
        valid=itemRef != null && collectOperand(itemRef,operation,path,output);
    }
    path.remove(path.size()-1);
    return valid;
}

    private static boolean sameSets(ArrayList<CsgOperandView> a, ArrayList<CsgOperandView> b, ArrayList<CsgExpression> pathA, ArrayList<CsgExpression> pathB) {
    // Union and intersection are idempotent as solid-set operations. Check
    // both directions without consuming matches so duplicates are harmless.
    for (int direction=0;direction<2;++direction) {
        final ArrayList<CsgOperandView> from=direction==0 ? a : b;
        final ArrayList<CsgOperandView> to=direction==0 ? b : a;
        for (long i=0;i<from.size();++i) {
            boolean found=false;
            for (long j=0;j<to.size() && !found;++j)
                found=direction==0 ? sameView(from.get((int)(i)),to.get((int)(j)),pathA,pathB) :
                    sameView(to.get((int)(j)),from.get((int)(i)),pathA,pathB);
            if (!found) return false;
        }
    }
    return true;
}

    private static boolean sameExpression(CsgExpression a, CsgExpression b, ArrayList<CsgExpression> pathA, ArrayList<CsgExpression> pathB) {
    if (pathA.contains(a) || pathB.contains(b)) return false;
    if (a.getClass()!=CsgTree.class || b.getClass()!=CsgTree.class) return false;
    final CsgOperation op=a.getOperation();
    if (a.getOperandCount()<=0 || b.getOperandCount()<=0 || op!=b.getOperation() ||
        (op!=CsgOperation.UNION && op!=CsgOperation.INTERSECTION && op!=CsgOperation.DIFFERENCE)) return false;
    if (!pathA.add(a)) return false;
    if (!pathB.add(b)) { pathA.remove(pathA.size()-1); return false; }
    boolean equal=true;
    long start=0;
    if (op==CsgOperation.DIFFERENCE) {
        /// BORROW: `firstARef`, `firstBRef`: result of `CsgExpression.getOperand`; valid in this
        /// method.
        final CsgOperandView firstARef =a.getOperand(0); final CsgOperandView firstBRef =b.getOperand(0);
        equal=firstARef != null && firstBRef != null && sameView(firstARef,firstBRef,pathA,pathB);
        start=1;
    }
    ArrayList<CsgOperandView> itemsA = new ArrayList<CsgOperandView>(), itemsB = new ArrayList<CsgOperandView>();
    final CsgOperation associative=op==CsgOperation.DIFFERENCE ? CsgOperation.UNION : op;
    for (long i=start;equal && i<a.getOperandCount();++i) {
        /// BORROW: result of `CsgExpression.getOperand`; valid in this method.
        final CsgOperandView itemRef =a.getOperand(i);
        equal=itemRef != null && collectOperand(itemRef,associative,pathA,itemsA);
    }
    for (long i=start;equal && i<b.getOperandCount();++i) {
        /// BORROW: result of `CsgExpression.getOperand`; valid in this method.
        final CsgOperandView itemRef =b.getOperand(i);
        equal=itemRef != null && collectOperand(itemRef,associative,pathB,itemsB);
    }
    if (equal) equal=sameSets(itemsA,itemsB,pathA,pathB);
    pathA.remove(pathA.size()-1); pathB.remove(pathB.size()-1);
    return equal;
}

    public static boolean same(CsgOperandView a, CsgOperandView b) {
    ArrayList<CsgExpression> pathA = new ArrayList<CsgExpression>(), pathB = new ArrayList<CsgExpression>();
    return sameView(a,b,pathA,pathB);
}
}

