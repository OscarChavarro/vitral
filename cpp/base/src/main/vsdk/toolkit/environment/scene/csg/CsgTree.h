#ifndef __CSG_TREE__
#define __CSG_TREE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperandView.h"

// An application-built ordered node. Operands are borrowed and must remain
// alive. addOperand rejects cycles visible through the current expression graph.
// A nested tree is identity-placed; evaluators and ownership are separate.
class CsgTree : public CsgExpression, public CsgOperandView {
private:
    CsgOperation operation;
    /// ARENA: operands of the CSG tree, in the `nodes` and `operands` tables of `CsgBody` or owned
    /// by the program that builds the tree.
    java::ArrayList<const CsgOperandView*> operands;
    long long structureVersion;
    bool canAttach(const CsgOperandView& operand) const;
    CsgTree(const CsgTree&) = delete;
    CsgTree& operator=(const CsgTree&) = delete;
public:
    explicit CsgTree(CsgOperation operation);
    ~CsgTree() override;
    CsgOperation getOperation() const override;
    long int getOperandCount() const override;
    /// BORROW (return): element of `operands`; never deleted by the caller.
    const CsgOperandView* getOperand(long int index) const override;
    bool addOperand(const CsgOperandView& operand);
    // Replaces the operation (e.g. a De Morgan complement); a structure edit.
    void setOperation(CsgOperation value);
    bool isSameSolid(const CsgOperandView& other) const override;
    /// BORROW (return): geometry of the viewed body, or null for a nested expression; valid while
    /// the operand lives; never deleted by the caller.
    const Geometry* getGeometry() const override;
    Matrix4x4d getAffinePlacement() const override;
    AffinePlacementStatus queryAffinePlacement(Matrix4x4d& forward, Matrix4x4d& inverse) const override;
    /// BORROW (return): nested expression, or null for a leaf; valid while the operand lives; never
    /// deleted by the caller.
    const CsgExpression* getChildExpression() const override;
    bool isStructuralTraversalSafe() const override;
    bool queryStructureVersion(long long& version) const override;
    bool queryModificationVersion(long long& version) const override;
};
#endif
