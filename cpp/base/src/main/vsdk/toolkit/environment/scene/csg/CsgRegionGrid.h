//= References:                                                             =
//= [BARB2025] Barbier, Wilhem, Sanchez, Mathieu, Paris, Axel, Michel,      =
//=     Elie, Lambert, Thibaud, Boubekeur, Tamy, Paulin, Mathias and        =
//=     Thonat, Theo. "Lipschitz Pruning: Hierarchical Simplification of    =
//=     Primitive-Based SDFs", Computer Graphics Forum 44(2), Eurographics  =
//=     2025, 2025.                                                         =
//=     PDF: doc/references/[BARB2025]_*.pdf                                =

#ifndef __CSG_REGION_GRID__
#define __CSG_REGION_GRID__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class CsgExpression;
class CsgOperandView;
class GeometryBounds;
class Ray;

/**
The signed distance of a CSG expression, with a smaller expression for each
cell of a grid around the solid: [BARB2025], sections 3.4 to 3.6.

- Pruning: an operator whose operands differ in the whole cell by more than what
  they change in it gives always the same operand. It is replaced by that one,
  and the other is forgotten. The value does not change.
- Hierarchy: each cell of a level is divided in 4 x 4 x 4, and its smaller
  expression is where those start.
- Far field: a cell that is far from the surface has only a number, a distance
  that no point of the cell has less than. The value is smaller than that of the
  expression, but it is still a bound with the right side.

The expressions are postfix code: a number from 0 on is a leaf, in the order of
the expression, and a negative one an operator.

Departures from the paper:
- The paper asks for functions that change by no more than the distance between
  two points, and tests the difference at the center. Here each operand has an
  interval of values in the cell, because the distances of some solids are found
  with a relative error (`Geometry::getSignedDistanceSpread`). For the other
  ones the test is the same.
- The operators have no blending radius: Vitral has no smooth ones.
- One traversal does the work of the two of the paper: in postfix code the
  operand that does not count is the end of the output, or just before it.
- A cell of the far field is not divided any more.
- The far field is not used if the distance is convex: it would not be any more,
  and some methods need it.
- Outside the grid the distance to its box serves as far field.
- At most 64 cells by axis; in the paper, up to 256. The processor builds it.

The operands are borrowed: they, and the expression, must live and stay the same
while the grid is used. The queries can be made by several threads.
*/
class CsgRegionGrid {
  public:
    static const int UNION = -1;
    static const int INTERSECTION = -2;
    static const int DIFFERENCE = -3;
    /** Changes the sign of the last value: what is left of a difference without its first operand */
    static const int COMPLEMENT = -4;

    /** Divisions of each axis of a cell, from one level to the next */
    static const int DIVISIONS = 4;
    static const int MAXIMUM_LEVELS = 3;
    /** Operands that wait in the evaluation of the code */
    static const int MAXIMUM_DEPTH = 32;

  private:
    /** Limits of an operand in a cell, and where its code starts in the output */
    struct Range {
        double low;
        double high;
        int start;
    };

    /// ARENA: leaves of the expression, in the tables of `CsgBody`.
    java::ArrayList<const CsgOperandView*> leaves;
    java::ArrayList<double> spreads; // Of the leaves
    // Expressions, each one after its size. The first one is the complete one
    java::ArrayList<int> codes;
    // By x, then y, then z: a position in `codes`, or -1 - i for the constant i
    java::ArrayList<int> cells;
    java::ArrayList<double> constants;
    int size[3];
    double minimum[3];
    double cellSize;
    double cellRadius;
    int levels;
    bool convex;

    CsgRegionGrid();
    CsgRegionGrid(const CsgRegionGrid&) = delete;
    CsgRegionGrid& operator=(const CsgRegionGrid&) = delete;

    bool compile(const CsgExpression& expression, int depth);
    void build(const GeometryBounds& bounds, int wantedLevels);
    void divide();
    int pruneCell(int code, const Vector3Dd& center, int& inoutLastCode);
    Range rangeInCell(int leaf, const Vector3Dd& center) const;
    double evaluate(int code, const Vector3Dd& point) const;
    double evaluateAdvance(int code, const Ray& ray, double t, double length) const;
    double distanceToBox(const Vector3Dd& point) const;
    double distanceAlongRayToBox(const Ray& ray, double t) const;
    double distanceToCellExit(const Ray& ray, double t, int cell) const;

  public:
    /**
    @param bounds a box of the solid, in the coordinates of the expression
    @param levels from 1 to `MAXIMUM_LEVELS`: 4, 16 or 64 cells in the longest
    side of the box. There are less if the coordinates are so large that single
    precision would not know in which cell a point is
    @return a new grid, or null if the solid has no signed distance or no finite
    box, or its expression is too deep
    */
    /// OWN (return): new object; the caller deletes it.
    static CsgRegionGrid* create(const CsgExpression& expression, const GeometryBounds& bounds, int levels);

    /** `CsgTree::signedDistance`, or a bound of it */
    double signedDistance(const Vector3Dd& point) const;

    /**
    `CsgTree::signedAdvance`. An expression is only valid in its cell, so the
    ray goes from cell to cell.
    */
    double signedAdvance(const Ray& ray, double t, double length) const;

    /** @return the cell of a point, or -1 outside the grid */
    int cellAt(const Vector3Dd& point) const;

    int getLevels() const { return levels; }
    bool isConvex() const { return convex; }
    int getSize(int axis) const { return size[axis]; }
    Vector3Dd getMinimum() const { return Vector3Dd(minimum[0], minimum[1], minimum[2]); }
    double getCellSize() const { return cellSize; }
    /** @return the radius of a ball that contains a cell, a little larger than needed */
    double getCellRadius() const { return cellRadius; }
    int getNumberOfLeaves() const;
    const java::ArrayList<int>& getCells() const { return cells; }
    const java::ArrayList<int>& getCodes() const { return codes; }
    const java::ArrayList<double>& getConstants() const { return constants; }

    /** @return the leaves in the expression of a cell: 0 in the far field */
    int countLeaves(int cell) const;
    /** @return the mean of `countLeaves` in the cells that are not of the far field, or 0 without them */
    double getMeanLeaves() const;
};

#endif
