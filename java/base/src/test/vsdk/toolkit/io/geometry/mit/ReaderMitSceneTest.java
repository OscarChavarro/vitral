package vsdk.toolkit.io.geometry.mit;

import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.background.CubeMapBackground;
import vsdk.toolkit.environment.background.SphereMapBackground;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.surface.BezierPatchSubdivision;
import vsdk.toolkit.environment.geometry.surface.QuadMesh;
import vsdk.toolkit.environment.geometry.surface.SubdividedBezierPatch;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.volume.BlobSolid;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.geometry.volume.HeightFieldSolid;
import vsdk.toolkit.environment.geometry.volume.PlanarHalfSpace;
import vsdk.toolkit.environment.geometry.volume.PolynomialSurface;
import vsdk.toolkit.environment.geometry.volume.Prism;
import vsdk.toolkit.environment.geometry.volume.Torus;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.environment.scene.csg.CsgBody;
import vsdk.toolkit.environment.scene.csg.CsgBodyEvaluator;
import vsdk.toolkit.io.image.ImagePersistence;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectThrow;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;
import static vsdk.toolkit.GTestAssertions.writeFile;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/io/geometry/ReaderMitSceneTest.cpp`;
each test method has the name of its cpp test.
*/
class ReaderMitSceneTest
{
    private SimpleScene importScene(ReaderMitScene reader, int width, int height)
        throws Exception
    {
        SimpleScene scene = new SimpleScene();
        String sceneDescription =
            "viewport " + width + " " + height + "\n" +
            "eye 0 0 10\n" +
            "lookat 0 0 0\n" +
            "up 0 1 0\n" +
            "fov 30\n" +
            "background 0 0 0\n" +
            "light 1 1 1 ambient\n" +
            "sphere 0 0 0 1\n";

        try (InputStream is = new ByteArrayInputStream(
                 sceneDescription.getBytes(StandardCharsets.UTF_8))) {
            reader.importEnvironment(is, scene);
        }
        return scene;
    }

    private static final String VITRAL_REPOSITORY_ROOT = vitralRepositoryRoot();

    @Test
    void givenSameReader_whenImportingMultipleScenes_thenScenesKeepIndependentCameras()
        throws Exception
    {
        // 1. Arrange
        ReaderMitScene reader = new ReaderMitScene();

        // Action
        SimpleScene firstScene = importScene(reader, 123, 45);
        Camera firstCamera = firstScene.getActiveCamera();

        SimpleScene secondScene = importScene(reader, 640, 480);
        Camera secondCamera = secondScene.getActiveCamera();

        // Assert
        assertThat(firstCamera).isNotSameAs(secondCamera);
        assertThat(firstCamera.getViewportXSize()).isEqualTo(123.0);
        assertThat(firstCamera.getViewportYSize()).isEqualTo(45.0);
        assertThat(secondCamera.getViewportXSize()).isEqualTo(640.0);
        assertThat(secondCamera.getViewportYSize()).isEqualTo(480.0);
    }

    @Test
    void givenMitTriangleScene_whenImported_thenMeshesAreDoubleSidedForRasterRendering()
        throws Exception
    {
        // 1. Arrange
        String sceneDescription =
            "triangles\n" +
            "v 0 0 0\n" +
            "v 1 0 0\n" +
            "v 0 1 0\n" +
            "f 0 1 2\n" +
            "end\n";
        SimpleScene scene = new SimpleScene();

        // Action
        try (InputStream is = new ByteArrayInputStream(
                 sceneDescription.getBytes(StandardCharsets.UTF_8))) {
            new ReaderMitScene().importEnvironment(is, scene);
        }

        // Assert
        TriangleMesh mesh = (TriangleMesh)scene.getSimpleBodies().get(0).getGeometry();
        assertThat(mesh.isDoubleSided()).isTrue();
    }

    /**
    Java only: whether a JPEG reader is available, as `VITRAL_WITH_JPEG` in
    the cpp port (base has its own baseline JPEG reader, and the awt module
    registers another).
    */
    private static boolean canReadJpeg()
    {
        try {
            ImagePersistence.importRGBA(new File(VITRAL_REPOSITORY_ROOT + "/etc/cubemaps/dorise1/entorno0.jpg"));
            return true;
        }
        catch ( Exception e ) {
            return false;
        }
    }

    @Test
    void ClassicPrimitivesRotationAndCubemapAreRead() throws Exception
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();
        final String objectScene = VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/object.ray";

        if ( !canReadJpeg() ) {
            // Action / Assert
            // Without a JPEG reader the cubemap faces cannot be read.
            expectThrow(Exception.class, () -> reader.importEnvironment(objectScene, scene), "object.ray");
            Assumptions.abort("no JPEG reader");
        }

        // Action
        reader.importEnvironment(objectScene, scene);
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();

        // Assert
        assertThat(bodies.size()).isEqualTo(12);
        assertThat(bodies.get(1).getGeometry()).isInstanceOf(Box.class);
        final Box cube = (Box)bodies.get(1).getGeometry();
        expectDoubleEq(1.0, cube.getSize().x());
        expectDoubleEq(-2.0, bodies.get(1).getPosition().x());
        assertThat(bodies.get(2).getGeometry()).isInstanceOf(Cone.class);
        // `rotation 0 0.3 0` turns every later primitive about its own origin.
        expectGt(Math.abs(bodies.get(1).getRotation().get(0, 2)) + Math.abs(bodies.get(1).getRotation().get(2, 0)), 0.1);
        assertThat(scene.getActiveBackground()).isInstanceOf(CubeMapBackground.class);
        // The six cubemap faces are scene resources.
        expectEq(6, scene.getImages().size());
    }

    @Test
    void MeshPolyhedralAndTorusBodiesHaveRealHits() throws Exception
    {
        // 1. Arrange
        final String[] scenes = {"quadmesh_test.ray", "balls_featured_object.ray", "balls_torus.ray"};

        for (int i = 0; i < 3; ++i) {
            SimpleScene scene = new SimpleScene();
            ReaderMitScene reader = new ReaderMitScene();
            final String path = VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/" + scenes[i];
            // Every object sits at the origin and is hit from above.
            final double height = i == 2 ? 0.13 : 0.0;
            RayHit hit = new RayHit(RayHit.DETAIL_POINT, false);
            final Vector3Dd origin = i == 2 ? new Vector3Dd(0.36, 0, 5) : new Vector3Dd(0, 0, 5);

            // Action
            reader.importEnvironment(path, scene);
            ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
            SimpleBody center = bodies.get(1);
            final boolean hitFound =
                center.doIntersectionFirstHit(new Ray(origin, new Vector3Dd(0, 0, -1)), hit);

            // Assert
            assertThat(2 <= bodies.size()).as(scenes[i]).isTrue();
            if (i == 0) assertThat(center.getGeometry()).isInstanceOf(QuadMesh.class);
            if (i == 1) assertThat(center.getGeometry()).isInstanceOf(PolyhedralBoundedSolid.class);
            if (i == 2) assertThat(center.getGeometry()).isInstanceOf(Torus.class);
            assertThat(hitFound).as(scenes[i]).isTrue();
            expectLt(hit.getHitDistance(), 5.0, scenes[i]);
            if (i == 2) expectNear(5 - height, hit.getHitDistance(), 1e-6);
        }
    }

    @Test
    void TexturesAndBumpMapsAreSharedSceneResources() throws Exception
    {
        // 1. Arrange
        final String path = tempDir() + "reader_mit_textures.ray";
        writeFile(path, "eye 0 -5 0\nup 0 0 1\nlookat 0 0 0\n" +
              "texture \"" + VITRAL_REPOSITORY_ROOT + "/etc/textures/miniearth.png\"\n" +
              "bumpmap \"" + VITRAL_REPOSITORY_ROOT + "/etc/bumpmaps/earth.bw\" 1 1 0.2\n" +
              "sphere -2 0 0 1\nsphere 2 0 0 1\n" +
              "texture \"" + VITRAL_REPOSITORY_ROOT + "/etc/textures/miniearth.png\"\n" +
              "notexture\nnobumpmap\nsphere 0 0 2 1\n");
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();

        // Action
        reader.importEnvironment(path, scene);
        removeFile(path);

        // Assert
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).isEqualTo(3);
        assertThat(bodies.get(0).getTexture()).isNotNull();
        assertThat(bodies.get(1).getTexture()).isSameAs(bodies.get(0).getTexture());
        assertThat(bodies.get(0).getNormalMap()).isNotNull();
        assertThat(bodies.get(1).getNormalMap()).isSameAs(bodies.get(0).getNormalMap());
        assertThat(bodies.get(2).getTexture()).isNull();
        assertThat(bodies.get(2).getNormalMap()).isNull();
        // A repeated texture file is loaded once.
        expectEq(1, scene.getImages().size());
        expectEq(1, scene.getNormalMaps().size());

        // Action
        // Removing a body leaves the shared resources to the scene.
        bodies.remove(0);

        // Assert
        assertThat(bodies.get(0).getTexture()).isSameAs(scene.getImages().get(0));
    }

    @Test
    void ResourcesResolveFromTheSceneDirectory() throws Exception
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();

        // Action
        // bumpMapping.ray names its files relative to its own directory.
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/bumpMapping.ray", scene);

        // Assert
        assertThat(scene.getSimpleBodies().size()).isEqualTo(1);
        assertThat(scene.getSimpleBodies().get(0).getTexture()).isNotNull();
        assertThat(scene.getSimpleBodies().get(0).getNormalMap()).isNotNull();
    }

    @Test
    void UnknownAndMalformedCommandsAreRejected()
    {
        // 1. Arrange
        final String[] bodies = {"spheer 0 0 0 1\n", "cube 0 0 0 -1\n", "texture /nonexistent/file.png\n",
            "quads\nv 0 0 0\nq 0 1 2 3\nend\n", "rotation 1 2\n", "v 0 0 0\n",
            "light 1 1 1 spot 0 0 0\n", "appel 4 0 0 0\n", "quads\nv 0 0 0\n", "csg union\ntorus 0 0 0 1 0.2\nend\n"};
        final String path = tempDir() + "reader_mit_commands_malformed.ray";

        for (int i = 0; i < 10; ++i) {
            writeFile(path, "eye 0 -5 0\nup 0 0 1\nlookat 0 0 0\n" + bodies[i]);
            SimpleScene scene = new SimpleScene();
            ReaderMitScene reader = new ReaderMitScene();

            // Action / Assert
            expectThrow(Exception.class, () -> reader.importEnvironment(path, scene), "" + i);
        }

        removeFile(path);
    }

    @Test
    void PrismsAreParametricBodiesAndCsgOperands() throws Exception
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/prism_csg.ray", scene);
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        final Prism star = (Prism)bodies.get(1).getGeometry();

        // The star prism is hit on its top cap; its notch between two points is not
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        final boolean firstHitFound =
            bodies.get(1).doIntersectionFirstHit(new Ray(new Vector3Dd(-2.3, 0, 5), new Vector3Dd(0, 0, -1)), hit);

        // Assert
        assertThat(bodies.size()).isEqualTo(4);
        assertThat(bodies.get(1).getGeometry()).isInstanceOf(Prism.class);
        expectEq(10, star.getNumberOfSides());
        expectDoubleEq(0.6, star.getHeight());
        expectDoubleEq(-2.3, bodies.get(1).getPosition().x());
        assertThat(bodies.get(2)).isInstanceOf(CsgBody.class);
        assertThat(bodies.get(3)).isInstanceOf(CsgBody.class);
        assertThat(firstHitFound).isTrue();
        expectNear(5 - 0.6, hit.getHitDistance(), 1e-9);

        // Action
        final boolean secondHitFound =
            bodies.get(1).doIntersectionFirstHit(new Ray(new Vector3Dd(-2.3 - 0.411449, 0.566312, 5), new Vector3Dd(0, 0, -1)), hit);
        final boolean thirdHitFound =
            bodies.get(2).doIntersectionFirstHit(new Ray(new Vector3Dd(0, 0, 5), new Vector3Dd(0, 0, -1)), hit);

        // Assert
        expectFalse(secondHitFound);
        // The spherical bite of the difference: the ray down the axis reaches the
        // bottom of the bite, at z = 1.4 - 0.75
        assertThat(thirdHitFound).isTrue();
        expectNear(5 - 0.65, hit.getHitDistance(), 1e-9);
    }

    @Test
    void MalformedPrismsAreRejected()
    {
        // 1. Arrange
        final String[] lines = {"prism 0 0 0 1 2 0 0 1 0\n", "prism 0 0 0 -1 3 0 0 1 0 0 1\n",
            "prism 0 0 0 1 3 0 0 1 0\n", "prism 0 0 0 1 4 0 0 1 1 1 0 0 1\n",
            "prism 0 0 0 1 3 0 0 1 0 0 1 7\n"};
        final String path = tempDir() + "reader_mit_prism_malformed.ray";

        for (int i = 0; i < 5; ++i) {
            writeFile(path, "eye 0 -5 0\nup 0 0 1\nlookat 0 0 0\n" + lines[i]);
            SimpleScene scene = new SimpleScene();
            ReaderMitScene reader = new ReaderMitScene();

            // Action / Assert
            expectThrow(Exception.class, () -> reader.importEnvironment(path, scene), "" + i);
        }

        removeFile(path);
    }

    @Test
    void CowImportsFacesMaterialsAndHasRealHits() throws Exception
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();
        int total = 0;

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/cow.ray", scene);

        // Assert
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        TriangleMesh ground = (TriangleMesh)bodies.get(0).getGeometry();
        assertThat(bodies.size()).isEqualTo(6);
        for (int i = 0; i < bodies.size(); ++i) {
            assertThat(bodies.get(i).getGeometry()).isInstanceOf(TriangleMesh.class);
            TriangleMesh mesh = (TriangleMesh)bodies.get(i).getGeometry();
            assertThat(bodies.get(i).getMaterial()).isNotNull();
            expectGt(mesh.getNumTriangles(), 0);
            total += mesh.getNumTriangles();
        }
        expectEq(3640, total);
        assertThat(bodies.get(0).getGeometry()).isInstanceOf(TriangleMesh.class);
        expectEq(2, ground.getNumTriangles());

        // Action
        GeometryBounds bounds = new GeometryBounds();
        ground.getBounds(bounds);
        RayHit groundHit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        final boolean hitFound = ground.doIntersectionFirstHit(
            Ray.fromAffine(new Vector3Dd(0,0,0), new Vector3Dd(0,-1,0)), groundHit);

        // Assert
        TriangleMesh cow = (TriangleMesh)bodies.get(1).getGeometry();
        int[] indices = cow.getTriangleIndexes();
        double[] positions = cow.getVertexPositions();
        boolean found = false;
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);
        expectDoubleEq(-10, bounds.getMinimum().x());
        expectDoubleEq(-4, bounds.getMinimum().y());
        expectDoubleEq(10, bounds.getMaximum().z());
        assertThat(hitFound).isTrue();
        expectDoubleEq(-4, groundHit.getPoint().y());

        assertThat(bodies.get(1).getGeometry()).isInstanceOf(TriangleMesh.class);
        for (int i = 0; i < cow.getNumTriangles() && !found; ++i) {
            final int a = indices[i*3], b = indices[i*3+1], c = indices[i*3+2];
            final Vector3Dd p = new Vector3Dd(positions[a*3], positions[a*3+1], positions[a*3+2]);
            final Vector3Dd q = new Vector3Dd(positions[b*3], positions[b*3+1], positions[b*3+2]);
            final Vector3Dd r = new Vector3Dd(positions[c*3], positions[c*3+1], positions[c*3+2]);
            final Vector3Dd cross = q.subtract(p).crossProduct(r.subtract(p));
            if (cross.dotProduct(cross) < 1e-8) continue;
            final Vector3Dd normal = cross.normalized();
            final Vector3Dd center = p.add(q).add(r).multiply(1.0/3.0);
            final Ray sample = Ray.fromAffine(center.add(normal), normal.multiply(-1));
            RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
            found = cow.doIntersectionFirstHit(sample, hit);
            if (found) {
                RayHit typed = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
                RayBoundary boundary = new RayBoundary();
                expectEq(RayFirstHitStatus.Hit,
                    cow.queryFirstHit(sample, new RayCrossingQuery(0,10), typed, boundary));
                assertThat(boundary.getGeometry()).isSameAs(cow);
                expectGe(boundary.getSurfaceIndex(), 0);
            }
        }
        expectTrue(found);
    }

    @Test
    void BoxAndHalfSpaceProduceActualSolidIntervals() throws Exception
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();
        RaySolidClassification result = new RaySolidClassification();

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/box_offsets.ray", scene);
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        final Ray boxRay=Ray.fromAffine(new Vector3Dd(-2,0,0.5),new Vector3Dd(1,0,0));
        final RaySolidQueryStatus boxRayStatus =
            bodies.get(1).classifyRay(boxRay,new RayCrossingQuery(0,10),result);

        // Assert
        assertThat(bodies.size()).isEqualTo(3);
        assertThat(bodies.get(0).getGeometry()).isInstanceOf(PlanarHalfSpace.class);
        assertThat(bodies.get(1).getGeometry()).isInstanceOf(Box.class);
        assertThat(boxRayStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(result.getBoundaries().size()).isEqualTo(2);
        expectNear(0.8,result.getBoundaries().get(0).getT(),1e-12);
        expectNear(2.1,result.getBoundaries().get(1).getT(),1e-12);

        // Action
        final Ray groundRay=Ray.fromAffine(new Vector3Dd(0,0,2),new Vector3Dd(0,0,-1));
        final RaySolidQueryStatus groundRayStatus =
            bodies.get(0).classifyRay(groundRay,new RayCrossingQuery(0,10),result);

        // Assert
        assertThat(groundRayStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(result.getBoundaries().size()).isEqualTo(1);
        assertThat(result.getInsideSegments().size()).isEqualTo(2);
        expectDoubleEq(2,result.getBoundaries().get(0).getT());
        expectFalse(result.getInsideSegments().get(0).booleanValue());
        expectTrue(result.getInsideSegments().get(1).booleanValue());
    }

    @Test
    void SculptureBlocksBuildCsgBodiesWithTheirEvaluator() throws Exception
    {
        // 1. Arrange
        final String[] files={VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/csg_sculpture.ray",
            VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/csg_sculpture_pov.ray"};

        // Action / Assert
        for (int i=0;i<2;++i) {
            SimpleScene scene = new SimpleScene();
            ReaderMitScene reader = new ReaderMitScene();
            reader.importEnvironment(files[i],scene);
            ArrayList<SimpleBody> bodies=scene.getSimpleBodies();
            assertThat(bodies.size()).isEqualTo(2);
            assertThat(bodies.get(1)).isInstanceOf(CsgBody.class);
            CsgBody csg=(CsgBody)bodies.get(1);
            expectEq(i==0 ? CsgBodyEvaluator.ROTH : CsgBodyEvaluator.CROSSING_MEMBERSHIP,csg.getEvaluator());
            expectEq(3,csg.getNodeCount()); assertThat(csg.getLeafCount()).isEqualTo(5);
            assertThat(csg.getLeaf(2).getMaterial()).isNotSameAs(csg.getLeaf(0).getMaterial());
            RayHit hit = new RayHit(RayHit.DETAIL_POINT|RayHit.DETAIL_NORMAL,false);
            // Down the vertical hole: Roth sees no solid; the POV heuristic keeps the
            // nested union's internal surface of the x-axis cylinder.
            final boolean axisHit=csg.doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(0,0,3),new Vector3Dd(0,0,-1)),hit);
            expectEq(i==1,axisHit);
            if (axisHit) expectNear(3-(0.8+Math.sqrt(0.24)),hit.getHitDistance(),1e-12);
            hit.reset(RayHit.DETAIL_POINT|RayHit.DETAIL_NORMAL);
            assertThat(csg.doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(0.6,0,3),new Vector3Dd(0,0,-1)),hit)).isTrue();
            expectNear(1.45,hit.getHitDistance(),1e-12);
            expectNear(1,hit.getNormal().z(),1e-12);
            assertThat(csg.getAppearance(hit.getMaterialIndex()).getMaterial()).isSameAs(csg.getLeaf(0).getMaterial());
        }
    }

    @Test
    void MalformedBlocksAreRejected()
    {
        // 1. Arrange
        final String[] bodies={"csg union\nsphere 0 0 0 1\n",
            "csg xor\nsphere 0 0 0 1\nend\n",
            "csg union roth\ncsg intersection pov\nend\nend\n",
            "csg union\ntriangles\nend\nend\n"};
        final String path=tempDir()+"reader_mit_csg_malformed.ray";

        for (int i=0;i<4;++i) {
            writeFile(path,bodies[i]);
            SimpleScene scene = new SimpleScene();
            ReaderMitScene reader = new ReaderMitScene();

            // Action / Assert
            expectThrow(Exception.class,() -> reader.importEnvironment(path,scene),"" + i);
        }

        removeFile(path);
    }

    @Test
    void PolySceneBuildsPlacedPolynomialBodies() throws Exception
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/poly_surfaces.ray", scene);

        // Assert
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        final PolynomialSurface torus = (PolynomialSurface)bodies.get(1).getGeometry();
        assertThat(bodies.size()).isEqualTo(3);
        assertThat(bodies.get(1).getGeometry()).isInstanceOf(PolynomialSurface.class);
        expectEq(4, torus.getOrder());
        expectTrue(torus.usesSturmSequences());
        expectDoubleEq(-3.2, torus.getCoefficients()[PolynomialSurface.getTermIndex(4, 2, 0, 0)]);
        expectDoubleEq(-1.7, bodies.get(1).getAffinePlacement().get(0, 3));

        // Action
        // The tilted torus is hit on its outer equator from -x.
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        final boolean firstHitFound = bodies.get(1).doIntersectionFirstHit(
            Ray.fromAffine(new Vector3Dd(-6, 0, 0.5), new Vector3Dd(1, 0, 0)), hit);

        // Assert
        CsgBody saddle = (CsgBody)bodies.get(2);
        assertThat(firstHitFound).isTrue();
        expectNear(6 - 1.7 - 1.6, hit.getHitDistance(), 1e-9);
        expectNear(-1, hit.getNormal().x(), 1e-9);
        assertThat(bodies.get(2)).isInstanceOf(CsgBody.class);
        assertThat(saddle.getLeafCount()).isEqualTo(2);
        expectNe(null, saddle.getLeaf(0).getGeometry() instanceof PolynomialSurface ? saddle.getLeaf(0).getGeometry() : null);

        // Action
        // Below the saddle (z < 0 on its x = 0 line) the cut sphere is solid.
        hit.reset(RayHit.DETAIL_POINT);
        final boolean secondHitFound = saddle.doIntersectionFirstHit(
            Ray.fromAffine(new Vector3Dd(1.7, -5, -0.3), new Vector3Dd(0, 1, 0)), hit);

        // Assert
        assertThat(secondHitFound).isTrue();
        expectNear(5 - Math.sqrt(1.21 - 0.25), hit.getHitDistance(), 1e-9);
    }

    @Test
    void MalformedPolyAndTransformLinesAreRejected()
    {
        // 1. Arrange
        final String[] bodies = {"poly 8\nend\n", "poly 3\nterm 1 2 2 0\nend\n",
            "poly 2\nterm 1 2 0 0\n", "poly 2 fast\nend\n", "poly 2\nsphere 0 0 0 1\nend\n",
            "transform 1 0 0 0 0 1 0 0 0 0 0 0\nsphere 0 0 0 1\n", "transform 1 0 0 0 0 1 0 0 0 0 1 0\n"};
        final String path = tempDir() + "reader_mit_poly_malformed.ray";

        for (int i = 0; i < 7; ++i) {
            writeFile(path, bodies[i]);
            SimpleScene scene = new SimpleScene();
            ReaderMitScene reader = new ReaderMitScene();

            // Action / Assert
            expectThrow(Exception.class, () -> reader.importEnvironment(path, scene), "" + i);
        }

        removeFile(path);
    }

    @Test
    void PatchSceneBuildsDomeAndSheet() throws Exception
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();
        boolean found = false;

        // Action
        reader.importEnvironment(vitralRepositoryRoot() + "/etc/geometry/mitscenes/bezier_patches.ray", scene);

        // Assert
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        final SubdividedBezierPatch quadrant = (SubdividedBezierPatch)bodies.get(1).getGeometry();
        final SubdividedBezierPatch sheet = (SubdividedBezierPatch)bodies.get(5).getGeometry();
        assertThat(bodies.size()).isEqualTo(6);
        assertThat(bodies.get(1).getGeometry()).isInstanceOf(SubdividedBezierPatch.class);
        expectEq(BezierPatchSubdivision.PrecomputedGrid, quadrant.getSubdivision());
        expectEq(10, quadrant.getUSteps());
        assertThat(bodies.get(5).getGeometry()).isInstanceOf(SubdividedBezierPatch.class);
        expectEq(BezierPatchSubdivision.AdaptiveTree, sheet.getSubdivision());

        // Action
        // Straight down onto the dome's pole at height 1.4.
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        for ( int i = 1; i <= 4 && !found; ++i ) {
            found = bodies.get(i).doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(-1.52, 0.03, 5), new Vector3Dd(0, 0, -1)), hit);
        }

        // Assert
        assertThat(found).isTrue();
        expectNear(5 - 1.4, hit.getHitDistance(), 0.02);
        expectGt(hit.getNormal().z(), 0.9);
    }

    @Test
    void MalformedPatchBlocksAreRejected() throws Exception
    {
        // 1. Arrange
        String controls = "";
        for ( int i = 0; i < 16; ++i ) controls += "control " + (i % 4) + " " + (i / 4) + " 0\n";
        final String[] bodies = {"patch curved 4 4\n" + controls + "end\n", "patch grid 0 4\n" + controls + "end\n",
            "patch grid 4 4\ncontrol 0 0 0\nend\n", "patch grid 4 4\n" + controls + "control 0 0 0\nend\n",
            "patch tree 3 3 flatness\n" + controls + "end\n", "csg union\npatch grid 2 2\n" + controls + "end\nend\n"};
        final String camera = "eye 0 5 5\nlookat 0 0 0\nup 0 1 0\n";
        final String path = tempDir() + "reader_mit_patch_malformed.ray";

        for ( int i = 0; i < 6; ++i ) {
            writeFile(path, camera + bodies[i]);
            SimpleScene scene = new SimpleScene();
            ReaderMitScene reader = new ReaderMitScene();

            // Action / Assert
            expectThrow(Exception.class, () -> reader.importEnvironment(path, scene), "" + i);
        }

        // 1. Arrange
        // The same block without the defect is accepted.
        writeFile(path, camera + "patch tree 3 3 flatness 0.05\n" + controls + "end\n");
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();

        // Action
        reader.importEnvironment(path, scene);
        removeFile(path);

        // Assert
        assertThat(scene.getSimpleBodies().size()).isEqualTo(1);
    }

    @Test
    void HeightfieldSceneReadsAltimetryRelativeToTheScene() throws Exception
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();
        // Straight down onto the grid centre (local 32, 32) lands on its height.
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);

        // Action
        reader.importEnvironment(vitralRepositoryRoot() + "/etc/geometry/mitscenes/heightfield_terrain.ray", scene);
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        final HeightFieldSolid terrain = (HeightFieldSolid)bodies.get(0).getGeometry();
        final boolean hitFound = bodies.get(0).doIntersectionFirstHit(
            Ray.fromAffine(new Vector3Dd(0, 0, 10), new Vector3Dd(0, 0, -1)), hit);

        // Assert
        assertThat(bodies.size()).isEqualTo(2);
        assertThat(bodies.get(0).getGeometry()).isInstanceOf(HeightFieldSolid.class);
        expectEq(65, terrain.getColumnCount());
        expectDoubleEq(0.6, terrain.getMinimum().y());
        assertThat(hitFound).isTrue();
        expectNear(10 - 0.15*terrain.getHeight(32, 32), hit.getHitDistance(), 1e-9);
        expectGt(hit.getNormal().z(), 0);
    }

    @Test
    void MalformedHeightfieldLinesAreRejected() throws Exception
    {
        // 1. Arrange
        final String altimetry = tempDir() + "reader_mit_hf.alt";
        writeFile(altimetry, "altimetry 2 2\n0 1\n1 2\n");
        final String camera = "eye 0 5 5\nlookat 0 0 0\nup 0 1 0\n";
        final String[] bodies = {"heightfield\n", "heightfield missing.alt\n",
            "heightfield reader_mit_hf.alt water 3\n", "heightfield reader_mit_hf.alt level 1\n"};
        final String path = tempDir() + "reader_mit_hf.ray";

        for ( int i = 0; i < 4; ++i ) {
            writeFile(path, camera + bodies[i]);
            SimpleScene scene = new SimpleScene();
            ReaderMitScene reader = new ReaderMitScene();

            // Action / Assert
            expectThrow(Exception.class, () -> reader.importEnvironment(path, scene), "" + i);
        }

        // 1. Arrange
        // The same block without the defect is accepted.
        writeFile(path, camera + "heightfield reader_mit_hf.alt water 0.5\n");
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();

        // Action
        reader.importEnvironment(path, scene);
        removeFile(path);
        removeFile(altimetry);

        // Assert
        assertThat(scene.getSimpleBodies().size()).isEqualTo(1);
    }

    @Test
    void given_mitSurfaceWithIndex_when_reading_then_materialKeepsIt() throws Exception
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/glass_lens.ray", scene);

        // Assert
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).isEqualTo(3);
        expectDoubleEq(0.0, bodies.get(1).getMaterial().getRefractionCoefficient());
        expectDoubleEq(0.9, bodies.get(2).getMaterial().getRefractionCoefficient());
        expectDoubleEq(1.5, bodies.get(2).getMaterial().getIndexOfRefraction());
    }

    /** Reads the scene of the lines, written as a file of the temporary folder. */
    private static SimpleScene readLines(String name, String lines) throws Exception
    {
        final String path = tempDir() + name;
        writeFile(path, lines);
        try {
            SimpleScene scene = new SimpleScene();
            new ReaderMitScene().importEnvironment(path, scene);
            return scene;
        }
        finally {
            removeFile(path);
        }
    }

    /** Expects each of the scenes to be rejected. */
    private static void expectRejected(String name, String[] scenes)
    {
        final String path = tempDir() + name;
        for ( int i = 0; i < scenes.length; ++i ) {
            writeFile(path, scenes[i]);
            SimpleScene scene = new SimpleScene();
            ReaderMitScene reader = new ReaderMitScene();

            // Action / Assert
            expectThrow(Exception.class, () -> reader.importEnvironment(path, scene), "" + i);
        }
        removeFile(path);
    }

    @Test
    void given_blobScene_when_reading_then_buildsItsBlobs() throws Exception
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/blob_molecule.ray", scene);

        // Assert
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).isEqualTo(3);
        assertThat(bodies.get(1).getGeometry()).isInstanceOf(BlobSolid.class);
        final BlobSolid atoms = (BlobSolid)bodies.get(1).getGeometry();
        expectDoubleEq(0.6, atoms.getThreshold());
        expectFalse(atoms.usesSturmSequences());
        expectEq(4L, atoms.getComponentCount());
        expectDoubleEq(-0.6, atoms.getComponent(3).getStrength());
        expectDoubleEq(0.7, atoms.getComponent(3).getRadius());
        expectDoubleEq(-0.9, atoms.getComponent(3).getCenter().y());
        assertThat(bodies.get(2)).isInstanceOf(CsgBody.class);
        final CsgBody cut = (CsgBody)bodies.get(2);
        assertThat(cut.getLeafCount()).isEqualTo(2);
        assertThat(cut.getLeaf(0).getGeometry()).isInstanceOf(BlobSolid.class);
        final BlobSolid chain = (BlobSolid)cut.getLeaf(0).getGeometry();
        expectDoubleEq(0.5, chain.getThreshold());
        expectTrue(chain.usesSturmSequences());
        expectEq(4L, chain.getComponentCount());
        // The transform places the csg body
        expectDoubleEq(1.6, cut.getAffinePlacement().get(0, 3));
    }

    @Test
    void given_malformedBlobLines_when_reading_then_rejectsThem()
    {
        // 1. Arrange
        final String[] scenes = {"blob\nend\n", "blob 0.5 fast\nend\n",
            "blob 0.5\ncomponent 1 1 0 0\nend\n", "blob 0.5\ncomponent 1 0 0 0 0\nend\n",
            "blob 0.5\nend\n", "blob 0.5\nsphere 0 0 0 1\nend\n", "blob 0.5\ncomponent 1 1 0 0 0\n"};

        // Action / Assert
        expectRejected("reader_mit_blob_malformed.ray", scenes);
    }

    @Test
    void given_objCommand_when_reading_then_placesTheBodiesOfTheFile() throws Exception
    {
        // 1. Arrange
        final String model = tempDir() + "reader_mit_obj_triangle.obj";
        writeFile(model, "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");

        // Action
        SimpleScene scene = readLines("reader_mit_obj.ray",
            "rotation 0.3 0 0\nobj reader_mit_obj_triangle.obj 1 2 3 2\nrotation 0 0 0\n" +
            "obj \"reader_mit_obj_triangle.obj\" -1 0 0\n");
        removeFile(model);

        // Assert
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).isEqualTo(2);
        assertThat(bodies.get(0).getGeometry()).isInstanceOf(TriangleMeshGroup.class);
        assertThat(bodies.get(0).getMaterial()).isNotNull();
        expectTrue(bodies.get(0).getPosition().equals(new Vector3Dd(1, 2, 3)));
        expectTrue(bodies.get(0).getScale().equals(new Vector3Dd(2, 2, 2)));
        final Matrix4x4d rotation = new Matrix4x4d().eulerAnglesRotation(0.3, 0, 0);
        for ( int row = 0; row < 4; ++row ) {
            for ( int column = 0; column < 4; ++column ) {
                expectNear(rotation.get(row, column), bodies.get(0).getRotation().get(row, column), 1e-12);
            }
        }
        expectTrue(bodies.get(1).getPosition().equals(new Vector3Dd(-1, 0, 0)));
        expectTrue(bodies.get(1).getScale().equals(new Vector3Dd(1, 1, 1)));
        expectDoubleEq(1.0, bodies.get(1).getRotation().get(0, 0));
    }

    @Test
    void given_malformedObjLines_when_reading_then_rejectsThem()
    {
        // 1. Arrange
        final String model = tempDir() + "reader_mit_obj_rejected.obj";
        writeFile(model, "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
        final String[] scenes = {"obj reader_mit_obj_rejected.obj 1 2\n",
            "obj reader_mit_obj_rejected.obj 1 2 3 0\n", "obj reader_mit_obj_missing.obj 0 0 0\n",
            "transform 1 0 0 0 0 1 0 0 0 0 1 0\nobj reader_mit_obj_rejected.obj 0 0 0\n",
            "csg union\nobj reader_mit_obj_rejected.obj 0 0 0\nend\n"};

        // Action / Assert
        expectRejected("reader_mit_obj_malformed.ray", scenes);
        removeFile(model);
    }

    @Test
    void given_polyhedralCommands_when_reading_then_buildsPlacedSolids() throws Exception
    {
        // 1. Arrange
        final String lines = "polybox 1 2 3 2 4 6\nappel 2 0 0 1 0.5\nappel 3 0 0 0\n";

        // Action
        SimpleScene scene = readLines("reader_mit_polyhedral.ray", lines);

        // Assert
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).isEqualTo(3);
        assertThat(bodies.get(0).getGeometry()).isInstanceOf(PolyhedralBoundedSolid.class);
        final double[] box = bodies.get(0).getGeometry().getMinMax();
        final double[] expected = {-1, -2, -3, 1, 2, 3};
        for ( int i = 0; i < 6; ++i ) {
            expectNear(expected[i], box[i], 1e-12);
        }
        expectTrue(bodies.get(0).getPosition().equals(new Vector3Dd(1, 2, 3)));
        // The APPEL objects are centered on the origin.
        final double[] appel = bodies.get(1).getGeometry().getMinMax();
        expectNear(0, appel[0] + appel[3], 1e-12);
        expectNear(0, appel[1] + appel[4], 1e-12);
        expectNear(0, appel[2] + appel[5], 1e-12);
        expectTrue(bodies.get(1).getPosition().equals(new Vector3Dd(0, 0, 1)));
        expectTrue(bodies.get(1).getScale().equals(new Vector3Dd(0.5, 0.5, 0.5)));
        expectTrue(bodies.get(2).getScale().equals(new Vector3Dd(1, 1, 1)));
    }

    @Test
    void given_cubeCylinderAndSmoothPatch_when_reading_then_buildsTheirBodies() throws Exception
    {
        // 1. Arrange
        String lines = "cube 1 2 3 2\ncylinder 0 0 1 1 0.5 2\npatch smooth 3 5\n";
        for ( int i = 0; i < 16; ++i ) lines += "control " + (i % 4) + " " + (i / 4) + " 0\n";
        lines += "end\n";

        // Action
        SimpleScene scene = readLines("reader_mit_cube_cylinder.ray", lines);

        // Assert
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).isEqualTo(3);
        Box cube = (Box)bodies.get(0).getGeometry();
        expectTrue(cube.getSize().equals(new Vector3Dd(2, 2, 2)));
        expectTrue(bodies.get(0).getPosition().equals(new Vector3Dd(1, 2, 3)));
        Cone cylinder = (Cone)bodies.get(1).getGeometry();
        expectDoubleEq(1.0, cylinder.getBottomRadius());
        expectDoubleEq(0.5, cylinder.getTopRadius());
        expectDoubleEq(2.0, cylinder.getHeight());
        expectTrue(bodies.get(1).getPosition().equals(new Vector3Dd(0, 0, 1)));
        SubdividedBezierPatch patch = (SubdividedBezierPatch)bodies.get(2).getGeometry();
        assertThat(patch.getSubdivision()).isEqualTo(BezierPatchSubdivision.SmoothGrid);
        assertThat(patch.getUSteps()).isEqualTo(3);
        assertThat(patch.getVSteps()).isEqualTo(5);
    }

    @Test
    void given_malformedPolyhedralLines_when_reading_then_rejectsThem()
    {
        // 1. Arrange
        final String[] scenes = {"polybox 0 0 0 1 1 0\n", "polybox 0 0 0 1 1\n", "appel 1 0 0\n",
            "appel 2 0 0 0 -1\n", "appel 0 0 0 0\n", "csg union\npolybox 0 0 0 1 1 1\nend\n"};

        // Action / Assert
        expectRejected("reader_mit_polyhedral_malformed.ray", scenes);
    }

    @Test
    void given_blocksWithCommandsOfOtherBlocks_when_reading_then_rejectsThem()
    {
        // 1. Arrange
        final String[] scenes = {"triangles\nv 0 0 0\nq 1 2 3 4\nend\n",
            "quads\nv 0 0 0\nf 1 2 3\nend\n", "triangles\nquads\nend\nend\n",
            "csg union\ncylinder 0 0 0 1 1 1\nsphere 0 0 0 1\nend\n",
            "csg union\nquads\nend\nend\n", "transform 1 0 0 0 0 1 0 0 0 0 1 0\nquads\nend\n"};

        // Action / Assert
        expectRejected("reader_mit_blocks_malformed.ray", scenes);
    }

    @Test
    void given_malformedLines_when_reading_then_theErrorTellsWhatTheyRequire()
        throws Exception
    {
        // 1. Arrange
        final String[][] cases = {
            {"patch uniform 4 4\nsphere 0 0 0 1\n", "patch blocks only hold control lines"},
            {"poly 2\nterm 1 2\n", "term requires a coefficient and three powers"},
            {"patch uniform 4 4\ncontrol 0 0\n", "control requires three finite coordinates"},
            {"triangles\nv 0 0\n", "invalid triangle vertex"},
            {"triangles\nv 0 0 0\nf 1 2 3\n", "invalid triangle face"},
            {"box 1 0 0 0 1 1\n", "box requires ordered minimum and maximum corners"},
            {"halfspace 0 0 0 1\n", "halfspace requires a nonzero normal and constant"},
            {"quadric 1 1 1\n", "quadric requires ten coefficients"},
            {"sphere 0 0 0\n", "sphere requires a center and a radius"},
            {"light 1 1 1 directional 0 0\n", "directional light requires a direction"},
            {"light 1 1 1\n", "light requires a color and a type"},
            {"cylinder 0 0 0 1 1 0\n", "cylinder requires a base center, two radii and a positive height"},
            {"torus 0 0 0 0 1\n", "torus requires a center and two positive radii"},
            {"quads\nv 0 0\n", "invalid quad vertex"},
            {"texture\n", "texture requires a file"},
            {"bumpmap file.png 1\n", "bumpmap requires a file and optionally three scale factors"},
            {"backgroundcubemap missingFolder\n", "could not read the cubemap faces"}};
        final String path = tempDir() + "reader_mit_error_messages.ray";

        // Action / Assert
        for ( String[] malformed : cases ) {
            writeFile(path, malformed[0]);
            String problem = "";
            try {
                new ReaderMitScene().importEnvironment(path, new SimpleScene());
            }
            catch ( Exception e ) {
                problem = e.getMessage();
            }
            assertThat(problem).as(malformed[0])
                .isEqualTo("ReaderMitScene: " + malformed[1]);
        }
        removeFile(path);
    }

    @Test
    void given_noSceneOrNoFile_when_reading_then_isAnError()
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();

        // Action / Assert
        expectThrow(VSDKFatalException.class, () -> reader.importEnvironment(
            vitralRepositoryRoot() + "/etc/geometry/mitscenes/object.ray", null));
        expectThrow(VSDKFatalException.class, () -> reader.importEnvironment(
            "/nonexistent/scene.ray", scene));
    }

    @Test
    void given_surfacesInsideAQuadsBlock_when_reading_then_eachOneHasItsMesh()
        throws Exception
    {
        // 1. Arrange
        final String path = tempDir() + "reader_mit_quads_surfaces.ray";
        writeFile(path, "quads\nv 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nq 0 1 2 3\n" +
            "surface 1 0 0 1 1 0 1 0 0 1\nq 3 2 1 0\nend\n");
        SimpleScene scene = new SimpleScene();

        // Action
        new ReaderMitScene().importEnvironment(path, scene);
        removeFile(path);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(2);
        assertThat(scene.getSimpleBodies().get(0).getGeometry()).isInstanceOf(QuadMesh.class);
        assertThat(scene.getSimpleBodies().get(1).getGeometry()).isInstanceOf(QuadMesh.class);
        expectDoubleEq(1.0, scene.getSimpleBodies().get(1).getMaterial().getDiffuse().r());
        expectDoubleEq(0.0, scene.getSimpleBodies().get(1).getMaterial().getDiffuse().g());
    }

    @Test
    void SphereMapIsReadAsTheActiveBackground() throws Exception
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        String path = VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/spheremap.ray";

        // Action
        new ReaderMitScene().importEnvironment(path, scene);

        // Assert
        assertThat(scene.getActiveBackground()).isInstanceOf(SphereMapBackground.class);
        SphereMapBackground background = (SphereMapBackground)scene.getActiveBackground();
        assertThat(scene.getImages()).hasSize(1);
        assertThat(background.getImage()).isSameAs(scene.getImages().get(0));
        expectEq(512, background.getImage().getXSize());
    }
}
