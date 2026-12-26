#include <cmath>

#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadAppelBackend.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadAppelFrame.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadRobertsOracle.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidBuilder.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidConverter.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidDrawing.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidProjection.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidScene.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadViewCamera.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadVisibilityComparison.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadVisibilityWorker.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/render/ClipSpaceLineProjector.h"

typedef SketchpadSolidBuilder B;
typedef SketchpadSolidLineClass L;
typedef SketchpadVisibilityDifference D;

namespace {

SketchpadView3
viewOf(int kind)
{
    SketchpadView3 view(static_cast<SketchpadView3::Kind>(kind));
    if ( !view.isPerspective() ) {
        view.setCenter(0.2, 0.4);
    }
    return view;
}

/** A space picture, and the two algorithms on it */
class SolidDrawing {
  public:
    SketchpadModel model;
    int picture;
    SketchpadSolidScene scene;
    java::ArrayList<SketchpadEdgeVisibility> roberts;
    java::ArrayList<SketchpadEdgeVisibility> appel;
    SketchpadVisibilityComparison comparison;
    SketchpadAppelBackend backend;

    SolidDrawing() { picture = model.createPicture("space", true); }

    int box(double x, double y, double z, double width, double depth, double height)
    {
        const SketchpadResult result = B::createBox(model, picture, Vector3Dd(x, y, z), width, depth, height);
        EXPECT_TRUE(result.isOk()) << result.getMessage().c_str();
        return result.getId();
    }

    void collect()
    {
        scene.clear();
        scene.addPicture(model, picture);
        EXPECT_TRUE(scene.getProblems().isEmpty());
    }

    void compare(const SketchpadView3 &view, bool raw = false)
    {
        const SketchpadSolidCheck check = SketchpadRobertsOracle::compute(scene.getSolids(), view, roberts);
        ASSERT_TRUE(check.isOk()) << check.getMessage().c_str();
        const SketchpadResult result = backend.compute(scene.getSolids(), view, appel, raw);
        ASSERT_TRUE(result.isOk()) << result.getMessage().c_str();
        comparison.compare(scene.getSolids(), view, roberts, appel);
    }

    std::string text() const { return comparison.getText(scene.getSolids()).c_str(); }
};

/** The hull of some faces of random planes around a ball: always convex, without parallel faces */
bool
addRandomConvex(SketchpadModel &model, int picture, java::Random &random, const Vector3Dd &middle, double size)
{
    const int planeCount = 6 + random.nextInt(7);
    java::ArrayList<Vector3Dd> normals;
    java::ArrayList<double> offsets;
    for ( int i = 0; i < planeCount; i++ ) {
        // The first ones are those of a box, so that it is always closed
        Vector3Dd n = i < 6 ? Vector3Dd(i / 2 == 0 ? 1 : 0, i / 2 == 1 ? 1 : 0, i / 2 == 2 ? 1 : 0).multiply(
            i % 2 == 0 ? 1.0 : -1.0) : Vector3Dd(0, 0, 0);
        n = n.add(Vector3Dd(random.nextDouble() - 0.5, random.nextDouble() - 0.5, random.nextDouble() - 0.5).multiply(
            i < 6 ? 0.8 : 2.0));
        normals.add(n.normalized());
        offsets.add(size * (0.6 + 0.4 * random.nextDouble()));
    }
    // Each face: a great square cut by the other planes
    java::ArrayList<Vector3Dd> corners;
    java::ArrayList<int> pointIds;
    java::ArrayList<int> faceIds;
    for ( int i = 0; i < planeCount; i++ ) {
        const Vector3Dd n = normals.get(i);
        const Vector3Dd other = std::fabs(n.x()) < 0.7 ? Vector3Dd(1, 0, 0) : Vector3Dd(0, 1, 0);
        const Vector3Dd u = n.crossProduct(other).normalized();
        const Vector3Dd v = n.crossProduct(u);
        const Vector3Dd c = n.multiply(offsets.get(i));
        java::ArrayList<Vector3Dd> polygon;
        const double far = 50.0 * size;
        polygon.add(c.add(u.multiply(-far)).add(v.multiply(-far)));
        polygon.add(c.add(u.multiply(far)).add(v.multiply(-far)));
        polygon.add(c.add(u.multiply(far)).add(v.multiply(far)));
        polygon.add(c.add(u.multiply(-far)).add(v.multiply(far)));
        for ( int j = 0; j < planeCount && polygon.size() > 0; j++ ) {
            if ( j == i ) {
                continue;
            }
            java::ArrayList<Vector3Dd> rest;
            for ( long k = 0; k < polygon.size(); k++ ) {
                const Vector3Dd a = polygon.get(k);
                const Vector3Dd b = polygon.get((k + 1) % polygon.size());
                const double da = offsets.get(j) - normals.get(j).dotProduct(a);
                const double db = offsets.get(j) - normals.get(j).dotProduct(b);
                if ( da >= 0.0 ) {
                    rest.add(a);
                }
                if ( (da >= 0.0) != (db >= 0.0) ) {
                    rest.add(a.add(b.subtract(a).multiply(da / (da - db))));
                }
            }
            polygon = rest;
        }
        if ( polygon.size() < 3 ) {
            continue;
        }
        java::ArrayList<int> loop;
        for ( long k = 0; k < polygon.size(); k++ ) {
            int id = 0;
            for ( long m = 0; m < corners.size() && id == 0; m++ ) {
                if ( corners.get(m).distance(polygon.get(k)) < 1e-9 * size ) {
                    id = pointIds.get(m);
                }
            }
            if ( id == 0 ) {
                for ( long m = 0; m < corners.size(); m++ ) {
                    if ( corners.get(m).distance(polygon.get(k)) < 1e-3 * size ) {
                        return false;
                    }
                }
                const Vector3Dd p = middle.add(polygon.get(k));
                id = model.addPoint3(picture, p.x(), p.y(), p.z());
                corners.add(polygon.get(k));
                pointIds.add(id);
            }
            loop.add(id);
        }
        SketchpadSolidCheck check;
        const SketchpadResult face = B::createFace(model, picture, loop, check);
        if ( !face.isOk() ) {
            return false;
        }
        faceIds.add(face.getId());
    }
    SketchpadSolidCheck check;
    const SketchpadResult solid = B::createSolid(model, picture, faceIds, false, check);
    EXPECT_TRUE(solid.isOk()) << solid.getMessage().c_str();
    return solid.isOk();
}

/** Hidden part of the edge between two places, found by its ends */
const SketchpadEdgeVisibility *
findEdge(const SolidDrawing &d, const java::ArrayList<SketchpadEdgeVisibility> &edges, int solidId, const Vector3Dd &a,
    const Vector3Dd &b)
{
    for ( long i = 0; i < edges.size(); i++ ) {
        const SketchpadPolyhedron &solid = d.scene.getSolids().get(edges.get(i).getSolid());
        const SketchpadSolidEdge &edge = solid.getEdges().get(edges.get(i).getEdge());
        const Vector3Dd &start = solid.getStart(edge);
        const Vector3Dd &end = solid.getEnd(edge);
        if ( solid.getSolidId() == solidId && ((start.distance(a) < 1e-9 && end.distance(b) < 1e-9) ||
            (start.distance(b) < 1e-9 && end.distance(a) < 1e-9)) ) {
            return &edges.get(i);
        }
    }
    return nullptr;
}

int
countClass(const SketchpadSolidDrawing &drawing, L::Value lineClass)
{
    int count = 0;
    for ( long i = 0; i < drawing.getSegments().size(); i++ ) {
        count += drawing.getSegments().get(i).getLineClass() == lineClass ? 1 : 0;
    }
    return count;
}

}

TEST(SketchpadVisibilityTest, given_theFourViews_when_theirCamerasProject_then_thePlacesAreTheSame)
{
    // 1. Arrange
    java::Random random(4);
    for ( int kind = 0; kind < SketchpadView3::COUNT; kind++ ) {
        SketchpadView3 view = viewOf(kind);
        view.setHalfSize(2.5);
        view.setTarget(Vector3Dd(0.3, -0.2, 0.5));
        view.setOrientation(0.7, -0.6);
        view.setDistance(9.0);
        Camera camera;
        SketchpadViewCamera::configure(view, 40.0, camera);
        const ClipSpaceLineProjector projector(&camera);
        int inside = 0;
        for ( int i = 0; i < 200; i++ ) {
            const Vector3Dd p(6.0 * random.nextDouble() - 3.0, 6.0 * random.nextDouble() - 3.0,
                6.0 * random.nextDouble() - 3.0);
            double u;
            double v;
            double depth;
            ASSERT_TRUE(view.project(p, u, v, depth));

            // Action
            Calligraphic2DBuffer buffer;
            const bool seen = projector.addPoint(&buffer, p);

            // Assert
            EXPECT_EQ(std::fabs(u) <= 1.0 && std::fabs(v) <= 1.0, seen);
            if ( seen ) {
                double at[4];
                buffer.get2DLine(0, at[0], at[1], at[2], at[3]);
                EXPECT_NEAR(u, at[0], 1e-12);
                EXPECT_NEAR(v, at[1], 1e-12);
                inside++;
            }
        }
        EXPECT_GT(inside, 20);
    }
}

TEST(SketchpadVisibilityTest, given_theSpaceOfTheRenderer_when_pointsGoToIt_then_pictureParameterAndOrderStay)
{
    // 1. Arrange
    java::Random random(5);
    SolidDrawing d;
    d.box(0, 0, -1, 4, 4, 4);
    d.collect();
    for ( int kind = 0; kind < SketchpadView3::COUNT; kind++ ) {
        const SketchpadView3 view = viewOf(kind);
        const SketchpadAppelFrame frame(view, d.scene.getSolids());
        const SketchpadView3 frameView = frame.getView();
        for ( int i = 0; i < 100; i++ ) {
            Vector3Dd p[2];
            double u[2];
            double v[2];
            double depth[2];
            double frameU[2];
            double frameV[2];
            double frameDepth[2];
            for ( int j = 0; j < 2; j++ ) {
                p[j] = Vector3Dd(4.0 * random.nextDouble() - 2.0, 4.0 * random.nextDouble() - 2.0,
                    4.0 * random.nextDouble() - 1.0);

                // Action
                ASSERT_TRUE(view.project(p[j], u[j], v[j], depth[j]));
                ASSERT_TRUE(frameView.project(frame.transform(p[j]), frameU[j], frameV[j], frameDepth[j]));

                // Assert
                EXPECT_NEAR(u[j], frameU[j], 1e-12);
                EXPECT_NEAR(v[j], frameV[j], 1e-12);
            }
            EXPECT_EQ(depth[0] < depth[1], frameDepth[0] < frameDepth[1]);
            const double t = random.nextDouble();
            const Vector3Dd inFrame = frame.transform(p[0]).multiply(1.0 - t).add(frame.transform(p[1]).multiply(t));
            const double s = SketchpadAppelFrame::getParameter(t, frame.getWeight(p[0]), frame.getWeight(p[1]));
            EXPECT_NEAR(0.0, frame.transform(p[0].multiply(1.0 - s).add(p[1].multiply(s))).distance(inFrame), 1e-11);
        }
    }
}

TEST(SketchpadVisibilityTest, given_oneBox_when_seen_then_itsBackEdgesAreHidden)
{
    // 1. Arrange
    SolidDrawing d;
    const int id = d.box(0, 0, 0, 2, 2, 2);
    d.collect();
    SketchpadSolidDrawing drawing;

    // Action
    d.compare(viewOf(SketchpadView3::PERSPECTIVE));
    drawing.build(d.scene, viewOf(SketchpadView3::PERSPECTIVE), d.appel, true);

    // Assert: 3 faces seen, 6 edges of contour, 3 between seen faces, 3 behind
    EXPECT_TRUE(d.comparison.getDifferences().isEmpty()) << d.text();
    EXPECT_EQ(6, countClass(drawing, L::CONTOUR));
    EXPECT_EQ(3, countClass(drawing, L::VISIBLE));
    EXPECT_EQ(3, countClass(drawing, L::HIDDEN));
    for ( long i = 0; i < drawing.getSegments().size(); i++ ) {
        const SketchpadSolidSegment &segment = drawing.getSegments().get(i);
        EXPECT_EQ(id, segment.getSolidId());
        EXPECT_TRUE(d.model.isKind(segment.getEntityId(), SketchpadEntityKind::LINE3));
        EXPECT_EQ(d.model.get(segment.getLineId())->getReference(0), segment.getStartPointId());
        EXPECT_NEAR(0.0, segment.getStart(), 1e-9);
        EXPECT_NEAR(1.0, segment.getEnd(), 1e-9);
    }
}

TEST(SketchpadVisibilityTest, given_theTopViewOfABox_when_seen_then_theFacesOnEdgeGiveNoRepeatedLines)
{
    // 1. Arrange
    SolidDrawing d;
    d.box(0, 0, 0, 2, 2, 2);
    d.collect();
    SketchpadSolidDrawing drawing;

    // Action
    d.compare(viewOf(SketchpadView3::TOP));
    drawing.build(d.scene, viewOf(SketchpadView3::TOP), d.appel, false);

    // Assert
    EXPECT_TRUE(d.comparison.getDifferences().isEmpty()) << d.text();
    EXPECT_EQ(4, drawing.getSegments().size());
    EXPECT_EQ(4, countClass(drawing, L::CONTOUR));

    // What the renderer says has the edges of the bottom, and it is explained
    d.compare(viewOf(SketchpadView3::TOP), true);
    EXPECT_EQ(0, d.comparison.getCount(D::BUG)) << d.text();
    EXPECT_EQ(d.comparison.getDifferences().size(),
        d.comparison.getCount(D::FACE_ON_EDGE) + d.comparison.getCount(D::CONTOUR_CLASS));
}

TEST(SketchpadVisibilityTest, given_twoBoxes_when_oneHidesPartOfOther_then_theIntervalIsTheExactOne)
{
    // 1. Arrange: in the front view the near box covers x > 0 of the far one
    SolidDrawing d;
    const int farId = d.box(0, 3, 0, 4, 1, 1);
    d.box(2, 0, -1, 4, 1, 3);
    d.collect();
    SketchpadView3 front(SketchpadView3::FRONT);
    SketchpadView3 perspective(SketchpadView3::PERSPECTIVE);
    // Eye in (0, -10, 0.5)
    perspective.setTarget(Vector3Dd(0, 0, 0.5));
    perspective.setOrientation(-1.5707963267948966, 0.0);
    perspective.setDistance(10.0);
    const Vector3Dd a(-2, 2.5, 1);
    const Vector3Dd b(2, 2.5, 1);

    // Action
    d.compare(front);
    const SketchpadIntervalSet inFront = findEdge(d, d.roberts, farId, a, b)->getHidden();
    const SketchpadIntervalSet inFrontAppel = findEdge(d, d.appel, farId, a, b)->getHidden();
    EXPECT_TRUE(d.comparison.getDifferences().isEmpty()) << d.text();
    d.compare(perspective);
    const SketchpadIntervalSet inPerspective = findEdge(d, d.roberts, farId, a, b)->getHidden();

    // Assert
    EXPECT_TRUE(d.comparison.getDifferences().isEmpty()) << d.text();
    ASSERT_EQ(1, inFront.getIntervals().size());
    EXPECT_NEAR(0.5, inFront.getIntervals().get(0).getStart(), 1e-12);
    EXPECT_NEAR(1.0, inFront.getIntervals().get(0).getEnd(), 1e-12);
    ASSERT_EQ(1, inFrontAppel.getIntervals().size());
    EXPECT_NEAR(0.5, inFrontAppel.getIntervals().get(0).getStart(), 1e-9);
    ASSERT_EQ(1, inPerspective.getIntervals().size());
    EXPECT_NEAR(0.5, inPerspective.getIntervals().get(0).getStart(), 1e-12);
}

TEST(SketchpadVisibilityTest, given_modulesThatTouchOrShareAPlane_when_compared_then_thePolicyIsTheSame)
{
    // 1. Arrange: a stack, two side by side, one box twice, and one that
    // goes through other
    for ( int scene = 0; scene < 4; scene++ ) {
        SolidDrawing d;
        d.box(0, 0, 0, 2, 2, 1);
        const int upperId = scene == 0 ? d.box(0, 0, 1, 1, 1, 1) : (scene == 1 ? d.box(2, 0, 0, 2, 2, 1) :
            (scene == 2 ? d.box(0, 0, 0, 2, 2, 1) : d.box(0, 0, 0.25, 4, 0.5, 0.5)));
        d.collect();
        for ( int kind = 0; kind < SketchpadView3::COUNT; kind++ ) {
            // Action
            d.compare(viewOf(kind));

            // Assert
            EXPECT_TRUE(d.comparison.getDifferences().isEmpty()) << "scene " << scene << " view " << kind << "\n" <<
                d.text();
        }
        if ( scene == 0 ) {
            // The edge that lies on the face of the other box is seen
            const SketchpadEdgeVisibility *edgeRef = findEdge(d, d.appel, upperId, Vector3Dd(-0.5, -0.5, 1),
                Vector3Dd(0.5, -0.5, 1));
            ASSERT_NE(nullptr, edgeRef);
            EXPECT_TRUE(edgeRef->getHidden().isEmpty());
        }
        if ( scene == 3 ) {
            // The bar is hidden while it is inside, and seen when it goes out
            SketchpadView3 view(SketchpadView3::PERSPECTIVE);
            view.setOrientation(0.3, 0.4);
            d.compare(view);
            EXPECT_TRUE(d.comparison.getDifferences().isEmpty()) << d.text();
            const SketchpadEdgeVisibility *edgeRef = findEdge(d, d.appel, upperId, Vector3Dd(-2, -0.25, 0.75),
                Vector3Dd(2, -0.25, 0.75));
            ASSERT_NE(nullptr, edgeRef);
            EXPECT_GT(edgeRef->getVisible().getLength(), 0.2);
            EXPECT_GT(edgeRef->getHidden().getLength(), 0.5);
        }
    }
}

TEST(SketchpadVisibilityTest, given_theChairAndTheHouse_when_compared_then_thereAreNoDifferences)
{
    for ( int shape = 0; shape < 2; shape++ ) {
        // 1. Arrange
        SolidDrawing d;
        java::ArrayList<int> solids;
        const SketchpadResult result = shape == 0 ?
            B::createChair(d.model, d.picture, Vector3Dd(0, 0, -1), 1.5, 1.6, 1.5, 3.2, solids) :
            B::createHouse(d.model, d.picture, Vector3Dd(0, 0, -1), 3.0, 2.0, 1.5, 2.6, solids);
        ASSERT_TRUE(result.isOk()) << result.getMessage().c_str();
        d.collect();
        for ( int i = 0; i < 40; i++ ) {
            SketchpadView3 view = viewOf(i < 3 ? i : SketchpadView3::PERSPECTIVE);
            view.setOrientation(0.37 * i, 1.2 * std::sin(1.7 * i));

            // Action
            d.compare(view);

            // Assert
            EXPECT_TRUE(d.comparison.getDifferences().isEmpty()) << "view " << i << "\n" << d.text();
        }
    }
}

TEST(SketchpadVisibilityTest, given_aHouse_when_drawn_then_theEavesOfItsTwoModulesAreOneLine)
{
    // 1. Arrange
    SolidDrawing d;
    java::ArrayList<int> solids;
    ASSERT_TRUE(B::createHouse(d.model, d.picture, Vector3Dd(0, 0, 0), 3.0, 2.0, 1.5, 2.6, solids).isOk());
    d.collect();
    SketchpadSolidDrawing drawing;

    // Action
    drawing.build(d.scene, viewOf(SketchpadView3::PERSPECTIVE), d.backend, true);

    // Assert: 12 edges of the walls and 9 of the roof, 4 of them the same
    java::ArrayList<int> lines;
    for ( long i = 0; i < drawing.getSegments().size(); i++ ) {
        const SketchpadSolidSegment &segment = drawing.getSegments().get(i);
        EXPECT_NEAR(0.0, segment.getStart(), 1e-6);
        EXPECT_NEAR(1.0, segment.getEnd(), 1e-6);
        EXPECT_FALSE(lines.contains(segment.getLineId()));
        lines.add(segment.getLineId());
    }
    EXPECT_EQ(17, lines.size());
}

TEST(SketchpadVisibilityTest, given_randomConvexScenes_when_compared_then_everyDifferenceIsExplained)
{
    // 1. Arrange
    const int SCENES = 300;
    java::Random random(1963);
    int edges = 0;
    double hidden = 0.0;
    double different = 0.0;
    for ( int s = 0; s < SCENES; s++ ) {
        SolidDrawing d;
        const int solidCount = 2 + random.nextInt(4);
        for ( int i = 0; i < solidCount; i++ ) {
            const Vector3Dd middle(4.0 * random.nextDouble() - 2.0, 4.0 * random.nextDouble() - 2.0,
                4.0 * random.nextDouble() - 2.0);
            const SketchpadModel before = d.model;
            if ( !addRandomConvex(d.model, d.picture, random, middle, 0.4 + 1.2 * random.nextDouble()) ) {
                d.model = before;
            }
        }
        d.collect();
        for ( int kind = 0; kind < SketchpadView3::COUNT; kind++ ) {
            SketchpadView3 view = viewOf(kind);
            view.setOrientation(6.28 * random.nextDouble(), 2.8 * random.nextDouble() - 1.4);

            // Action
            d.compare(view);

            // Assert
            edges += d.comparison.getEdgeCount();
            for ( long i = 0; i < d.roberts.size(); i++ ) {
                hidden += d.roberts.get(i).getHidden().getLength();
            }
            for ( long i = 0; i < d.comparison.getDifferences().size(); i++ ) {
                const D &difference = d.comparison.getDifferences().get(i);
                EXPECT_EQ(D::GRAZING, difference.getReason()) << "scene " << s << " view " << kind << "\n" << d.text();
                different += difference.getViewLength();
            }
        }
    }
    EXPECT_GT(edges, 50000);
    EXPECT_GT(hidden, 10000.0);
    EXPECT_LT(different, 1e-3);
}

TEST(SketchpadVisibilityTest, given_boxesOnAGrid_when_compared_then_theOnlyDifferencesAreFacesOnEdge)
{
    // 1. Arrange: contacts, common faces and edges, and boxes that cross
    java::Random random(7);
    int onEdge = 0;
    for ( int s = 0; s < 150; s++ ) {
        SolidDrawing d;
        const int solidCount = 2 + random.nextInt(4);
        for ( int i = 0; i < solidCount; i++ ) {
            d.box(random.nextInt(4) - 2, random.nextInt(4) - 2, random.nextInt(4) - 2, 1 + random.nextInt(2),
                1 + random.nextInt(2), 1 + random.nextInt(2));
        }
        d.collect();
        for ( int kind = 0; kind < SketchpadView3::COUNT; kind++ ) {
            // Action
            d.compare(viewOf(kind));

            // Assert
            EXPECT_TRUE(d.comparison.getDifferences().isEmpty()) << "scene " << s << " view " << kind << "\n" <<
                d.text();
            d.compare(viewOf(kind), true);
            EXPECT_EQ(0, d.comparison.getCount(D::BUG) + d.comparison.getCount(D::GRAZING)) << d.text();
            onEdge += d.comparison.getCount(D::FACE_ON_EDGE);
        }
    }
    EXPECT_GT(onEdge, 0);
}

TEST(SketchpadVisibilityTest, given_pointsOfTheEdges_when_theirRaysAreTested_then_theOracleSaysTheSame)
{
    // 1. Arrange
    java::Random random(11);
    int hiddenCount = 0;
    int seenCount = 0;
    for ( int s = 0; s < 40; s++ ) {
        SolidDrawing d;
        for ( int i = 0; i < 4; i++ ) {
            const SketchpadModel before = d.model;
            if ( !addRandomConvex(d.model, d.picture, random, Vector3Dd(3.0 * random.nextDouble() - 1.5,
                3.0 * random.nextDouble() - 1.5, 3.0 * random.nextDouble() - 1.5), 1.0) ) {
                d.model = before;
            }
        }
        d.collect();
        const SketchpadView3 view = viewOf(s % SketchpadView3::COUNT);
        const SketchpadSolidProjection projection(view);

        // Action
        ASSERT_TRUE(SketchpadRobertsOracle::compute(d.scene.getSolids(), view, d.roberts).isOk());

        // Assert
        for ( long i = 0; i < d.roberts.size(); i++ ) {
            const SketchpadEdgeVisibility &edge = d.roberts.get(i);
            const SketchpadPolyhedron &solid = d.scene.getSolids().get(edge.getSolid());
            const Vector3Dd &start = solid.getStart(solid.getEdges().get(edge.getEdge()));
            const Vector3Dd &end = solid.getEnd(solid.getEdges().get(edge.getEdge()));
            const double t = random.nextDouble();
            const Vector3Dd point = start.add(end.subtract(start).multiply(t));
            bool surelyHidden = edge.getLineClass() == L::HIDDEN;
            bool maybeHidden = surelyHidden;
            for ( long j = 0; j < d.scene.getSolids().size(); j++ ) {
                if ( j != edge.getSolid() ) {
                    surelyHidden = surelyHidden || SketchpadRobertsOracle::isHiding(d.scene.getSolids().get(j),
                        projection, point, -1e-7);
                    maybeHidden = maybeHidden || SketchpadRobertsOracle::isHiding(d.scene.getSolids().get(j),
                        projection, point, 1e-7);
                }
            }
            bool hidden = false;
            for ( long j = 0; j < edge.getHidden().getIntervals().size(); j++ ) {
                hidden = hidden || (t >= edge.getHidden().getIntervals().get(j).getStart() &&
                    t <= edge.getHidden().getIntervals().get(j).getEnd());
            }
            if ( surelyHidden == maybeHidden ) {
                EXPECT_EQ(surelyHidden, hidden);
                (hidden ? hiddenCount : seenCount)++;
            }
        }
    }
    EXPECT_GT(hiddenCount, 500);
    EXPECT_GT(seenCount, 500);
}

TEST(SketchpadVisibilityTest, given_aWrongAnswer_when_compared_then_itIsABug)
{
    // 1. Arrange
    SolidDrawing d;
    d.box(0, 3, 0, 4, 1, 1);
    d.box(2, 0, -1, 4, 1, 3);
    d.collect();
    const SketchpadView3 view = viewOf(SketchpadView3::FRONT);
    d.compare(view);
    ASSERT_TRUE(d.comparison.getDifferences().isEmpty());
    int changed = 0;
    for ( long i = 0; i < d.appel.size(); i++ ) {
        if ( d.appel.get(i).getHidden().getLength() < 0.9 ) {
            d.appel.get(i).getHidden().add(0.0, 0.01);
            changed++;
        }
    }

    // Action
    d.comparison.compare(d.scene.getSolids(), view, d.roberts, d.appel);

    // Assert
    EXPECT_GT(changed, 0);
    EXPECT_GT(d.comparison.getCount(D::BUG), 0);
    EXPECT_EQ(d.comparison.getDifferences().size(), d.comparison.getCount(D::BUG));
}

TEST(SketchpadVisibilityTest, given_aConcaveSolid_when_seen_then_onlyAppelTakesIt)
{
    // 1. Arrange: an L, and the same in two convex modules
    SolidDrawing d;
    java::ArrayList<Vector3Dd> profile;
    static const double CORNERS[6][2] = {{0, 0}, {2, 0}, {2, 1}, {1, 1}, {1, 2}, {0, 2}};
    for ( int i = 0; i < 6; i++ ) {
        profile.add(Vector3Dd(CORNERS[i][0], -1, CORNERS[i][1]));
    }
    const SketchpadResult concave = B::createPrism(d.model, d.picture, profile, Vector3Dd(0, 2, 0));
    ASSERT_TRUE(concave.isOk()) << concave.getMessage().c_str();
    d.collect();
    const SketchpadView3 view = viewOf(SketchpadView3::PERSPECTIVE);

    // Action
    const SketchpadSolidCheck roberts = SketchpadRobertsOracle::compute(d.scene.getSolids(), view, d.roberts);
    const SketchpadResult appel = d.backend.compute(d.scene.getSolids(), view, d.appel);

    // Assert
    EXPECT_EQ(SketchpadSolidProblem::NOT_CONVEX, roberts.getProblem());
    ASSERT_TRUE(appel.isOk());
    SolidDrawing modules;
    modules.box(1, 0, 0, 2, 2, 1);
    modules.box(0.5, 0, 1, 1, 2, 1);
    modules.collect();
    modules.compare(view);
    ASSERT_TRUE(modules.comparison.getDifferences().isEmpty()) << modules.text();
    // An edge that the solid hides itself, and that is an edge of a module
    const Vector3Dd a(2, 1, 0);
    const Vector3Dd b(2, 1, 1);
    const SketchpadIntervalSet whole = findEdge(d, d.appel, concave.getId(), a, b)->getHidden();
    const SketchpadIntervalSet part = findEdge(modules, modules.roberts,
        modules.scene.getSolids().get(0).getSolidId(), a, b)->getHidden();
    EXPECT_NEAR(part.getLength(), whole.getLength(), 1e-6);
}

TEST(SketchpadVisibilityTest, given_severalThreads_when_computed_then_theAnswerIsTheSame)
{
    // 1. Arrange
    SolidDrawing d;
    for ( int i = 0; i < 27; i++ ) {
        d.box(i % 3 * 1.1 - 1.1, i / 3 % 3 * 1.2 - 1.2, i / 9 * 1.3 - 1.3, 1, 0.8, 0.9);
    }
    d.collect();
    SketchpadAppelBackend parallel;
    parallel.setNumberOfThreads(4);
    java::ArrayList<SketchpadEdgeVisibility> other;
    const SketchpadView3 view = viewOf(SketchpadView3::PERSPECTIVE);

    // Action
    ASSERT_TRUE(d.backend.compute(d.scene.getSolids(), view, d.appel).isOk());
    ASSERT_TRUE(parallel.compute(d.scene.getSolids(), view, other).isOk());

    // Assert
    ASSERT_EQ(d.appel.size(), other.size());
    for ( long i = 0; i < other.size(); i++ ) {
        const java::ArrayList<SketchpadInterval> &a = d.appel.get(i).getHidden().getIntervals();
        const java::ArrayList<SketchpadInterval> &b = other.get(i).getHidden().getIntervals();
        ASSERT_EQ(a.size(), b.size());
        for ( long j = 0; j < a.size(); j++ ) {
            EXPECT_EQ(a.get(j).getStart(), b.get(j).getStart());
            EXPECT_EQ(a.get(j).getEnd(), b.get(j).getEnd());
        }
    }
}

TEST(SketchpadVisibilityTest, given_aWorker_when_theViewMoves_then_theFrontIsAlwaysACompleteDrawing)
{
    // 1. Arrange
    SolidDrawing d;
    java::ArrayList<int> solids;
    ASSERT_TRUE(B::createChair(d.model, d.picture, Vector3Dd(0, 0, -1), 1.5, 1.6, 1.5, 3.2, solids).isOk());
    d.collect();
    SketchpadVisibilityWorker worker(2);
    SketchpadView3 view = viewOf(SketchpadView3::PERSPECTIVE);
    EXPECT_EQ(-1, worker.getFront().getRevision());
    EXPECT_FALSE(worker.update());
    long last = -1;

    // Action
    for ( int i = 0; i < 200; i++ ) {
        view.setOrientation(0.03 * i, 0.4);
        worker.request(d.scene, view, i % 2 == 0, i);
        // The drawing of the user changes while the thread works
        d.model.get(d.scene.getSolids().get(0).getPointIds().get(0))->setValue(0, 0.001 * i);
        if ( worker.update() ) {
            // Assert
            EXPECT_GT(worker.getFront().getRevision(), last);
            EXPECT_GT(worker.getFront().getSegments().size(), 10);
            last = worker.getFront().getRevision();
        }
    }
    worker.finish();

    // Assert: the last one is that of the last request, and as made here
    EXPECT_FALSE(worker.isBusy());
    EXPECT_EQ(199, worker.getFront().getRevision());
    SketchpadSolidDrawing expected;
    expected.build(d.scene, view, d.backend, false);
    ASSERT_EQ(expected.getSegments().size(), worker.getFront().getSegments().size());
    for ( long i = 0; i < expected.getSegments().size(); i++ ) {
        EXPECT_EQ(expected.getSegments().get(i).getStartU(), worker.getFront().getSegments().get(i).getStartU());
        EXPECT_EQ(expected.getSegments().get(i).getEndV(), worker.getFront().getSegments().get(i).getEndV());
    }
}

TEST(SketchpadVisibilityTest, given_aWorkerWithPendingWork_when_deleted_then_itEnds)
{
    // 1. Arrange
    SolidDrawing d;
    d.box(0, 0, 0, 1, 1, 1);
    d.collect();
    for ( int i = 0; i < 20; i++ ) {
        // Action
        SketchpadVisibilityWorker worker(1);
        worker.request(d.scene, viewOf(i % 4), true, i);
        worker.request(d.scene, viewOf(i % 4), true, i + 1);
    }
    SketchpadVisibilityWorker unused;

    // Assert
    EXPECT_FALSE(unused.isBusy());
}

TEST(SketchpadVisibilityTest, given_theObjectOfAppel_when_imported_then_visibleAndHiddenLinesAreMade)
{
    // 1. Arrange
    SolidDrawing d;
    PolyhedralBoundedSolid *solid = SimpleTestGeometryLibrary::createTestObjectAPPE1967_3();
    const long edgeCount = solid->getEdgesList().size();
    const SketchpadResult result = SketchpadSolidConverter::importBoundedSolid(d.model, d.picture, solid);
    delete solid;
    ASSERT_TRUE(result.isOk()) << result.getMessage().c_str();
    d.collect();
    SketchpadView3 view = viewOf(SketchpadView3::PERSPECTIVE);
    view.setDistance(8.0);
    SketchpadSolidDrawing drawing;

    // Action
    drawing.build(d.scene, view, d.backend, true);

    // Assert
    EXPECT_STREQ("", drawing.getProblem().c_str());
    EXPECT_EQ(edgeCount, d.model.getEntities(d.picture, SketchpadEntityKind::LINE3).size());
    EXPECT_GT(countClass(drawing, L::CONTOUR), 0);
    EXPECT_GT(countClass(drawing, L::VISIBLE), 0);
    EXPECT_GT(countClass(drawing, L::HIDDEN), 0);
    for ( long i = 0; i < drawing.getSegments().size(); i++ ) {
        const SketchpadSolidSegment &segment = drawing.getSegments().get(i);
        EXPECT_TRUE(d.model.isKind(segment.getEntityId(), SketchpadEntityKind::LINE3));
        EXPECT_LE(std::fabs(segment.getStartU()), 1.0 + 1e-9);
        EXPECT_LE(std::fabs(segment.getEndV()), 1.0 + 1e-9);
    }
}
