package vsdk.toolkit.io.geometry.vrml;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.background.SimpleBackground;
import vsdk.toolkit.environment.geometry.curve.PolylineSet;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.point.PointCloud;
import vsdk.toolkit.environment.geometry.surface.ElevationGridSurface;
import vsdk.toolkit.environment.geometry.surface.ExtrusionSurface;
import vsdk.toolkit.environment.geometry.surface.PolygonMesh;
import vsdk.toolkit.environment.geometry.surface.QuadMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.light.DirectionalLight;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.light.SpotLight;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBAPixel;
import vsdk.toolkit.media.image.RGBPixel;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

class WrlSceneImporterTest
{
    private static String diagnosticsText(ArrayList<WrlDiagnostic> diagnostics)
    {
        String text = "";
        for ( int i = 0; i < diagnostics.size(); i++ ) {
            text += diagnostics.get(i).toString();
            text += "\n";
        }
        return text;
    }

    /**
    Reads etc/geometry/vrml/<name> into the scene; the diagnostics of the import
    */
    private static ArrayList<WrlDiagnostic> importScene(String name, SimpleScene scene)
    {
        String url = String.valueOf(vitralRepositoryRoot() + "/etc/geometry/vrml/") + name;
        FilePersistenceElement source;
        try {
            source = new FilePersistenceElement(new File(url), FilePersistenceElement.Mode.READ);
        }
        catch ( IOException e ) {
            source = null;
        }
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        assertThat(source).as(String.valueOf(url)).isNotNull();
        if ( source == null ) {
            return diagnostics;
        }
        WrlDocument document = ReaderWrl.readDocument(source, diagnostics);
        assertThat(document).as(String.valueOf(diagnosticsText(diagnostics))).isNotNull();
        if ( document != null ) {
            WrlSceneImporter.importScene(document, url, null, scene, diagnostics);
        }
        return diagnostics;
    }

    /**
    Reads a VRML text into the scene, as if from etc/geometry/vrml; the diagnostics of the import
    */
    private static ArrayList<WrlDiagnostic> importText(String text, SimpleScene scene)
    {
        String url = String.valueOf(vitralRepositoryRoot() + "/etc/geometry/vrml/inline.wrl");
        FilePersistenceElement source = FilePersistenceElement.ofBytes(
            text.getBytes(StandardCharsets.UTF_8));
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument document = ReaderWrl.readDocument(source, diagnostics);
        assertThat(document).as(String.valueOf(diagnosticsText(diagnostics))).isNotNull();
        if ( document != null ) {
            WrlSceneImporter.importScene(document, url, null, scene, diagnostics);
        }
        return diagnostics;
    }

    /**
    Elements of an array of a mesh; an array the mesh does not have is empty.
    C++ port note: there the arrays are lists, never absent
    */
    private static int lengthOf(double[] values)
    {
        return values == null ? 0 : values.length;
    }

    private static int lengthOf(int[] values)
    {
        return values == null ? 0 : values.length;
    }

    private static void expectNear(Vector3Dd a, Vector3Dd b)
    {
        expectNear(a, b, TOLERANCE);
    }

    private static void expectNear(Vector3Dd a, Vector3Dd b, double tolerance)
    {
        assertThat(a.x()).isCloseTo(b.x(), within(tolerance));
        assertThat(a.y()).isCloseTo(b.y(), within(tolerance));
        assertThat(a.z()).isCloseTo(b.z(), within(tolerance));
    }

    private static void expectColor(ColorRgb color, double r, double g, double b)
    {
        assertThat(color.r()).isCloseTo(r, within(TOLERANCE));
        assertThat(color.g()).isCloseTo(g, within(TOLERANCE));
        assertThat(color.b()).isCloseTo(b, within(TOLERANCE));
    }

    /**
    A VRML point (Y up) in VITRAL coordinates (Z up)
    */
    private static Vector3Dd zUp(double x, double y, double z)
    {
        return new Vector3Dd(x, -z, y);
    }

    /**
    Where the body places a point of its geometry
    */
    private static Vector3Dd placed(SimpleBody body, Vector3Dd local)
    {
        return body.getAffinePlacement().multiply(local);
    }

    private static final double TOLERANCE = 1e-9;

    @Test
    void ImportsPrimitivesAsPrimitives()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importScene("primitives.wrl", scene);
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(0);
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).isEqualTo(5);

        Box box = (bodies.get(0).getGeometry() instanceof Box ? (Box)(bodies.get(0).getGeometry()) : null);
        assertThat(box).isNotNull();
        expectNear(placed(bodies.get(0), new Vector3Dd(1, 0.5, 1.5)), zUp(-3.5, 0.5, 1.5));
        expectColor(bodies.get(0).getMaterial().getDiffuse(), 0.8, 0.2, 0.2);

        Sphere sphere = (bodies.get(1).getGeometry() instanceof Sphere ? (Sphere)(bodies.get(1).getGeometry()) : null);
        assertThat(sphere).isNotNull();
        assertThat(sphere.getRadius()).isEqualTo(1.25);
        expectNear(placed(bodies.get(1), new Vector3Dd(0, 0, 0)), zUp(-1.5, 0, 0));
        assertThat(bodies.get(1).getMaterial().getPhongExponent()).isCloseTo(64.0, within(TOLERANCE));
        expectColor(bodies.get(1).getMaterial().getSpecular(), 1, 1, 1);

        // VITRAL's Cone stands on z = 0: its base centre and apex land where VRML puts them
        Cone cone = (bodies.get(2).getGeometry() instanceof Cone ? (Cone)(bodies.get(2).getGeometry()) : null);
        assertThat(cone).isNotNull();
        assertThat(cone.getBottomRadius()).isEqualTo(1.0);
        assertThat(cone.getTopRadius()).isEqualTo(0.0);
        assertThat(cone.getHeight()).isEqualTo(3.0);
        expectNear(placed(bodies.get(2), new Vector3Dd(0, 0, 0)), zUp(1.5, -1.5, 0));
        expectNear(placed(bodies.get(2), new Vector3Dd(0, 0, 3)), zUp(1.5, 1.5, 0));
        assertThat(bodies.get(2).getMaterial().getOpacity()).isCloseTo(0.75, within(TOLERANCE));

        Cone cylinder = (bodies.get(3).getGeometry() instanceof Cone ? (Cone)(bodies.get(3).getGeometry()) : null);
        assertThat(cylinder).isNotNull();
        assertThat(cylinder.getTopRadius()).isEqualTo(0.75);
        expectNear(placed(bodies.get(3), new Vector3Dd(0, 0, 2.5)), zUp(4.5, 1.25, 0));
        expectColor(bodies.get(3).getMaterial().getAmbient(), 0.4, 0.4, 0.1);
        expectColor(bodies.get(3).getMaterial().getEmission(), 0.1, 0.1, 0);

        // No Appearance: unlit white
        expectColor(bodies.get(4).getMaterial().getEmission(), 1, 1, 1);
        expectColor(bodies.get(4).getMaterial().getDiffuse(), 0, 0, 0);

        assertThat(scene.getCameras().size()).isEqualTo(1);
        expectNear(scene.getActiveCamera().getPosition(), zUp(0, 1, 12));
        expectNear(scene.getActiveCamera().getFront(), new Vector3Dd(0, 1, 0));
    }

    @Test
    void ComposesTransformsAndSharesGeometry()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importScene("transforms.wrl", scene);
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(0);
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).isEqualTo(4);
        assertThat(bodies.get(0).getGeometry()).isEqualTo(bodies.get(1).getGeometry());
        assertThat(bodies.get(0).getGeometry()).isEqualTo(bodies.get(2).getGeometry());
        assertThat(bodies.get(0).getName().equals("ball")).isTrue();

        expectNear(placed(bodies.get(0), new Vector3Dd(0, 0, 0)), zUp(-5, 0, 0));
        // 90 degrees about +Z around (1, 0, 0) takes the origin to (1, -1, 0)
        expectNear(placed(bodies.get(1), new Vector3Dd(0, 0, 0)), zUp(1, -1, 0));
        // The scaled sphere keeps its orientation (no reflection)
        assertThat(bodies.get(2).getAffinePlacement().determinant()).isGreaterThan(0.0);
        // Four nested levels: centre (0, 5, 0), half the size
        expectNear(placed(bodies.get(3), new Vector3Dd(0, 0, 0)), zUp(0, 5, 0));
        Vector3Dd edge = placed(bodies.get(3), new Vector3Dd(1, 0, 0)).subtract(placed(bodies.get(3), new Vector3Dd(0, 0, 0)));
        assertThat(edge.length()).isCloseTo(0.5, within(TOLERANCE));
    }

    /**
    The quarter colors of earthPixel.wrl, sampled where VRML puts them (6.43: u = 0 at -Z, counterclockwise from +Y)
    */
    @Test
    void SphereTextureFollowsTheVrmlConvention()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importScene("earthPixel.wrl", scene);
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(0);
        assertThat(scene.getSimpleBodies().size()).isEqualTo(1);
        SimpleBody body = scene.getSimpleBodies().get(0);
        Image texture = body.getTexture();
        assertThat(texture).isNotNull();
        assertThat(texture.getXSize()).isEqualTo(8);
        assertThat(texture.getYSize()).isEqualTo(4);

        double s = Math.sqrt(0.5);
        // VRML direction, expected u, and the red, green and blue of its quarter
        double[][] samples = {
            { -s, 0, -s, 0.125, 0xC0, 0x00 },
            { -s, 0, s, 0.375, 0x00, 0xC0 },
            { s, 0, s, 0.625, 0x00, 0x00 },
            { s, 0, -s, 0.875, 0xC0, 0xC0 }
        };
        for ( int i = 0; i < 4; i++ ) {
            Vector3Dd direction = zUp(samples[i][0], samples[i][1], samples[i][2]);
            RayHit hit = new RayHit(RayHit.DETAIL_UV, false);
            assertThat(body.doIntersectionFirstHit(Ray.fromAffine(direction.multiply(20.0), direction.multiply(-1.0)), hit)).isTrue();
            double u = hit.getU() - Math.floor(hit.getU());
            assertThat(u).as(String.valueOf("sample " + i)).isCloseTo(samples[i][3], within(1e-6));
            assertThat(hit.getV()).isCloseTo(0.5, within(1e-6));
            // The row the shaders sample: row 0 at v = 1
            RGBPixel pixel = texture.getPixelRgb((int)(u * 8.0), (int)((1.0 - hit.getV()) * 4.0));
            assertThat((double)(pixel.getR() & 0xFF)).as(String.valueOf("sample " + i)).isEqualTo(samples[i][4]);
            assertThat((double)(pixel.getG() & 0xFF)).as(String.valueOf("sample " + i)).isEqualTo(samples[i][5]);
        }
        // The lighter top row is up (+Y in VRML)
        Vector3Dd up = zUp(0.1, 1, 0).normalized();
        RayHit hit = new RayHit(RayHit.DETAIL_UV, false);
        assertThat(body.doIntersectionFirstHit(Ray.fromAffine(up.multiply(20.0), up.multiply(-1.0)), hit)).isTrue();
        assertThat(hit.getV()).isGreaterThan(0.75);
        RGBPixel pixel = texture.getPixelRgb(0, (int)((1.0 - hit.getV()) * 4.0));
        assertThat(pixel.getR() & 0xFF).isEqualTo(0xFF);
    }

    @Test
    void ImportsLightsCamerasAndReportsLosses()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importScene("lightsAndBackground.wrl", scene);
        ArrayList<Light> lights = scene.getLights();
        assertThat(lights.size()).isEqualTo(3);
        PointLight point = (lights.get(0) instanceof PointLight ? (PointLight)(lights.get(0)) : null);
        assertThat(point).isNotNull();
        expectNear(point.getPosition(), zUp(0, 5, 0));
        expectColor(point.getEmission(), 0.8, 0.72, 0.64);
        SpotLight spot = (lights.get(1) instanceof SpotLight ? (SpotLight)(lights.get(1)) : null);
        assertThat(spot).isNotNull();
        assertThat(spot.getRadius()).isCloseTo(Math.cos(0.5), within(TOLERANCE));
        assertThat(spot.getFalloff()).isCloseTo(Math.cos(0.7), within(TOLERANCE));
        expectNear(spot.getPointsAt().subtract(spot.getPosition()), zUp(-0.5, -1, -0.5));
        assertThat((lights.get(2) instanceof DirectionalLight ? (DirectionalLight)(lights.get(2)) : null)).isNotNull();

        assertThat(scene.getCameras().size()).isEqualTo(2);
        assertThat(scene.getActiveCamera()).isEqualTo(scene.getCameras().get(0));
        assertThat(scene.getCameras().get(1).getName().equals("Side")).isTrue();
        assertThat(scene.getSimpleBodies().size()).isEqualTo(2);
        assertThat((scene.getActiveBackground() instanceof SimpleBackground ? (SimpleBackground)(scene.getActiveBackground()) : null)).isNotNull();

        // Panorama URLs, Fog, the PointLight attenuation, the DirectionalLight ambientIntensity and scope
        int[] lines = { 15, 36, 38, 50, 50 };
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(5);
        for ( int i = 0; i < 5; i++ ) {
            assertThat(diagnostics.get(i).isError()).isFalse();
            assertThat(diagnostics.get(i).getLine()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(lines[i]);
        }
    }

    @Test
    void BehaviourHasNoEffectOnTheScene()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importScene("behaviourKept.wrl", scene);
        assertThat(scene.getSimpleBodies().size()).isEqualTo(2);
        assertThat(scene.getLights().size()).isEqualTo(0);
        // Sound and MovieTexture
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(2);
    }

    @Test
    void ImportsEveryCombinationOfCapsAsTheParts()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importScene("capsCombinations.wrl", scene);
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(0);
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).isEqualTo(12);

        // Cylinders: side, top and bottom in binary order, TRUE first; then Cones: side and bottom
        for ( int i = 0; i < 12; i++ ) {
            Cone cone = (bodies.get(i).getGeometry() instanceof Cone ? (Cone)(bodies.get(i).getGeometry()) : null);
            assertThat(cone).as(String.valueOf(i)).isNotNull();
            boolean cylinder = i < 8;
            int k = cylinder ? i : i - 8;
            boolean side = cylinder ? k < 4 : k < 2;
            boolean top = cylinder && k % 4 < 2;
            boolean bottom = k % 2 == 0;
            assertThat(cone.hasSide()).as(String.valueOf(i)).isEqualTo(side);
            assertThat(cone.hasTop()).as(String.valueOf(i)).isEqualTo(top);
            assertThat(cone.hasBottom()).as(String.valueOf(i)).isEqualTo(bottom);
            assertThat(cone.isClosed()).as(String.valueOf(i)).isEqualTo(cylinder ? i == 0 : k == 0);
            // VRML's top, at y = h/2, is VITRAL's z = height
            Vector3Dd translation = cylinder ? zUp(2 * k, 3, 0) : zUp(2 * k, 0, 0);
            expectNear(placed(bodies.get(i), new Vector3Dd(0, 0, cone.getHeight())), translation.add(zUp(0, 0.75, 0)));
        }
    }

    @Test
    void ImportsFaceSetsWithoutSplittingTheirFaces()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importScene("indexedFaceSets.wrl", scene);
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(8);

        // triangles: the last face has no -1
        TriangleMesh triangles = (bodies.get(0).getGeometry() instanceof TriangleMesh ? (TriangleMesh)(bodies.get(0).getGeometry()) : null);
        assertThat(triangles).isNotNull();
        assertThat(triangles.getNumVertices()).isEqualTo(4);
        assertThat(triangles.getNumTriangles()).isEqualTo(2);
        assertThat(lengthOf(triangles.getVertexNormals())).isEqualTo(0);

        // quads: a cube with a color per vertex
        QuadMesh quads = (bodies.get(1).getGeometry() instanceof QuadMesh ? (QuadMesh)(bodies.get(1).getGeometry()) : null);
        assertThat(quads).isNotNull();
        assertThat(quads.getNumVertices()).isEqualTo(8);
        assertThat(quads.getNumQuads()).isEqualTo(6);
        assertThat(lengthOf(quads.getVertexColors())).isEqualTo(24);
        assertThat(quads.getVertexColors()[3 * 5]).isEqualTo(1.0);
        assertThat(quads.getVertexColors()[3 * 5 + 1]).isEqualTo(0.0);
        assertThat(quads.getVertexColors()[3 * 5 + 2]).isEqualTo(1.0);

        // mixed and concave: polygons kept
        PolygonMesh mixed = (bodies.get(2).getGeometry() instanceof PolygonMesh ? (PolygonMesh)(bodies.get(2).getGeometry()) : null);
        assertThat(mixed).isNotNull();
        assertThat(mixed.getVertexCount()).isEqualTo(12);
        assertThat(mixed.getFaceCount()).isEqualTo(3);
        assertThat(mixed.getFace(0).size()).isEqualTo(5);
        assertThat(mixed.getFace(1).size()).isEqualTo(4);
        assertThat(mixed.getFace(2).size()).isEqualTo(3);
        assertThat(mixed.isConvex()).isTrue();
        assertThat(mixed.isSolid()).isFalse();
        PolygonMesh concave = (bodies.get(3).getGeometry() instanceof PolygonMesh ? (PolygonMesh)(bodies.get(3).getGeometry()) : null);
        assertThat(concave).isNotNull();
        assertThat(concave.getVertexCount()).isEqualTo(6);
        assertThat(concave.getFace(0).size()).isEqualTo(6);
        assertThat(concave.isConvex()).isFalse();

        // faceColors: points 1 and 2 are on faces of different colors, so they are split
        QuadMesh faceColors = (bodies.get(4).getGeometry() instanceof QuadMesh ? (QuadMesh)(bodies.get(4).getGeometry()) : null);
        assertThat(faceColors).isNotNull();
        assertThat(faceColors.getNumVertices()).isEqualTo(8);
        assertThat(faceColors.getNumQuads()).isEqualTo(2);
        // First face blue (colorIndex 1), second red
        assertThat(faceColors.getVertexColors()[2]).isEqualTo(1.0);
        assertThat(faceColors.getVertexColors()[3 * 4]).isEqualTo(1.0);
        assertThat(faceColors.getQuadIndices()[4]).isEqualTo(6);
        assertThat(faceColors.getQuadIndices()[7]).isEqualTo(7);

        // explicitNormals: normals kept; ccw FALSE reverses the faces
        QuadMesh bent = (bodies.get(5).getGeometry() instanceof QuadMesh ? (QuadMesh)(bodies.get(5).getGeometry()) : null);
        assertThat(bent).isNotNull();
        assertThat(lengthOf(bent.getVertexNormals())).isEqualTo(12);
        assertThat(bent.getVertexNormals()[0]).isEqualTo(-0.3);
        QuadMesh clockwise = (bodies.get(6).getGeometry() instanceof QuadMesh ? (QuadMesh)(bodies.get(6).getGeometry()) : null);
        assertThat(clockwise).isNotNull();
        assertThat(clockwise.getQuadIndices()[0]).isEqualTo(3);
        assertThat(clockwise.getQuadIndices()[3]).isEqualTo(0);

        // texturedQuad: texture coordinates through texCoordIndex
        QuadMesh textured = (bodies.get(7).getGeometry() instanceof QuadMesh ? (QuadMesh)(bodies.get(7).getGeometry()) : null);
        assertThat(textured).isNotNull();
        assertThat(lengthOf(textured.getVertexUvs())).isEqualTo(8);
        assertThat(textured.getVertexUvs()[4]).isEqualTo(1.0);
        assertThat(textured.getVertexUvs()[5]).isEqualTo(1.0);

        // Only the crease angle without normals is a loss of the face sets
        String text = diagnosticsText(diagnostics);
        assertThat(text).as(String.valueOf(text)).contains("creaseAngle is not applied");
        assertThat(text).as(String.valueOf(text)).doesNotContain("faces with fewer than 3");
        assertThat(text).as(String.valueOf(text)).doesNotContain("IndexedFaceSet is not imported");
    }

    @Test
    void ImportsElevationGridsAsSurfaces()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importScene("elevationGrid.wrl", scene);
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(2);

        ElevationGridSurface first = (bodies.get(0).getGeometry() instanceof ElevationGridSurface ? (ElevationGridSurface)(bodies.get(0).getGeometry()) : null);
        assertThat(first).isNotNull();
        assertThat(first.getXDimension()).isEqualTo(5);
        assertThat(first.getZDimension()).isEqualTo(4);
        assertThat(first.getZSpacing()).isEqualTo(1.25);
        assertThat(first.getHeight(2, 1)).isEqualTo(1.5);
        assertThat(first.getColors().size()).isEqualTo(20);
        assertThat(first.isColorPerVertex()).isTrue();
        assertThat(first.isSolid()).isFalse();
        assertThat(first.getPolygonCount()).isEqualTo(2 * 4 * 3);
        // Point (2, 1) of the grid, in VITRAL's Z up
        expectNear(placed(bodies.get(0), new Vector3Dd(2, 1.5, 1.25)), zUp(2, 1.5, 1.25));

        ElevationGridSurface second = (bodies.get(1).getGeometry() instanceof ElevationGridSurface ? (ElevationGridSurface)(bodies.get(1).getGeometry()) : null);
        assertThat(second).isNotNull();
        assertThat(second.isColorPerVertex()).isFalse();
        assertThat(second.getColors().size()).isEqualTo(4);

        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(1);
        assertThat(String.valueOf(diagnostics.get(0).getMessage())).contains("creaseAngle");
    }

    @Test
    void ImportsExtrusionsAsSurfaces()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importScene("extrusion.wrl", scene);
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(4);
        for ( int i = 0; i < 4; i++ ) {
            assertThat((bodies.get(i).getGeometry() instanceof ExtrusionSurface ? (ExtrusionSurface)(bodies.get(i).getGeometry()) : null)).isNotNull();
        }
        ExtrusionSurface defaults = (bodies.get(0).getGeometry() instanceof ExtrusionSurface ? (ExtrusionSurface)(bodies.get(0).getGeometry()) : null);
        assertThat(defaults.getCrossSection().size()).isEqualTo(5);
        assertThat(defaults.getSpine().size()).isEqualTo(2);
        assertThat(defaults.hasBeginCap()).isTrue();
        ExtrusionSurface vase = (bodies.get(1).getGeometry() instanceof ExtrusionSurface ? (ExtrusionSurface)(bodies.get(1).getGeometry()) : null);
        assertThat(vase.getScales().size()).isEqualTo(5);
        assertThat(vase.hasEndCap()).isFalse();
        ExtrusionSurface twisted = (bodies.get(3).getGeometry() instanceof ExtrusionSurface ? (ExtrusionSurface)(bodies.get(3).getGeometry()) : null);
        assertThat(twisted.getOrientationAngles().size()).isEqualTo(4);
        assertThat(twisted.getOrientationAngles().get(3)).isEqualTo(1.5);

        // The ring is closed: its boundary representation is a solid
        ExtrusionSurface ring = (bodies.get(2).getGeometry() instanceof ExtrusionSurface ? (ExtrusionSurface)(bodies.get(2).getGeometry()) : null);
        PolyhedralBoundedSolid solid = ring.exportToPolyhedralBoundedSolid();
        assertThat(solid).isNotNull();

        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(1);
        assertThat(String.valueOf(diagnostics.get(0).getMessage())).contains("creaseAngle");
    }

    @Test
    void ImportsLinesAndPointsWithAPickRadius()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importScene("linesAndPoints.wrl", scene);
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(3);
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(0);

        PolylineSet first = (bodies.get(0).getGeometry() instanceof PolylineSet ? (PolylineSet)(bodies.get(0).getGeometry()) : null);
        assertThat(first).isNotNull();
        assertThat(first.getPolylines().size()).isEqualTo(2);
        assertThat(first.getPolylines().get(1).size()).isEqualTo(5);
        assertThat(first.isColorPerVertex()).isTrue();
        assertThat(first.getColors().size()).isEqualTo(8);
        assertThat(first.getColors().get(4).r()).isEqualTo(0.0);
        assertThat(first.getColors().get(4).b()).isEqualTo(1.0);
        // A two hundredth of the diagonal of the points' box, 3 x 3
        assertThat(first.getPickRadius()).isCloseTo(Math.sqrt(18.0) / 200.0, within(1e-12));
        assertThat(first.getSegmentCount()).isEqualTo(3 + 4);

        PolylineSet second = (bodies.get(1).getGeometry() instanceof PolylineSet ? (PolylineSet)(bodies.get(1).getGeometry()) : null);
        assertThat(second).isNotNull();
        assertThat(second.isColorPerVertex()).isFalse();
        assertThat(second.getColors().size()).isEqualTo(2);
        assertThat(second.getColors().get(1).b()).isEqualTo(1.0);

        PointCloud cloud = (bodies.get(2).getGeometry() instanceof PointCloud ? (PointCloud)(bodies.get(2).getGeometry()) : null);
        assertThat(cloud).isNotNull();
        assertThat(cloud.getPoints().size()).isEqualTo(8);
        assertThat(cloud.getColors().size()).isEqualTo(8);
        expectNear(placed(bodies.get(2), new Vector3Dd(1, 1, 1)), zUp(4, 0, 1));

        // Lines and points without a Material are unlit white
        assertThat(bodies.get(0).getMaterial().getEmission().r()).isEqualTo(1.0);
        assertThat(bodies.get(0).getMaterial().getDiffuse().r()).isEqualTo(0.0);
    }

    @Test
    void LineColorsSplitPointsAndMaterialsAreEmissiveOnly()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importText(
            "#VRML V2.0 utf8\n"
            + "Shape {\n"
            + "  appearance Appearance { material Material { diffuseColor 1 0 0 emissiveColor 0 0.5 0 } }\n"
            + "  geometry IndexedLineSet {\n"
            + "    coord Coordinate { point [ 0 0 0, 1 0 0, 2 0 0 ] }\n"
            + "    coordIndex [ 0 1 -1, 1 2 -1, 0 -1, 2 7 -1 ]\n"
            + "    color Color { color [ 1 0 0, 0 1 0, 0 0 1 ] }\n"
            + "    colorIndex [ 0 1 -1, 2 0 -1 ]\n"
            + "  }\n"
            + "}\n", scene);
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(1);
        PolylineSet lines = (bodies.get(0).getGeometry() instanceof PolylineSet ? (PolylineSet)(bodies.get(0).getGeometry()) : null);
        assertThat(lines).isNotNull();
        // Point 1 is green in the first polyline and blue in the second: it is split
        assertThat(lines.getPoints().size()).isEqualTo(4);
        assertThat(lines.getPolylines().get(1).get(0)).isEqualTo(3);
        assertThat(lines.getColors().get(1).g()).isEqualTo(1.0);
        assertThat(lines.getColors().get(3).b()).isEqualTo(1.0);
        assertThat(lines.getColors().get(2).r()).isEqualTo(1.0);
        assertThat(bodies.get(0).getMaterial().getDiffuse().r()).isEqualTo(0.0);
        assertThat(bodies.get(0).getMaterial().getEmission().g()).isEqualTo(0.5);
        // The single point and the index out of range
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(1);
        assertThat(String.valueOf(diagnostics.get(0).getMessage())).contains("are dropped: 2");
    }

    @Test
    void ImportsNonUniformScales()
    {
        // As in NIST's TextureTransform tests: the inverse of this placement used to
        // end in a last row off [0 0 0 1] by a rounding, and the Shape was left out
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importText(
            "#VRML V2.0 utf8\n"
            + "Transform {\n"
            + "  scale 0.615111 0.615111 0.615112\n"
            + "  translation -8 -3 2\n"
            + "  children Shape { geometry Box { } }\n"
            + "}\n", scene);
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();
        assertThat(bodies.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(1);
        assertThat(diagnostics.size()).as(String.valueOf(diagnosticsText(diagnostics))).isEqualTo(0);
        expectNear(placed(bodies.get(0), new Vector3Dd(1, 1, 1)), zUp(-8 + 0.615111, -3 + 0.615111, 2 + 0.615112));
    }

    @Test
    void ReportsTheGeometryDataThatCanNotBeUsed()
    {
        String[][] cases = {
            { "IndexedFaceSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } coordIndex [ 0 1 -1 0 1 9 -1 ] }", "0",
                "line 2: warning: 2 faces with fewer than 3 vertices or indexes out of range are dropped\nline 2: warning: IndexedFaceSet without valid faces is not imported\n" },
            { "IndexedFaceSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } coordIndex [ 0 1 2 ] color Color { color [ 1 0 0 ] } colorIndex [ 0 5 0 ] }", "1",
                "line 2: warning: normal, color or texture coordinate indexes out of range are ignored\n" },
            { "ElevationGrid { xDimension 2 zDimension 2 height [ 0 1 2 ] }", "0",
                "line 2: warning: ElevationGrid whose height, color, normal or texCoord sizes do not match the grid is not imported\n" },
            { "IndexedLineSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } coordIndex [ 0 9 -1 ] }", "0",
                "line 2: warning: IndexedLineSet polylines with fewer than 2 points or indexes out of range are dropped: 1\nline 2: warning: IndexedLineSet without valid polylines is not imported\n" },
            { "IndexedLineSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } coordIndex [ 0 1 -1 ] color Color { color [ 1 0 0 ] } colorIndex [ 0 5 -1 ] }", "1",
                "line 2: warning: IndexedLineSet colorIndex out of range: those points are white\n" },
            { "PointSet { }", "0",
                "line 2: warning: PointSet without points is not imported\n" },
            { "PointSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } color Color { color [ 1 0 0 ] } }", "1",
                "line 2: warning: PointSet with fewer colors than points: its colors are left out\n" },
            { "PointSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } color Color { color [ 1 0 0, 0 1 0, 0 0 1, 1 1 1 ] } }", "1",
                "" },
            { "Text { string \"hello\" }", "0",
                "line 2: warning: Text is not imported yet\n" }
        };
        for ( String[] each : cases ) {
            SimpleScene scene = new SimpleScene();
            ArrayList<WrlDiagnostic> diagnostics = importText(
                "#VRML V2.0 utf8\nShape { geometry " + each[0] + " }\n", scene);
            assertThat(String.valueOf(scene.getSimpleBodies().size())).as(each[0]).isEqualTo(each[1]);
            assertThat(diagnosticsText(diagnostics)).as(each[0]).isEqualTo(each[2]);
        }
    }

    @Test
    void KeepsColorsAndTextureCoordinatesOfTriangles()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importText(
            "#VRML V2.0 utf8\n"
            + "Shape { geometry IndexedFaceSet {\n"
            + "  coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] }\n"
            + "  coordIndex [ 0 1 2 -1 ]\n"
            + "  color Color { color [ 1 0 0, 0 1 0, 0 0 1 ] }\n"
            + "  texCoord TextureCoordinate { point [ 0 0, 0.5 0, 0 0.25 ] }\n"
            + "} }\n", scene);
        assertThat(scene.getSimpleBodies()).as(diagnosticsText(diagnostics)).hasSize(1);
        TriangleMesh mesh = (TriangleMesh)scene.getSimpleBodies().get(0).getGeometry();
        assertThat(mesh.getVertexColors()).containsExactly(1, 0, 0, 0, 1, 0, 0, 0, 1);
        assertThat(mesh.getVertexUvs()).containsExactly(0, 0, 0.5, 0, 0, 0.25);
    }

    @Test
    void CornersOfTheSameColorShareTheCopyOfAPoint()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importText(
            "#VRML V2.0 utf8\n"
            + "Shape { geometry IndexedLineSet {\n"
            + "  coord Coordinate { point [ 0 0 0, 1 0 0, 2 0 0 ] }\n"
            + "  coordIndex [ 0 1 -1 2 1 -1 0 1 -1 ]\n"
            + "  color Color { color [ 1 0 0, 0 1 0 ] }\n"
            + "  colorIndex [ 0 0 -1 1 1 -1 0 1 -1 ]\n"
            + "} }\n", scene);
        assertThat(scene.getSimpleBodies()).as(diagnosticsText(diagnostics)).hasSize(1);
        PolylineSet lines = (PolylineSet)scene.getSimpleBodies().get(0).getGeometry();
        // Point 1 is red and green: one copy, used by the last two polylines
        assertThat(lines.getPoints()).hasSize(4);
        assertThat(lines.getPolylines().get(0).get(1)).isEqualTo(1);
        assertThat(lines.getPolylines().get(1).get(1)).isEqualTo(3);
        assertThat(lines.getPolylines().get(2).get(1)).isEqualTo(3);
    }

    @Test
    void PixelTexturesOfOneAndTwoComponentsAreGray()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importText(
            "#VRML V2.0 utf8\n"
            + "Shape { appearance Appearance { material Material { } texture PixelTexture { image 1 2 1 0x20 0x40 } }\n"
            + "  geometry Sphere { } }\n"
            + "Shape { appearance Appearance { material Material { } texture PixelTexture { image 1 1 2 0x8033 } }\n"
            + "  geometry Sphere { } }\n"
            + "Shape { appearance Appearance { material Material { } texture PixelTexture { } }\n"
            + "  geometry Sphere { } }\n", scene);
        assertThat(scene.getSimpleBodies()).as(diagnosticsText(diagnostics)).hasSize(3);
        assertThat(diagnostics).as(diagnosticsText(diagnostics)).isEmpty();
        // SFImage starts at the lower left; the top row of a VITRAL image is the first
        Image gray = scene.getSimpleBodies().get(0).getTexture();
        assertThat(gray).isNotNull();
        RGBPixel pixel = new RGBPixel();
        gray.getPixelRgb(0, 1, pixel);
        assertThat(pixel.getR() & 0xFF).isEqualTo(0x20);
        assertThat(pixel.getB() & 0xFF).isEqualTo(0x20);
        gray.getPixelRgb(0, 0, pixel);
        assertThat(pixel.getG() & 0xFF).isEqualTo(0x40);
        RGBAImageUncompressed withAlpha = (RGBAImageUncompressed)scene.getSimpleBodies().get(1).getTexture();
        assertThat(withAlpha).isNotNull();
        RGBAPixel texel = new RGBAPixel();
        withAlpha.getPixelRgba(0, 0, texel);
        assertThat(texel.getR() & 0xFF).isEqualTo(0x80);
        assertThat(texel.getG() & 0xFF).isEqualTo(0x80);
        assertThat(texel.getB() & 0xFF).isEqualTo(0x80);
        assertThat(texel.getA() & 0xFF).isEqualTo(0x33);
        // The default image, 0 0 0, has no pixels
        assertThat(scene.getSimpleBodies().get(2).getTexture()).isNull();
    }

    @Test
    void ReportsTheTextureFeaturesThatAreNotApplied()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importText(
            "#VRML V2.0 utf8\n"
            + "Shape { appearance Appearance { textureTransform TextureTransform { scale 2 2 }\n"
            + "  texture DEF T PixelTexture { repeatS FALSE image 1 1 1 0x20 } }\n"
            + "  geometry Box { } }\n"
            + "Shape { appearance Appearance { material Material { } texture USE T }\n"
            + "  geometry IndexedFaceSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } coordIndex [ 0 1 2 ] } }\n",
            scene);
        assertThat(scene.getSimpleBodies()).hasSize(2);
        assertThat(diagnosticsText(diagnostics))
            .contains("line 2: warning: TextureTransform is not applied\n")
            .contains("line 3: warning: texture clamping (repeatS or repeatT FALSE) is not applied\n")
            .contains("line 2: warning: an unlit texture is imported as a lit diffuse one\n")
            .contains("line 4: warning: Box takes its texture with VITRAL's texture coordinates, "
                + "which differ from VRML's\n")
            .contains("line 6: warning: IndexedFaceSet without texCoord has no texture coordinates: "
                + "VRML's default mapping is not generated yet\n");
        assertThat(diagnostics).hasSize(5);
    }

    @Test
    void OnlyTheFirstBackgroundAndTheLightsThatAreOnAreImported()
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<WrlDiagnostic> diagnostics = importText(
            "#VRML V2.0 utf8\n"
            + "PointLight { on FALSE }\n"
            + "PointLight { location 1 2 3 }\n"
            + "Background { skyColor [ 1 0 0, 0 0 1 ] skyAngle 1.5 frontUrl \"front.png\" }\n"
            + "Background { skyColor 0 1 0 }\n"
            + "Inline { url \"other.wrl\" }\n", scene);
        assertThat(scene.getLights()).hasSize(1);
        expectNear(scene.getLights().get(0).getPosition(), zUp(1, 2, 3));
        assertThat(scene.getActiveBackground()).isNotNull();
        expectColor(scene.getActiveBackground().colorInDireccion(new Vector3Dd(0, 0, 1)), 1, 0, 0);
        assertThat(diagnosticsText(diagnostics)).isEqualTo(
            "line 4: warning: the sky and ground gradients of Background give only the first sky color\n"
            + "line 4: warning: a Background panorama with fewer than six images is left out\n"
            + "line 6: warning: Inline is left out: there is no resource provider\n");
    }
}
