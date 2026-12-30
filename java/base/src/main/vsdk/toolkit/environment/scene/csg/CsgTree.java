package vsdk.toolkit.environment.scene.csg;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;

/**
An application-built ordered node. Operands are borrowed and must remain
alive. addOperand rejects cycles visible through the current expression graph.
A nested tree is identity-placed; evaluators and ownership are separate.
*/
public class CsgTree implements CsgExpression, CsgOperandView {
    private CsgOperation operation;

    /// ARENA: operands of the CSG tree, in the `nodes` and `operands` tables of `CsgBody` or owned
    /// by the program that builds the tree.
    private final ArrayList<CsgOperandView> operands = new ArrayList<CsgOperandView>();

    private long structureVersion;

    private boolean canAttach(CsgOperandView operand) {
    /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this method.
    final CsgExpression childRef = operand.getChildExpression();
    if (childRef == null) return true;
    ArrayList<CsgExpression> pending = new ArrayList<CsgExpression>();
    ArrayList<CsgExpression> visited = new ArrayList<CsgExpression>();
    if (!pending.add(childRef)) return false;
    for (long i = 0; i < pending.size(); ++i) {
        /// BORROW: element of `pending`; valid in this method.
        final CsgExpression currentRef = pending.get((int)(i));
        if (currentRef == this) return false;
        boolean known = false;
        for (long j = 0; j < visited.size(); ++j) {
            if (visited.get((int)(j)) == currentRef) { known = true; break; }
        }
        if (known) continue;
        if (!visited.add(currentRef)) return false;
        for (long j = 0; j < currentRef.getOperandCount(); ++j) {
            /// BORROW: result of `CsgExpression.getOperand`; valid in this method.
            final CsgOperandView nestedRef = currentRef.getOperand(j);
            if (nestedRef != null && nestedRef.getChildExpression() != null && !pending.add(nestedRef.getChildExpression()))
                return false;
        }
    }
    return true;
}

    public CsgTree(CsgOperation value) {
        this.operation = value;
        this.structureVersion = 0;}

    @Override
    public CsgOperation getOperation() { return operation; }

    @Override
    public long getOperandCount() { return operands.size(); }

    /// BORROW (return): element of `operands`.
    @Override
    public CsgOperandView getOperand(long index) { return index < 0 || index >= operands.size() ? null : operands.get((int)(index)); }

    public boolean addOperand(CsgOperandView operand) {
    if (!canAttach(operand) || !operands.add(operand)) return false;
    ++structureVersion;
    return true;
}

    // Replaces the operation (e.g. a De Morgan complement); a structure edit.
    public void setOperation(CsgOperation value) {
    operation = value;
    ++structureVersion;
}

    @Override
    public boolean isSameSolid(CsgOperandView other) { return CsgExpressionEquivalence.same(this,other); }

    /// BORROW (return): geometry of the viewed body, or null for a nested expression; valid while
    /// the operand lives.
    @Override
    public Geometry getGeometry() { return null; }

    @Override
    public Matrix4x4d getAffinePlacement() { return Matrix4x4d.identityMatrix(); }

    @Override
    public AffinePlacementStatus queryAffinePlacement(Matrix4x4d[] forward, Matrix4x4d[] inverse) { forward[0] = Matrix4x4d.identityMatrix(); inverse[0] = forward[0]; return AffinePlacementStatus.Valid; }

    /// BORROW (return): nested expression, or null for a leaf; valid while the operand lives.
    @Override
    public CsgExpression getChildExpression() { return this; }

    @Override
    public boolean isStructuralTraversalSafe() { return getClass() == CsgTree.class; }

    @Override
    public boolean queryStructureVersion(long[] version) { version[0]=structureVersion; return true; }

    @Override
    public boolean queryModificationVersion(long[] version) { version[0]=structureVersion; return true; }
}

