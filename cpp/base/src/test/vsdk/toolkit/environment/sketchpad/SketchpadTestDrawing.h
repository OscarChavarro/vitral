#ifndef __SKETCHPAD_TEST_DRAWING__
#define __SKETCHPAD_TEST_DRAWING__

#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintType.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"
#include "vsdk/toolkit/environment/sketchpad/solver/SketchpadSolver.h"
#include "vsdk/toolkit/environment/sketchpad/topology/SketchpadTopologyEditor.h"

/**
A model with a picture, and short forms of the operations for the tests.
*/
class SketchpadTestDrawing {
  public:
    typedef SketchpadConstraintType T;
    typedef SketchpadEntityKind K;

    SketchpadModel model;
    int picture;
    SketchpadSolver solver;
    SketchpadSolveReport report;

    SketchpadTestDrawing() { picture = model.createPicture("drawing"); }

    int point(double x, double y) { return model.addPoint(picture, x, y); }
    int line(int a, int b) { return model.addLine(picture, a, b); }

    int constrain(int type, int variation, int a, int b = 0, int c = 0, int d = 0)
    {
        java::ArrayList<int> references;
        const int all[] = {a, b, c, d};
        for ( int i = 0; i < 4 && all[i] != 0; i++ ) {
            references.add(all[i]);
        }
        const SketchpadResult result = SketchpadTopologyEditor::createConstraint(model, picture, type, references,
            variation, SketchpadTopologyEditor::DEFAULT_REFERENCE_ONLY, false);
        EXPECT_TRUE(result.isOk()) << result.getMessage().c_str();
        return result.getId();
    }

    void solve(int heldId = 0)
    {
        java::ArrayList<int> held;
        if ( heldId != 0 ) {
            held.add(heldId);
        }
        solver.solve(model, picture, held, report);
    }

    double x(int id) const { return model.get(id)->getX(); }
    double y(int id) const { return model.get(id)->getY(); }
    double length(int a, int b) const { return std::sqrt((x(a) - x(b)) * (x(a) - x(b)) + (y(a) - y(b)) * (y(a) - y(b))); }
    void expectValid() const { EXPECT_STREQ("", model.validate().c_str()); }
};

#endif
