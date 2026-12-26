#include <cstdlib>

#include "SketchpadTestSpace.h"

#include "java/io/FileOutputStream.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadCaptureImage.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadSegment3.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadVisibility3.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"

typedef SketchpadButton B;
typedef SketchpadConstraintType T;
typedef SketchpadEntityKind K;
typedef SketchpadView3 V;

static long
countStrokes(const SketchpadDisplayFile &file, int entityId, int view, SketchpadStrokeClass::Value strokeClass)
{
    long count = 0;
    for ( long i = 0; i < file.getStrokes().size(); i++ ) {
        const SketchpadStroke &stroke = file.getStrokes().get(i);
        count += file.getPickedEntity(stroke) == entityId && stroke.getView() == view &&
            stroke.getStrokeClass() == strokeClass ? 1 : 0;
    }
    return count;
}

TEST(SketchpadSpaceViewTest, given_places_when_projectedAndBack_then_areTheSame)
{
    for ( int kind = 0; kind < V::COUNT; kind++ ) {
        // 1. Arrange
        V view(static_cast<V::Kind>(kind));
        view.setCenter(0.7, -0.4);
        const Vector3Dd point(1.25, -0.5, 2.0);
        double u;
        double v;
        double depth;

        // Action
        ASSERT_TRUE(view.project(point, u, v, depth));
        const Vector3Dd back = view.unproject(u, v, depth);

        // Assert
        EXPECT_NEAR(0, back.distance(point), 1e-12) << view.getName();
        EXPECT_NEAR(depth, view.fromImageDepth(view.toImageDepth(depth)), 1e-12);
    }
}

TEST(SketchpadSpaceViewTest, given_aLine_when_displayed_then_itIsInTheFourViewsWithItsTag)
{
    // 1. Arrange
    SketchpadTestSpace s;
    const int line = s.line(s.point(-1, -0.5, 0.25), s.point(1, 0.5, 1.5));

    // Action
    const SketchpadDisplayFile &file = s.session.getDisplayFile();

    // Assert: two separators and a stroke in each view
    ASSERT_EQ(6, file.getStrokes().size());
    EXPECT_EQ(SketchpadStrokeClass::FRAME, file.getStrokes().get(0).getStrokeClass());
    EXPECT_EQ(0, file.getStrokes().get(0).getEntityId());
    for ( int view = 0; view < V::COUNT; view++ ) {
        const SketchpadStroke &stroke = file.getStrokes().get(2 + view);
        EXPECT_EQ(line, stroke.getEntityId());
        EXPECT_EQ(view, stroke.getView());
        EXPECT_EQ(view == V::SIDE || view == V::PERSPECTIVE, stroke.getStartX() > 0.0);
        EXPECT_EQ(view == V::TOP || view == V::PERSPECTIVE, stroke.getStartY() > 0.0);
    }
    // Top over front: the same x
    EXPECT_EQ(file.getStrokes().get(2).getStartX(), file.getStrokes().get(3).getStartX());
    EXPECT_EQ(file.getStrokes().get(2).getEndX(), file.getStrokes().get(3).getEndX());
    EXPECT_EQ(8, file.getPoints().size());

    // Action: only one
    SketchpadViewSet3 viewSet = s.document.getViewSet();
    viewSet.setLayout(V::FRONT);
    s.document.setViewSet(viewSet);

    // Assert
    ASSERT_EQ(1, s.session.getDisplayFile().getStrokes().size());
    EXPECT_NEAR(-1 / 3.5, s.session.getDisplayFile().getStrokes().get(0).getStartX(), 1e-12);
    EXPECT_NEAR(0.25 / 3.5, s.session.getDisplayFile().getStrokes().get(0).getStartY(), 1e-12);
}

TEST(SketchpadSpaceViewTest, given_longLines_when_displayed_then_eachViewCutsThem)
{
    // 1. Arrange: one of the ends is behind the eye of the perspective
    SketchpadTestSpace s;
    s.line(s.point(0, 0, 0), s.point(200, -300, 200));
    s.line(s.point(-50, 0.5, 0), s.point(50, 0.5, 0));

    // Action
    const SketchpadDisplayFile &file = s.session.getDisplayFile();

    // Assert
    long inPerspective = 0;
    for ( long i = 2; i < file.getStrokes().size(); i++ ) {
        const SketchpadStroke &stroke = file.getStrokes().get(i);
        double centerX;
        double centerY;
        double half;
        s.document.getViewSet().getViewport(stroke.getView(), centerX, centerY, half);
        for ( int end = 0; end < 2; end++ ) {
            EXPECT_LE(std::fabs((end == 0 ? stroke.getStartX() : stroke.getEndX()) - centerX), half + 1e-12);
            EXPECT_LE(std::fabs((end == 0 ? stroke.getStartY() : stroke.getEndY()) - centerY), half + 1e-12);
        }
        inPerspective += stroke.getView() == V::PERSPECTIVE ? 1 : 0;
    }
    EXPECT_EQ(2, inPerspective);
}

TEST(SketchpadSpaceViewTest, given_instances_when_displayed_then_areExpandedAndRecursionIsCut)
{
    // 1. Arrange: a master that has inside other picture and itself
    SketchpadTestSpace s;
    s.line(s.point(0, 0, 0), s.point(1, 0, 0));
    const int host = s.document.createPicture("host", true).getId();
    s.document.selectPicture(host);
    const int own = s.line(s.point(0, 0, 0), s.point(0, 0, 1));
    const int instance = s.commands.createInstance(s.picture, Vector3Dd(0, 1, 0), 2.0,
        Vector3Dd(0, 0, 0.5 * java::Math::PI)).getId();
    const int recursive = s.commands.createInstance(host, Vector3Dd(1, 1, 1), 0.5, Vector3Dd(0, 0, 0)).getId();
    ASSERT_NE(0, recursive);

    // Action
    const SketchpadDisplayFile &file = s.session.getDisplayFile();

    // Assert: x of the master goes to y, twice as long
    EXPECT_EQ(1, countStrokes(file, instance, V::SIDE, SketchpadStrokeClass::NORMAL));
    EXPECT_EQ(0, countStrokes(file, recursive, V::SIDE, SketchpadStrokeClass::NORMAL));
    EXPECT_EQ(1, countStrokes(file, own, V::SIDE, SketchpadStrokeClass::NORMAL));
    EXPECT_EQ(instance, s.pick(V::SIDE, 0, 2.9, 0).getEntityId());
    EXPECT_EQ(0, s.pick(V::SIDE, 0, 3.3, 0).getEntityId());

    // Action: as frames
    SketchpadDisplayOptions options = s.document.getDisplayOptions();
    options.setExpandingInstances(false);
    s.document.setDisplayOptions(options);
    EXPECT_EQ(12, countStrokes(s.session.getDisplayFile(), instance, V::PERSPECTIVE, SketchpadStrokeClass::FRAME));
}

TEST(SketchpadSpaceViewTest, given_overlappedLines_when_picked_then_theNearestToTheEyeIsFirst)
{
    // 1. Arrange: the same line at two heights, the lower one is older
    SketchpadTestSpace s;
    const int low = s.line(s.point(-1, 0, 0), s.point(1, 0, 0));
    const int high = s.line(s.point(-1, 0, 2), s.point(1, 0, 2));

    // Action
    const SketchpadPick top = s.pick(V::TOP, 0.2, 0, 0);

    // Assert
    EXPECT_EQ(high, top.getEntityId());
    EXPECT_EQ(V::TOP, top.getView());
    EXPECT_NEAR(-2, top.getDepth(), 1e-12);
    ASSERT_EQ(2, top.getCandidates().size());
    EXPECT_EQ(low, top.getCandidates().get(1));
    EXPECT_NEAR(0, top.getCandidateDepth(1), 1e-12);
    EXPECT_EQ(low, s.pick(V::FRONT, 0.2, 0, 0).getEntityId());
    const SketchpadPick space = s.pick(V::PERSPECTIVE, 0.2, 0, 2);
    EXPECT_EQ(high, space.getEntityId());
    EXPECT_NEAR(s.document.getViewSet().getView(V::PERSPECTIVE).getEye().subtract(Vector3Dd(0.2, 0, 2)).dotProduct(
        s.document.getViewSet().getView(V::PERSPECTIVE).getEye().multiply(1.0 / 12.0)), space.getDepth(), 1e-6);

    // Action: with the pen the second one can be taken
    s.movePen(V::TOP, 0.2, 0, 0);
    ASSERT_TRUE(s.session.getPen().choose(1).isOk());
    s.session.press(B::DELETE_ENTITY);
    EXPECT_EQ(nullptr, s.model().get(low));
    EXPECT_NE(nullptr, s.model().get(high));
    EXPECT_EQ(SketchpadResult::NOTHING_POINTED, s.session.getPen().choose(7).getCode());
}

/** Says that everything over z = 1 is visible */
class SketchpadTestVisibility : public SketchpadVisibility3 {
  public:
    int calls;

    SketchpadTestVisibility() : calls(0) {}
    bool classify(const SketchpadModel &model, int pictureId, const SketchpadView3 &,
        java::ArrayList<SketchpadSegment3> &outSegments) override
    {
        calls++;
        const java::ArrayList<int> lines = model.getEntities(pictureId, K::LINE3);
        for ( long i = 0; i < lines.size(); i++ ) {
            const SketchpadEntity &a = *model.get(model.get(lines.get(i))->getReference(0));
            const SketchpadEntity &b = *model.get(model.get(lines.get(i))->getReference(1));
            outSegments.add(SketchpadSegment3(Vector3Dd(a.getX(), a.getY(), a.getZ()),
                Vector3Dd(b.getX(), b.getY(), b.getZ()), lines.get(i), java::ArrayList<int>(), a.getZ() > 1));
        }
        return true;
    }
};

TEST(SketchpadSpaceViewTest, given_hiddenLines_when_presentationChanges_then_theyCanStillBePicked)
{
    // 1. Arrange
    SketchpadTestSpace s;
    SketchpadTestVisibility visibility;
    const int low = s.line(s.point(-1, 1, 0), s.point(1, 1, 0));
    const int high = s.line(s.point(-1, 0, 2), s.point(1, 0, 2));
    s.session.setVisibility(&visibility);
    const java::String before = JsonWriter::toString(SketchpadPersistence::writeModel(s.model()));
    EXPECT_EQ(1, countStrokes(s.session.getDisplayFile(), low, V::TOP, SketchpadStrokeClass::NORMAL));
    EXPECT_EQ(0, visibility.calls);

    // Action
    SketchpadViewSet3 viewSet = s.document.getViewSet();
    viewSet.setPresentation(V::TOP, SketchpadPresentation3::VISIBLE_LINES);
    viewSet.setPresentation(V::PERSPECTIVE, SketchpadPresentation3::DASHED_HIDDEN);
    s.document.setViewSet(viewSet);
    const SketchpadDisplayFile &file = s.session.getDisplayFile();

    // Assert
    EXPECT_EQ(2, visibility.calls);
    EXPECT_EQ(0, countStrokes(file, low, V::TOP, SketchpadStrokeClass::NORMAL));
    EXPECT_EQ(0, countStrokes(file, low, V::TOP, SketchpadStrokeClass::HIDDEN));
    EXPECT_EQ(1, countStrokes(file, high, V::TOP, SketchpadStrokeClass::NORMAL));
    EXPECT_EQ(1, countStrokes(file, low, V::FRONT, SketchpadStrokeClass::NORMAL));
    EXPECT_GT(countStrokes(file, low, V::PERSPECTIVE, SketchpadStrokeClass::HIDDEN), 3);
    const SketchpadPick pick = s.pick(V::TOP, 0, 1, 0);
    EXPECT_EQ(low, pick.getEntityId());
    EXPECT_TRUE(pick.isCandidateHidden(0));
    EXPECT_STREQ(before.c_str(), JsonWriter::toString(SketchpadPersistence::writeModel(s.model())).c_str());
    s.session.setVisibility(nullptr);
    EXPECT_EQ(1, countStrokes(s.session.getDisplayFile(), low, V::TOP, SketchpadStrokeClass::NORMAL));
}

TEST(SketchpadSpaceViewTest, given_knobs_when_turned_then_onlyTheViewUnderThePenChanges)
{
    // 1. Arrange
    SketchpadTestSpace s;
    const int a = s.point(1, 0.5, 0.25);
    const SketchpadViewSet3 before = s.document.getViewSet();
    double x0;
    double y0;
    double x1;
    double y1;

    // Action and assert: the place of the zoom does not move
    s.document.getViewSet().toScope(V::FRONT, s.at(a), x0, y0);
    s.session.zoomWindow(-1, x0, y0);
    s.document.getViewSet().toScope(V::FRONT, s.at(a), x1, y1);
    EXPECT_NEAR(x0, x1, 1e-12);
    EXPECT_NEAR(y0, y1, 1e-12);
    EXPECT_NEAR(3.5 * std::exp(-1.0), s.document.getViewSet().getView(V::FRONT).getHalfSize(), 1e-12);
    EXPECT_EQ(before.getView(V::TOP).getHalfSize(), s.document.getViewSet().getView(V::TOP).getHalfSize());
    s.movePen(V::TOP, 0, 0, 0);
    s.session.moveWindow(0.49, 0);
    EXPECT_NEAR(3.5, s.document.getViewSet().getView(V::TOP).getCenterU(), 1e-12);
    EXPECT_EQ(0, s.document.getViewSet().getView(V::SIDE).getCenterU());

    // The convergence keeps the size of what is looked at
    s.session.changeConvergence(0.5);
    const SketchpadView3 &perspective = s.document.getViewSet().getView(V::PERSPECTIVE);
    EXPECT_NEAR(0.3 * 12.0, perspective.getHalfAperture() * perspective.getDistance(), 1e-12);
    EXPECT_LT(perspective.getDistance(), 12.0);
    s.session.turnView(4.0, 5.0);
    EXPECT_NEAR(0.5 * java::Math::PI, s.document.getViewSet().getView(V::PERSPECTIVE).getElevation(), 1e-12);
    s.expectAt(a, 1, 0.5, 0.25);

    // Everything is seen
    s.point(40, -30, 90);
    s.session.showAll();
    EXPECT_EQ(8, s.session.getDisplayFile().getPoints().size());
}

TEST(SketchpadSpaceViewTest, given_viewsAndPlanes_when_savedAndLoaded_then_areTheSame)
{
    // 1. Arrange
    SketchpadTestSpace s;
    s.line(s.point(-1, 0.1, 0), s.point(1, 0.3, 1));
    SketchpadViewSet3 viewSet = s.document.getViewSet();
    viewSet.setLayout(V::SIDE);
    viewSet.setWorkPlane(V::FRONT, 0.1);
    viewSet.setPresentation(V::SIDE, SketchpadPresentation3::DASHED_HIDDEN);
    viewSet.zoom(V::SIDE, 0.3, 0.1, 0.2);
    viewSet.turn(0.7, -0.2);
    viewSet.converge(0.4);
    s.document.setViewSet(viewSet);
    const jackson::databind::JsonNode tree = SketchpadPersistence::writeDocument(s.document);

    // Action
    SketchpadSession other;
    ASSERT_TRUE(SketchpadPersistence::readDocument(tree, other.getDocument()).isOk());

    // Assert
    EXPECT_STREQ(JsonWriter::toString(tree).c_str(),
        JsonWriter::toString(SketchpadPersistence::writeDocument(other.getDocument())).c_str());
    EXPECT_STREQ(s.session.getDisplayFile().toText().c_str(), other.getDisplayFile().toText().c_str());
    EXPECT_EQ(0.1, other.getDocument().getViewSet().getWorkPlane(V::FRONT));

    // A file from before the views
    jackson::databind::JsonNode old = tree;
    jackson::databind::JsonNode view = jackson::databind::JsonNode::newObject();
    view.put("picture", tree.path("view").path("picture"));
    old.put("view", view);
    ASSERT_TRUE(SketchpadPersistence::readDocument(old, other.getDocument()).isOk());
    EXPECT_EQ(SketchpadViewSet3::FOUR_VIEWS, other.getDocument().getViewSet().getLayout());
}

TEST(SketchpadSpaceViewTest, given_constraintsAndNumbers_when_shown_then_theyAreInEachView)
{
    // 1. Arrange
    SketchpadTestSpace s;
    const int a = s.point(-2, -1, 0);
    const int b = s.point(1, -1, 0.5);
    const int c = s.point(-1, 2, 1);
    const int d = s.point(2, 1.5, 2);
    s.line(a, b);
    s.line(c, d);
    const int scalar = s.commands.createDistance(a, b).getId();
    const int parallel = s.constrain(T::PARALLEL_OR_PERPENDICULAR3, 0, a, b, c, d);
    const long hidden = s.session.getDisplayFile().getStrokes().size();

    // Action
    SketchpadDisplayOptions options = s.document.getDisplayOptions();
    options.setShowingConstraints(true);
    s.document.setDisplayOptions(options);
    const SketchpadDisplayFile &file = s.session.getDisplayFile();

    // Assert
    EXPECT_GT(file.getStrokes().size(), hidden);
    int glyphs[V::COUNT] = {0, 0, 0, 0};
    int digits[V::COUNT] = {0, 0, 0, 0};
    for ( long i = 2; i < file.getStrokes().size(); i++ ) {
        const SketchpadStroke &stroke = file.getStrokes().get(i);
        ASSERT_GE(stroke.getView(), 0);
        glyphs[stroke.getView()] += stroke.getEntityId() == parallel ? 1 : 0;
        digits[stroke.getView()] += stroke.getEntityId() == scalar ? 1 : 0;
    }
    for ( int view = 0; view < V::COUNT; view++ ) {
        EXPECT_GT(glyphs[view], 0) << view;
        EXPECT_GT(digits[view], 0) << view;
    }
    if ( getenv("SKETCHPAD_CAPTURE") != nullptr ) {
        const java::String path = java::String(getenv("SKETCHPAD_CAPTURE")) + "/constraints3.png";
        java::FileOutputStream image(path.c_str());
        SketchpadCaptureImage::writePng(file, 900, image);
    }
    EXPECT_TRUE(s.document.deleteEntity(parallel).isOk());
    s.expectValid();
}
