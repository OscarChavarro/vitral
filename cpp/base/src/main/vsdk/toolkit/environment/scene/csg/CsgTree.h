//= References:                                                             =
//= [HART1996a] Hart, John C. "Sphere Tracing: A Geometric Method for the   =
//=     Antialiased Ray Tracing of Implicit Surfaces", The Visual           =
//=     Computer 12, 1996.                                                  =
//=     PDF: doc/references/[HART1996a]_*.pdf                               =
//= [GALI2020] Galin, Eric, Guerin, Eric, Paris, Axel and Peytavie, Adrien. =
//=     "Segment Tracing Using Local Lipschitz Bounds", Computer Graphics   =
//=     Forum 39(2), Eurographics 2020, 2020.                               =
//=     PDF: doc/references/[GALI2020]_*.pdf                                =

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
    // Of the combined solid; it needs those of all the operands ([HART1996a], section 2.5)
    SignedDistanceQuality getSignedDistanceQuality() const override;
    double signedDistance(const Vector3Dd& point) const override;
    bool isSignedDistanceConvex() const override;
    // The largest one of the operands
    double getSignedDistanceSpread() const override;
    // The operators of the distance, on the advances of the operands: in that
    // part of the ray no operand changes its side. [GALI2020], section 4.2,
    // combines the fields, and takes the largest bound of the slopes; an
    // operand far from its surface but steep would then shorten the steps of
    // the others.
    double signedAdvance(const Ray& ray, double t, double length) const override;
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
