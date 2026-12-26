#ifndef __SKETCHPAD_TEST_SPACE__
#define __SKETCHPAD_TEST_SPACE__

#include <cmath>

#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintEvaluator.h"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintType.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadButton.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadSession.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadCommands3.h"

/**
A session with a picture in space, and short forms of what the pen does in its
views.
*/
class SketchpadTestSpace {
  public:
    typedef SketchpadButton B;
    typedef SketchpadConstraintType T;
    typedef SketchpadEntityKind K;
    typedef SketchpadView3 V;

    SketchpadSession session;
    SketchpadDocument &document;
    SketchpadCommands3 commands;
    int picture;

    SketchpadTestSpace() : document(session.getDocument()), commands(document)
    {
        picture = document.createPicture("space", true).getId();
        document.selectPicture(picture);
    }

    const SketchpadModel &model() const { return document.getModel(); }
    int point(double x, double y, double z)
    {
        return commands.createPoint(SketchpadPlace3(Vector3Dd(x, y, z))).getId();
    }
    int line(int a, int b) { return commands.createLine(SketchpadPlace3(a), SketchpadPlace3(b)).getId(); }

    void movePen(int view, double x, double y, double z)
    {
        double scopeX = 0.0;
        double scopeY = 0.0;
        ASSERT_TRUE(document.getViewSet().toScope(view, Vector3Dd(x, y, z), scopeX, scopeY));
        session.movePen(scopeX, scopeY, 0);
    }
    SketchpadResult press(int button, int view, double x, double y, double z)
    {
        movePen(view, x, y, z);
        const SketchpadResult result = session.press(button);
        EXPECT_TRUE(result.isOk()) << result.getMessage().c_str();
        return result;
    }
    const SketchpadPick &pick(int view, double x, double y, double z)
    {
        movePen(view, x, y, z);
        return session.getPen().getPick();
    }

    int constrain(int type, int variation, int a, int b, int c = 0, int d = 0)
    {
        java::ArrayList<int> references;
        const int all[] = {a, b, c, d};
        for ( int i = 0; i < 4 && all[i] != 0; i++ ) {
            references.add(all[i]);
        }
        const SketchpadResult result = document.createConstraint(type, references, variation);
        EXPECT_TRUE(result.isOk()) << result.getMessage().c_str();
        return result.getId();
    }
    Vector3Dd at(int id) const
    {
        const SketchpadEntity &entity = *model().get(id);
        return Vector3Dd(entity.getValue(0), entity.getValue(1), entity.getValue(2));
    }
    double error(int id) const { return SketchpadConstraintEvaluator::evaluateError(model(), *model().get(id)); }
    long count(K::Value kind) const { return model().getEntities(document.getCurrentPictureId(), kind).size(); }

    void expectAt(int id, double x, double y, double z) const
    {
        ASSERT_NE(nullptr, model().get(id)) << id;
        EXPECT_NEAR(x, at(id).x(), 1e-9) << id;
        EXPECT_NEAR(y, at(id).y(), 1e-9) << id;
        EXPECT_NEAR(z, at(id).z(), 1e-9) << id;
    }
    void expectValid() const { EXPECT_STREQ("", model().validate().c_str()); }
};

#endif
