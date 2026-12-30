#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <math.h>
#include <stdio.h>

#include "java/lang/Exception.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/background/CubeMapBackground.h"
#include "vsdk/toolkit/environment/background/SphereMapBackground.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/surface/BezierPatchSubdivision.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyEvaluator.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitScene.h"

TEST(ReaderMitSceneTest, ClassicPrimitivesRotationAndCubemapAreRead) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
#ifndef VITRAL_WITH_JPEG
    // Without a JPEG decoder the cubemap faces cannot be read.

    // Action / Assert
    EXPECT_THROW(reader.importEnvironment(
        VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/object.ray", &scene), Exception);
    GTEST_SKIP();
#endif

    // Action
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/object.ray", &scene);
    ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();

    // Assert
    ASSERT_EQ(12, bodies.size());
    const Box* cube = vitralTestCast(bodies.get(1)->getGeometry(), Box::CLASS, (const Box*)0);
    ASSERT_NE(NULL, cube);
    EXPECT_DOUBLE_EQ(1.0, cube->getSize().x());
    EXPECT_DOUBLE_EQ(-2.0, bodies.get(1)->getPosition().x());
    EXPECT_NE(NULL, vitralTestCast(bodies.get(2)->getGeometry(), Cone::CLASS, (const Cone*)0));
    // `rotation 0 0.3 0` turns every later primitive about its own origin.
    EXPECT_GT(fabs(bodies.get(1)->getRotation().get(0, 2)) + fabs(bodies.get(1)->getRotation().get(2, 0)), 0.1);
    EXPECT_NE(NULL, vitralTestCast(scene.getActiveBackground(), CubeMapBackground::CLASS, (CubeMapBackground*)0));
    // The six cubemap faces are scene resources.
    EXPECT_EQ(6, scene.getImages().size());
}

TEST(ReaderMitSceneTest, MeshPolyhedralAndTorusBodiesHaveRealHits) {
    // 1. Arrange
    const char* scenes[3] = {"quadmesh_test.ray", "balls_featured_object.ray", "balls_torus.ray"};
    for (int i = 0; i < 3; ++i) {
        SimpleScene scene;
        ReaderMitScene reader;
        const String path = String(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/") + scenes[i];
        // Every object sits at the origin and is hit from above.
        const double height = i == 2 ? 0.13 : 0.0;
        RayHit hit(RayHit::DETAIL_POINT, FALSE);
        const Vector3Dd origin = i == 2 ? Vector3Dd(0.36, 0, 5) : Vector3Dd(0, 0, 5);

        // Action
        reader.importEnvironment(path.c_str(), &scene);
        ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();

        // Assert
        ASSERT_LE(2, bodies.size());
        SimpleBody* center = bodies.get(1);
        if (i == 0) EXPECT_NE(NULL, vitralTestCast(center->getGeometry(), QuadMesh::CLASS, (const QuadMesh*)0));
        if (i == 1) EXPECT_NE(NULL, vitralTestCast(center->getGeometry(), PolyhedralBoundedSolid::CLASS, (const PolyhedralBoundedSolid*)0));
        if (i == 2) EXPECT_NE(NULL, vitralTestCast(center->getGeometry(), Torus::CLASS, (const Torus*)0));

        // Action
        const BOOLEAN found = center->doIntersectionFirstHit(Ray(origin, Vector3Dd(0, 0, -1)), &hit);

        // Assert
        ASSERT_TRUE(found);
        EXPECT_LT(hit.getHitDistance(), 5.0);
        if (i == 2) EXPECT_NEAR(5 - height, hit.getHitDistance(), 1e-6);
    }
}

TEST(ReaderMitSceneTest, TexturesAndBumpMapsAreSharedSceneResources) {
#ifndef VITRAL_WITH_PNG
    // C++ port note: the legacy builds read PNG textures only WITH_PNG
    GTEST_SKIP();
#endif
    // 1. Arrange
    const String path = vitralTestTempDir() + "reader_mit_textures.ray";
    FILE* file = fopen(path.c_str(), "w");
    ASSERT_NE(NULL, file);
    fputs("eye 0 -5 0\nup 0 0 1\nlookat 0 0 0\n"
          "texture \"" VITRAL_REPOSITORY_ROOT "/etc/textures/miniearth.png\"\n"
          "bumpmap \"" VITRAL_REPOSITORY_ROOT "/etc/bumpmaps/earth.bw\" 1 1 0.2\n"
          "sphere -2 0 0 1\nsphere 2 0 0 1\n"
          "texture \"" VITRAL_REPOSITORY_ROOT "/etc/textures/miniearth.png\"\n"
          "notexture\nnobumpmap\nsphere 0 0 2 1\n", file);
    fclose(file);
    SimpleScene scene;
    ReaderMitScene reader;

    // Action
    reader.importEnvironment(path.c_str(), &scene);
    remove(path.c_str());

    // Assert
    ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(3, bodies.size());
    ASSERT_NE(NULL, bodies.get(0)->getTexture());
    EXPECT_EQ(bodies.get(0)->getTexture(), bodies.get(1)->getTexture());
    ASSERT_NE(NULL, bodies.get(0)->getNormalMap());
    EXPECT_EQ(bodies.get(0)->getNormalMap(), bodies.get(1)->getNormalMap());
    EXPECT_EQ(NULL, bodies.get(2)->getTexture());
    EXPECT_EQ(NULL, bodies.get(2)->getNormalMap());
    // A repeated texture file is loaded once.
    EXPECT_EQ(1, scene.getImages().size());
    EXPECT_EQ(1, scene.getNormalMaps().size());

    // Action
    // Removing a body leaves the shared resources to the scene.
    delete bodies.get(0);
    bodies.remove((long int)0);

    // Assert
    EXPECT_EQ(scene.getImages().get(0), bodies.get(0)->getTexture());
}

TEST(ReaderMitSceneTest, ResourcesResolveFromTheSceneDirectory) {
#ifndef VITRAL_WITH_PNG
    // C++ port note: the scene has a PNG texture (see the previous case)
    GTEST_SKIP();
#endif
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;

    // Action
    // bumpMapping.ray names its files relative to its own directory.
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/bumpMapping.ray", &scene);

    // Assert
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    EXPECT_NE(NULL, scene.getSimpleBodies().get(0)->getTexture());
    EXPECT_NE(NULL, scene.getSimpleBodies().get(0)->getNormalMap());
}

TEST(ReaderMitSceneTest, UnknownAndMalformedCommandsAreRejected) {
    // 1. Arrange
    const char* bodies[10] = {"spheer 0 0 0 1\n", "cube 0 0 0 -1\n", "texture /nonexistent/file.png\n",
        "quads\nv 0 0 0\nq 0 1 2 3\nend\n", "rotation 1 2\n", "v 0 0 0\n",
        "light 1 1 1 spot 0 0 0\n", "appel 4 0 0 0\n", "quads\nv 0 0 0\n", "csg union\ntorus 0 0 0 1 0.2\nend\n"};
    const String path = vitralTestTempDir() + "reader_mit_commands_malformed.ray";
    for (int i = 0; i < 10; ++i) {
        FILE* file = fopen(path.c_str(), "w");
        ASSERT_NE(NULL, file);
        fputs("eye 0 -5 0\nup 0 0 1\nlookat 0 0 0\n", file);
        fputs(bodies[i], file);
        fclose(file);
        SimpleScene scene;
        ReaderMitScene reader;

        // Action / Assert
        EXPECT_THROW(reader.importEnvironment(path.c_str(), &scene), Exception);
    }
    remove(path.c_str());
}

TEST(ReaderMitSceneTest, CowImportsFacesMaterialsAndHasRealHits) {
    // 1. Arrange
    long i;
    SimpleScene scene;
    ReaderMitScene reader;
    RayHit groundHit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);

    // Action
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/cow.ray", &scene);
    ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();

    // Assert
    ASSERT_EQ(6, bodies.size());
    int total = 0;
    for (i = 0; i < bodies.size(); ++i) {
        TriangleMesh* mesh = vitralTestCast(bodies.get(i)->getGeometry(), TriangleMesh::CLASS, (TriangleMesh*)0);
        ASSERT_NE(NULL, mesh);
        ASSERT_NE(NULL, bodies.get(i)->getMaterial());
        EXPECT_GT(mesh->getNumTriangles(), 0);
        total += mesh->getNumTriangles();
    }
    EXPECT_EQ(3640, total);
    TriangleMesh* ground = vitralTestCast(bodies.get(0)->getGeometry(), TriangleMesh::CLASS, (TriangleMesh*)0);
    ASSERT_NE(NULL, ground);
    EXPECT_EQ(2, ground->getNumTriangles());

    // Action
    GeometryBounds bounds;
    ground->getBounds(bounds);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_DOUBLE_EQ(-10, bounds.getMinimum().x());
    EXPECT_DOUBLE_EQ(-4, bounds.getMinimum().y());
    EXPECT_DOUBLE_EQ(10, bounds.getMaximum().z());

    // Action
    const BOOLEAN groundFound = ground->doIntersectionFirstHit(
        Ray::fromAffine(Vector3Dd(0,0,0), Vector3Dd(0,-1,0)), &groundHit);

    // Assert
    ASSERT_TRUE(groundFound);
    EXPECT_DOUBLE_EQ(-4, groundHit.getPoint().y());

    TriangleMesh* cow = vitralTestCast(bodies.get(1)->getGeometry(), TriangleMesh::CLASS, (TriangleMesh*)0);
    ASSERT_NE(NULL, cow);
    ArrayList<int>& indices = cow->getTriangleIndexes();
    ArrayList<double>& positions = cow->getVertexPositions();
    RayHit typed(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);
    RayBoundary boundary;
    RayFirstHitStatus::Value typedStatus = RayFirstHitStatus::Miss;
    BOOLEAN found = FALSE;

    // Action
    for (i = 0; i < cow->getNumTriangles() && !found; ++i) {
        const int a = indices.get(i*3), b = indices.get(i*3+1), c = indices.get(i*3+2);
        const Vector3Dd p(positions.get(a*3), positions.get(a*3+1), positions.get(a*3+2));
        const Vector3Dd q(positions.get(b*3), positions.get(b*3+1), positions.get(b*3+2));
        const Vector3Dd r(positions.get(c*3), positions.get(c*3+1), positions.get(c*3+2));
        const Vector3Dd cross = q.subtract(p).crossProduct(r.subtract(p));
        if (cross.dotProduct(cross) < 1e-8) continue;
        const Vector3Dd normal = cross.normalized();
        const Vector3Dd center = p.add(q).add(r).multiply(1.0/3.0);
        const Ray sample = Ray::fromAffine(center.add(normal), normal.multiply(-1));
        RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);
        found = cow->doIntersectionFirstHit(sample, &hit);
        if (found) typedStatus = cow->queryFirstHit(sample, RayCrossingQuery(0,10), &typed, &boundary);
    }

    // Assert
    ASSERT_TRUE(found);
    EXPECT_EQ(RayFirstHitStatus::Hit, typedStatus);
    EXPECT_EQ(cow, boundary.getGeometry());
    EXPECT_GE(boundary.getSurfaceIndex(), 0);
}

TEST(ReaderMitSceneTest, BoxAndHalfSpaceProduceActualSolidIntervals) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
    RaySolidClassification result;
    const Ray boxRay=Ray::fromAffine(Vector3Dd(-2,0,0.5),Vector3Dd(1,0,0));
    const Ray groundRay=Ray::fromAffine(Vector3Dd(0,0,2),Vector3Dd(0,0,-1));

    // Action
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/box_offsets.ray", &scene);
    ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();

    // Assert
    ASSERT_EQ(3,bodies.size());
    ASSERT_NE(NULL,vitralTestCast(bodies.get(0)->getGeometry(), PlanarHalfSpace::CLASS, (PlanarHalfSpace*)0));
    ASSERT_NE(NULL,vitralTestCast(bodies.get(1)->getGeometry(), Box::CLASS, (Box*)0));

    // Action
    const RaySolidQueryStatus::Value boxStatus = bodies.get(1)->classifyRay(boxRay,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported,boxStatus);
    ASSERT_EQ(2,result.getBoundaries().size());
    EXPECT_NEAR(0.8,result.getBoundaries().get(0).getT(),1e-12);
    EXPECT_NEAR(2.1,result.getBoundaries().get(1).getT(),1e-12);

    // Action
    const RaySolidQueryStatus::Value groundStatus = bodies.get(0)->classifyRay(groundRay,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported,groundStatus);
    ASSERT_EQ(1,result.getBoundaries().size());
    ASSERT_EQ(2,result.getInsideSegments().size());
    EXPECT_DOUBLE_EQ(2,result.getBoundaries().get(0).getT());
    EXPECT_FALSE(result.getInsideSegments().get(0));
    EXPECT_TRUE(result.getInsideSegments().get(1));
}

TEST(ReaderMitSceneTest, SculptureBlocksBuildCsgBodiesWithTheirEvaluator) {
    // 1. Arrange
    const char* files[2]={VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/csg_sculpture.ray",
        VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/csg_sculpture_pov.ray"};
    for (int i=0;i<2;++i) {
        SimpleScene scene;
        ReaderMitScene reader;
        RayHit hit(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL,FALSE);

        // Action
        reader.importEnvironment(files[i],&scene);
        ArrayList<SimpleBody*>& bodies=scene.getSimpleBodies();

        // Assert
        ASSERT_EQ(2,bodies.size());
        CsgBody* csg=vitralTestCast(bodies.get(1), CsgBody::CLASS, (CsgBody*)0);
        ASSERT_NE(NULL,csg);
        EXPECT_EQ(i==0 ? CsgBodyEvaluator::ROTH : CsgBodyEvaluator::CROSSING_MEMBERSHIP,csg->getEvaluator());
        EXPECT_EQ(3,csg->getNodeCount());
        ASSERT_EQ(5,csg->getLeafCount());
        EXPECT_NE(csg->getLeaf(0)->getMaterial(),csg->getLeaf(2)->getMaterial());

        // Action
        // Down the vertical hole: Roth sees no solid; the POV heuristic keeps the
        // nested union's internal surface of the x-axis cylinder.
        const BOOLEAN axisHit=csg->doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(0,0,3),Vector3Dd(0,0,-1)),&hit);

        // Assert
        EXPECT_EQ(i==1,axisHit);
        if (axisHit) EXPECT_NEAR(3-(0.8+sqrt(0.24)),hit.getHitDistance(),1e-12);

        // Action
        hit.reset(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL);
        const BOOLEAN bodyHit = csg->doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(0.6,0,3),Vector3Dd(0,0,-1)),&hit);

        // Assert
        ASSERT_TRUE(bodyHit);
        EXPECT_NEAR(1.45,hit.getHitDistance(),1e-12);
        EXPECT_NEAR(1,hit.getNormal().z(),1e-12);
        EXPECT_EQ(csg->getLeaf(0)->getMaterial(),csg->getAppearance(hit.getMaterialIndex()).getMaterial());
    }
}

TEST(ReaderMitSceneTest, MalformedBlocksAreRejected) {
    // 1. Arrange
    const char* bodies[4]={"csg union\nsphere 0 0 0 1\n",
        "csg xor\nsphere 0 0 0 1\nend\n",
        "csg union roth\ncsg intersection pov\nend\nend\n",
        "csg union\ntriangles\nend\nend\n"};
    const String path=vitralTestTempDir()+"reader_mit_csg_malformed.ray";
    for (int i=0;i<4;++i) {
        FILE* file=fopen(path.c_str(),"w");
        ASSERT_NE(NULL,file);
        fputs(bodies[i],file);
        fclose(file);
        SimpleScene scene;
        ReaderMitScene reader;

        // Action / Assert
        EXPECT_THROW(reader.importEnvironment(path.c_str(),&scene),Exception);
    }
    remove(path.c_str());
}

TEST(ReaderMitSceneTest, PolySceneBuildsPlacedPolynomialBodies) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);

    // Action
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/poly_surfaces.ray", &scene);
    ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();

    // Assert
    ASSERT_EQ(3, bodies.size());
    const PolynomialSurface* torus = vitralTestCast(bodies.get(1)->getGeometry(), PolynomialSurface::CLASS, (const PolynomialSurface*)0);
    ASSERT_NE(NULL, torus);
    EXPECT_EQ(4, torus->getOrder());
    EXPECT_TRUE(torus->usesSturmSequences());
    EXPECT_DOUBLE_EQ(-3.2, torus->getCoefficients()[PolynomialSurface::getTermIndex(4, 2, 0, 0)]);
    EXPECT_DOUBLE_EQ(-1.7, bodies.get(1)->getAffinePlacement().get(0, 3));

    // Action
    // The tilted torus is hit on its outer equator from -x.
    const BOOLEAN torusHit = bodies.get(1)->doIntersectionFirstHit(
        Ray::fromAffine(Vector3Dd(-6, 0, 0.5), Vector3Dd(1, 0, 0)), &hit);

    // Assert
    ASSERT_TRUE(torusHit);
    EXPECT_NEAR(6 - 1.7 - 1.6, hit.getHitDistance(), 1e-9);
    EXPECT_NEAR(-1, hit.getNormal().x(), 1e-9);
    CsgBody* saddle = vitralTestCast(bodies.get(2), CsgBody::CLASS, (CsgBody*)0);
    ASSERT_NE(NULL, saddle);
    ASSERT_EQ(2, saddle->getLeafCount());
    EXPECT_NE(NULL, vitralTestCast(saddle->getLeaf(0)->getGeometry(), PolynomialSurface::CLASS, (const PolynomialSurface*)0));

    // Action
    // Below the saddle (z < 0 on its x = 0 line) the cut sphere is solid.
    hit.reset(RayHit::DETAIL_POINT);
    const BOOLEAN saddleHit = saddle->doIntersectionFirstHit(
        Ray::fromAffine(Vector3Dd(1.7, -5, -0.3), Vector3Dd(0, 1, 0)), &hit);

    // Assert
    ASSERT_TRUE(saddleHit);
    EXPECT_NEAR(5 - sqrt(1.21 - 0.25), hit.getHitDistance(), 1e-9);
}

TEST(ReaderMitSceneTest, MalformedPolyAndTransformLinesAreRejected) {
    // 1. Arrange
    const char* bodies[7] = {"poly 8\nend\n", "poly 3\nterm 1 2 2 0\nend\n",
        "poly 2\nterm 1 2 0 0\n", "poly 2 fast\nend\n", "poly 2\nsphere 0 0 0 1\nend\n",
        "transform 1 0 0 0 0 1 0 0 0 0 0 0\nsphere 0 0 0 1\n", "transform 1 0 0 0 0 1 0 0 0 0 1 0\n"};
    const String path = vitralTestTempDir() + "reader_mit_poly_malformed.ray";
    for (int i = 0; i < 7; ++i) {
        FILE* file = fopen(path.c_str(), "w");
        ASSERT_NE(NULL, file);
        fputs(bodies[i], file);
        fclose(file);
        SimpleScene scene;
        ReaderMitScene reader;

        // Action / Assert
        EXPECT_THROW(reader.importEnvironment(path.c_str(), &scene), Exception);
    }
    remove(path.c_str());
}

TEST(ReaderMitSceneTest, HeightfieldSceneReadsAltimetryRelativeToTheScene) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);

    // Action
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/heightfield_terrain.ray", &scene);
    ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();

    // Assert
    ASSERT_EQ(2, bodies.size());
    const HeightFieldSolid* terrain = vitralTestCast(bodies.get(0)->getGeometry(), HeightFieldSolid::CLASS, (const HeightFieldSolid*)0);
    ASSERT_NE(NULL, terrain);
    EXPECT_EQ(65, terrain->getColumnCount());
    EXPECT_DOUBLE_EQ(0.6, terrain->getMinimum().y());

    // Action
    // Straight down onto the grid centre (local 32, 32) lands on its height.
    const BOOLEAN found = bodies.get(0)->doIntersectionFirstHit(
        Ray::fromAffine(Vector3Dd(0, 0, 10), Vector3Dd(0, 0, -1)), &hit);

    // Assert
    ASSERT_TRUE(found);
    EXPECT_NEAR(10 - 0.15*terrain->getHeight(32, 32), hit.getHitDistance(), 1e-9);
    EXPECT_GT(hit.getNormal().z(), 0);
}

TEST(ReaderMitSceneTest, MalformedHeightfieldLinesAreRejected) {
    // 1. Arrange
    const String altimetry = vitralTestTempDir() + "reader_mit_hf.alt";
    FILE* file = fopen(altimetry.c_str(), "w");
    ASSERT_NE(NULL, file);
    fputs("altimetry 2 2\n0 1\n1 2\n", file);
    fclose(file);
    const String camera = "eye 0 5 5\nlookat 0 0 0\nup 0 1 0\n";
    const String bodies[4] = {"heightfield\n", "heightfield missing.alt\n",
        "heightfield reader_mit_hf.alt water 3\n", "heightfield reader_mit_hf.alt level 1\n"};
    const String path = vitralTestTempDir() + "reader_mit_hf.ray";
    for (int i = 0; i < 4; ++i) {
        file = fopen(path.c_str(), "w");
        ASSERT_NE(NULL, file);
        fputs((camera + bodies[i]).c_str(), file);
        fclose(file);
        SimpleScene scene;
        ReaderMitScene reader;

        // Action / Assert
        EXPECT_THROW(reader.importEnvironment(path.c_str(), &scene), Exception);
    }

    // 1. Arrange
    file = fopen(path.c_str(), "w");
    fputs((camera + "heightfield reader_mit_hf.alt water 0.5\n").c_str(), file);
    fclose(file);
    SimpleScene scene;
    ReaderMitScene reader;

    // Action
    reader.importEnvironment(path.c_str(), &scene);

    // Assert
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    remove(path.c_str());
    remove(altimetry.c_str());
}

TEST(ReaderMitSceneTest, PatchSceneBuildsDomeAndSheet) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);
    BOOLEAN found = FALSE;

    // Action
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/bezier_patches.ray", &scene);
    ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();

    // Assert
    ASSERT_EQ(6, bodies.size());
    const SubdividedBezierPatch* quadrant = vitralTestCast(bodies.get(1)->getGeometry(), SubdividedBezierPatch::CLASS, (const SubdividedBezierPatch*)0);
    ASSERT_NE(NULL, quadrant);
    EXPECT_EQ(BezierPatchSubdivision::PrecomputedGrid, quadrant->getSubdivision());
    EXPECT_EQ(10, quadrant->getUSteps());
    const SubdividedBezierPatch* sheet = vitralTestCast(bodies.get(5)->getGeometry(), SubdividedBezierPatch::CLASS, (const SubdividedBezierPatch*)0);
    ASSERT_NE(NULL, sheet);
    EXPECT_EQ(BezierPatchSubdivision::AdaptiveTree, sheet->getSubdivision());

    // Action
    // Straight down onto the dome's pole at height 1.4.
    for (long i = 1; i <= 4 && !found; ++i) {
        found = bodies.get(i)->doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(-1.52, 0.03, 5), Vector3Dd(0, 0, -1)), &hit);
    }

    // Assert
    ASSERT_TRUE(found);
    EXPECT_NEAR(5 - 1.4, hit.getHitDistance(), 0.02);
    EXPECT_GT(hit.getNormal().z(), 0.9);
}

TEST(ReaderMitSceneTest, MalformedPatchBlocksAreRejected) {
    // 1. Arrange
    int i;
    String controls;
    for (i = 0; i < 16; ++i) controls += "control " + String::valueOf(i % 4) + " " + String::valueOf(i / 4) + " 0\n";
    const String bodies[6] = {"patch curved 4 4\n" + controls + "end\n", "patch grid 0 4\n" + controls + "end\n",
        "patch grid 4 4\ncontrol 0 0 0\nend\n", "patch grid 4 4\n" + controls + "control 0 0 0\nend\n",
        "patch tree 3 3 flatness\n" + controls + "end\n", "csg union\npatch grid 2 2\n" + controls + "end\nend\n"};
    const String camera = "eye 0 5 5\nlookat 0 0 0\nup 0 1 0\n";
    const String path = vitralTestTempDir() + "reader_mit_patch_malformed.ray";
    for (i = 0; i < 6; ++i) {
        FILE* file = fopen(path.c_str(), "w");
        ASSERT_NE(NULL, file);
        fputs((camera + bodies[i]).c_str(), file);
        fclose(file);
        SimpleScene scene;
        ReaderMitScene reader;

        // Action / Assert
        EXPECT_THROW(reader.importEnvironment(path.c_str(), &scene), Exception);
    }

    // 1. Arrange
    FILE* file = fopen(path.c_str(), "w");
    fputs((camera + "patch tree 3 3 flatness 0.05\n" + controls + "end\n").c_str(), file);
    fclose(file);
    SimpleScene scene;
    ReaderMitScene reader;

    // Action
    reader.importEnvironment(path.c_str(), &scene);

    // Assert
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    remove(path.c_str());
}

TEST(ReaderMitSceneTest, given_mitSurfaceWithIndex_when_reading_then_materialKeepsIt) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;

    // Action
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/glass_lens.ray", &scene);
    ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();

    // Assert
    ASSERT_EQ(3, bodies.size());
    EXPECT_DOUBLE_EQ(0.0, bodies.get(1)->getMaterial()->getRefractionCoefficient());
    EXPECT_DOUBLE_EQ(0.9, bodies.get(2)->getMaterial()->getRefractionCoefficient());
    EXPECT_DOUBLE_EQ(1.5, bodies.get(2)->getMaterial()->getIndexOfRefraction());
}

// Writes the text as a file of the temporary folder.
static String writeTempFile(const char* name, const char* text)
{
    const String path = vitralTestTempDir() + name;
    FILE* file = fopen(path.c_str(), "w");
    if ( file != NULL ) {
        fputs(text, file);
        fclose(file);
    }
    return path;
}

// Reads the scene of the lines, written as a file of the temporary folder.
static void readLines(const char* name, const char* lines, SimpleScene* scene)
{
    const String path = writeTempFile(name, lines);
    ReaderMitScene reader;
    reader.importEnvironment(path.c_str(), scene);
    remove(path.c_str());
}

// Expects each of the scenes to be rejected.
static void expectRejected(const char* name, const char* const* scenes, int count)
{
    int i;
    for ( i = 0; i < count; ++i ) {
        const String path = writeTempFile(name, scenes[i]);
        SimpleScene scene;
        ReaderMitScene reader;

        // Action / Assert
        EXPECT_THROW(reader.importEnvironment(path.c_str(), &scene), Exception);
        remove(path.c_str());
    }
}

TEST(ReaderMitSceneTest, given_blobScene_when_reading_then_buildsItsBlobs) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;

    // Action
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/blob_molecule.ray", &scene);

    // Assert
    ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(3, bodies.size());
    const BlobSolid* atoms = vitralTestCast(bodies.get(1)->getGeometry(), BlobSolid::CLASS, (const BlobSolid*)0);
    ASSERT_NE(NULL, atoms);
    EXPECT_DOUBLE_EQ(0.6, atoms->getThreshold());
    EXPECT_FALSE(atoms->usesSturmSequences());
    EXPECT_EQ(4, atoms->getComponentCount());
    EXPECT_DOUBLE_EQ(-0.6, atoms->getComponent(3).getStrength());
    EXPECT_DOUBLE_EQ(0.7, atoms->getComponent(3).getRadius());
    EXPECT_DOUBLE_EQ(-0.9, atoms->getComponent(3).getCenter().y());
    const CsgBody* cut = vitralTestCast(bodies.get(2), CsgBody::CLASS, (const CsgBody*)0);
    ASSERT_NE(NULL, cut);
    ASSERT_EQ(2, cut->getLeafCount());
    const BlobSolid* chain = vitralTestCast(cut->getLeaf(0)->getGeometry(), BlobSolid::CLASS, (const BlobSolid*)0);
    ASSERT_NE(NULL, chain);
    EXPECT_DOUBLE_EQ(0.5, chain->getThreshold());
    EXPECT_TRUE(chain->usesSturmSequences());
    EXPECT_EQ(4, chain->getComponentCount());
    // The transform places the csg body
    EXPECT_DOUBLE_EQ(1.6, cut->getAffinePlacement().get(0, 3));
}

TEST(ReaderMitSceneTest, given_malformedBlobLines_when_reading_then_rejectsThem) {
    // 1. Arrange
    const char* scenes[7] = {"blob\nend\n", "blob 0.5 fast\nend\n",
        "blob 0.5\ncomponent 1 1 0 0\nend\n", "blob 0.5\ncomponent 1 0 0 0 0\nend\n",
        "blob 0.5\nend\n", "blob 0.5\nsphere 0 0 0 1\nend\n", "blob 0.5\ncomponent 1 1 0 0 0\n"};

    // Action / Assert
    expectRejected("reader_mit_blob_malformed.ray", scenes, 7);
}

TEST(ReaderMitSceneTest, given_objCommand_when_reading_then_placesTheBodiesOfTheFile) {
    // 1. Arrange
    const String model = writeTempFile("reader_mit_obj_triangle.obj",
        "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
    SimpleScene scene;

    // Action
    readLines("reader_mit_obj.ray",
        "rotation 0.3 0 0\nobj reader_mit_obj_triangle.obj 1 2 3 2\nrotation 0 0 0\n"
        "obj \"reader_mit_obj_triangle.obj\" -1 0 0\n", &scene);
    remove(model.c_str());

    // Assert
    ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(2, bodies.size());
    EXPECT_NE(NULL, vitralTestCast(bodies.get(0)->getGeometry(), TriangleMeshGroup::CLASS, (const TriangleMeshGroup*)0));
    EXPECT_NE(NULL, bodies.get(0)->getMaterial());
    EXPECT_TRUE(bodies.get(0)->getPosition() == Vector3Dd(1, 2, 3));
    EXPECT_TRUE(bodies.get(0)->getScale() == Vector3Dd(2, 2, 2));
    const Matrix4x4d rotation = Matrix4x4d().eulerAnglesRotation(0.3, 0, 0);
    int row;
    int column;
    for ( row = 0; row < 4; ++row ) {
        for ( column = 0; column < 4; ++column ) {
            EXPECT_NEAR(rotation.get(row, column), bodies.get(0)->getRotation().get(row, column), 1e-12);
        }
    }
    EXPECT_TRUE(bodies.get(1)->getPosition() == Vector3Dd(-1, 0, 0));
    EXPECT_TRUE(bodies.get(1)->getScale() == Vector3Dd(1, 1, 1));
    EXPECT_DOUBLE_EQ(1.0, bodies.get(1)->getRotation().get(0, 0));
}

TEST(ReaderMitSceneTest, given_malformedObjLines_when_reading_then_rejectsThem) {
    // 1. Arrange
    const String model = writeTempFile("reader_mit_obj_rejected.obj",
        "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
    const char* scenes[5] = {"obj reader_mit_obj_rejected.obj 1 2\n",
        "obj reader_mit_obj_rejected.obj 1 2 3 0\n", "obj reader_mit_obj_missing.obj 0 0 0\n",
        "transform 1 0 0 0 0 1 0 0 0 0 1 0\nobj reader_mit_obj_rejected.obj 0 0 0\n",
        "csg union\nobj reader_mit_obj_rejected.obj 0 0 0\nend\n"};

    // Action / Assert
    expectRejected("reader_mit_obj_malformed.ray", scenes, 5);
    remove(model.c_str());
}

TEST(ReaderMitSceneTest, given_polyhedralCommands_when_reading_then_buildsPlacedSolids) {
    // 1. Arrange
    SimpleScene scene;

    // Action
    readLines("reader_mit_polyhedral.ray",
        "polybox 1 2 3 2 4 6\nappel 2 0 0 1 0.5\nappel 3 0 0 0\n", &scene);

    // Assert
    ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(3, bodies.size());
    EXPECT_NE(NULL, vitralTestCast(bodies.get(0)->getGeometry(), PolyhedralBoundedSolid::CLASS,
                                   (const PolyhedralBoundedSolid*)0));
    const double box[6] = {-1, -2, -3, 1, 2, 3};
    double* minMax = bodies.get(0)->getGeometry()->getMinMax();
    int i;
    for ( i = 0; i < 6; ++i ) {
        EXPECT_NEAR(box[i], minMax[i], 1e-12);
    }
    delete[] minMax;
    EXPECT_TRUE(bodies.get(0)->getPosition() == Vector3Dd(1, 2, 3));
    // The APPEL objects are centered on the origin.
    double* appel = bodies.get(1)->getGeometry()->getMinMax();
    EXPECT_NEAR(0, appel[0] + appel[3], 1e-12);
    EXPECT_NEAR(0, appel[1] + appel[4], 1e-12);
    EXPECT_NEAR(0, appel[2] + appel[5], 1e-12);
    delete[] appel;
    EXPECT_TRUE(bodies.get(1)->getPosition() == Vector3Dd(0, 0, 1));
    EXPECT_TRUE(bodies.get(1)->getScale() == Vector3Dd(0.5, 0.5, 0.5));
    EXPECT_TRUE(bodies.get(2)->getScale() == Vector3Dd(1, 1, 1));
}

TEST(ReaderMitSceneTest, given_malformedPolyhedralLines_when_reading_then_rejectsThem) {
    // 1. Arrange
    const char* scenes[6] = {"polybox 0 0 0 1 1 0\n", "polybox 0 0 0 1 1\n", "appel 1 0 0\n",
        "appel 2 0 0 0 -1\n", "appel 0 0 0 0\n", "csg union\npolybox 0 0 0 1 1 1\nend\n"};

    // Action / Assert
    expectRejected("reader_mit_polyhedral_malformed.ray", scenes, 6);
}

TEST(ReaderMitSceneTest, given_blocksWithCommandsOfOtherBlocks_when_reading_then_rejectsThem) {
    // 1. Arrange
    const char* scenes[6] = {"triangles\nv 0 0 0\nq 1 2 3 4\nend\n",
        "quads\nv 0 0 0\nf 1 2 3\nend\n", "triangles\nquads\nend\nend\n",
        "csg union\ncylinder 0 0 0 1 1 1\nsphere 0 0 0 1\nend\n",
        "csg union\nquads\nend\nend\n", "transform 1 0 0 0 0 1 0 0 0 0 1 0\nquads\nend\n"};

    // Action / Assert
    expectRejected("reader_mit_blocks_malformed.ray", scenes, 6);
}

TEST(ReaderMitSceneTest, given_cubeCylinderAndSmoothPatch_when_reading_then_buildsTheirBodies) {
    // 1. Arrange
    String lines = "cube 1 2 3 2\ncylinder 0 0 1 1 0.5 2\npatch smooth 3 5\n";
    int i;
    for (i = 0; i < 16; ++i) lines += "control " + String::valueOf(i % 4) + " " + String::valueOf(i / 4) + " 0\n";
    lines += "end\n";
    SimpleScene scene;

    // Action
    readLines("reader_mit_cube_cylinder.ray", lines.c_str(), &scene);

    // Assert
    ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(3, bodies.size());
    const Box* cube = vitralTestCast(bodies.get(0)->getGeometry(), Box::CLASS, (const Box*)0);
    ASSERT_NE(NULL, cube);
    EXPECT_TRUE(cube->getSize() == Vector3Dd(2, 2, 2));
    EXPECT_TRUE(bodies.get(0)->getPosition() == Vector3Dd(1, 2, 3));
    const Cone* cylinder = vitralTestCast(bodies.get(1)->getGeometry(), Cone::CLASS, (const Cone*)0);
    ASSERT_NE(NULL, cylinder);
    EXPECT_DOUBLE_EQ(1.0, cylinder->getBottomRadius());
    EXPECT_DOUBLE_EQ(0.5, cylinder->getTopRadius());
    EXPECT_DOUBLE_EQ(2.0, cylinder->getHeight());
    EXPECT_TRUE(bodies.get(1)->getPosition() == Vector3Dd(0, 0, 1));
    const SubdividedBezierPatch* patch = vitralTestCast(bodies.get(2)->getGeometry(), SubdividedBezierPatch::CLASS, (const SubdividedBezierPatch*)0);
    ASSERT_NE(NULL, patch);
    EXPECT_EQ(BezierPatchSubdivision::SmoothGrid, patch->getSubdivision());
    EXPECT_EQ(3, patch->getUSteps());
    EXPECT_EQ(5, patch->getVSteps());
}

TEST(ReaderMitSceneTest, givenMitTriangleScene_whenImported_thenMeshesAreDoubleSidedForRasterRendering) {
    // 1. Arrange
    SimpleScene scene;
    TriangleMesh* mesh;

    // Action
    readLines("reader_mit_double_sided.ray",
        "triangles\n"
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 0 1 0\n"
        "f 0 1 2\n"
        "end\n", &scene);

    // Assert
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    mesh = vitralTestCast(scene.getSimpleBodies().get(0)->getGeometry(), TriangleMesh::CLASS, (TriangleMesh*)0);
    ASSERT_TRUE(mesh != NULL);
    EXPECT_TRUE(mesh->isDoubleSided());
}


#ifdef VITRAL_WITH_PNG
TEST(ReaderMitSceneTest, SphereMapIsReadAsTheActiveBackground) {
    SimpleScene scene;
    ReaderMitScene reader;
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/spheremap.ray", &scene);
    SphereMapBackground* background = vitralTestCast(scene.getActiveBackground(),
        SphereMapBackground::CLASS, (SphereMapBackground*)0);
    ASSERT_NE(NULL, background);
    EXPECT_EQ(512, background->getImage()->getXSize());
    EXPECT_EQ(512, background->getImage()->getYSize());
}
#endif

VITRAL_TEST_MAIN()
