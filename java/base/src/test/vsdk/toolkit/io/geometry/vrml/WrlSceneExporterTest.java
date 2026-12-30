package vsdk.toolkit.io.geometry.vrml;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.background.FixedBackground;
import vsdk.toolkit.environment.background.SimpleBackground;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.curve.PolylineSet;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidModeler;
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
import vsdk.toolkit.environment.light.AmbientLight;
import vsdk.toolkit.environment.light.DirectionalLight;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.light.SpotLight;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBAPixel;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

class WrlSceneExporterTest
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

    private static String write(WrlDocument document, int significantDigits)
    {
        ByteArrayOutputStream output = new ByteArrayOutputStream();
        FilePersistenceElement target;
        try {
            target = new FilePersistenceElement(output);
        }
        catch ( IOException e ) {
            throw new IllegalStateException(e);
        }
        assertThat(WriterWrl.writeDocument(document, target, significantDigits)).isTrue();
        return new String(output.toByteArray(), StandardCharsets.UTF_8);
    }

    /**
    The scene as VRML text; the losses go to the diagnostics
    */
    private static String exportText(SimpleScene scene, ArrayList<WrlDiagnostic> diagnostics)
    {
        return exportText(scene, diagnostics, new WrlExportConfiguration());
    }

    private static String exportText(SimpleScene scene, ArrayList<WrlDiagnostic> diagnostics, WrlExportConfiguration configuration)
    {
        WrlDocument document = WrlSceneExporter.exportScene(scene, configuration, diagnostics);
        String text = write(document, configuration.getSignificantDigits());
        return text;
    }

    private static WrlDocument read(String text, ArrayList<WrlDiagnostic> diagnostics)
    {
        FilePersistenceElement source = FilePersistenceElement.ofBytes(
            text.getBytes(StandardCharsets.UTF_8));
        WrlDocument document = ReaderWrl.readDocument(source, diagnostics);
        assertThat(document).as(diagnosticsText(diagnostics)).isNotNull();
        return document;
    }

    private static ArrayList<WrlDiagnostic> importText(String text, SimpleScene scene)
    {
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        WrlDocument document = read(text, diagnostics);
        if ( document != null ) {
            WrlSceneImporter.importScene(document, "", null, scene, diagnostics);
        }
        return diagnostics;
    }

    private static ArrayList<WrlDiagnostic> importFile(String name, SimpleScene scene)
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
        if ( document != null ) {
            WrlSceneImporter.importScene(document, url, null, scene, diagnostics);
        }
        return diagnostics;
    }

    private static boolean contains(String text, String part)
    {
        return text.contains(part);
    }

    private static int occurrences(String text, String part)
    {
        int count = 0;
        for ( int at = text.indexOf(part); at != -1; at = text.indexOf(part, at + 1) ) {
            count++;
        }
        return count;
    }

    private static boolean reported(ArrayList<WrlDiagnostic> diagnostics, String part)
    {
        for ( int i = 0; i < diagnostics.size(); i++ ) {
            if ( contains(diagnostics.get(i).getMessage(), part) ) {
                return true;
            }
        }
        return false;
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

    private static void expectColorNear(ColorRgb a, ColorRgb b)
    {
        assertThat(a.r()).isCloseTo(b.r(), within(TOLERANCE));
        assertThat(a.g()).isCloseTo(b.g(), within(TOLERANCE));
        assertThat(a.b()).isCloseTo(b.b(), within(TOLERANCE));
    }

    private static void expectMatrixNear(Matrix4x4d a, Matrix4x4d b)
    {
        expectMatrixNear(a, b, TOLERANCE);
    }

    private static void expectMatrixNear(Matrix4x4d a, Matrix4x4d b, double tolerance)
    {
        for ( int row = 0; row < 4; row++ ) {
            for ( int column = 0; column < 4; column++ ) {
                assertThat(a.get(row, column)).as(String.valueOf(row + ", " + column)).isCloseTo(b.get(row, column), within(tolerance));
            }
        }
    }

    private static Matrix4x4d affineInverse(Matrix4x4d forward)
    {
        Matrix4x4d inverse = forward.inverse();
        double[][] values = new double[4][4];
        for ( int row = 0; row < 4; row++ ) {
            for ( int column = 0; column < 4; column++ ) {
                values[row][column] = row < 3 ? inverse.get(row, column) : (column < 3 ? 0.0 : 1.0);
            }
        }
        return new Matrix4x4d(values);
    }

    /**
    A different placement for each body, with rotations and a non-uniform scale along rotated axes
    */
    private static Matrix4x4d placementOf(int index)
    {
        return new Matrix4x4d().translation(index, 2.0 - index, 0.5 * index)
            .multiply(new Matrix4x4d().axisRotation(0.3 + 0.2 * index, new Vector3Dd(1, 2, 3).normalized()))
            .multiply(new Matrix4x4d().scale(1.0 + 0.1 * index, 2.0, 0.5))
            .multiply(new Matrix4x4d().axisRotation(0.4, new Vector3Dd(0, 1, 1).normalized()));
    }

    private static SimpleMaterial materialOf(int index)
    {
        ColorRgb diffuse = new ColorRgb(0.8, 0.1 * index, 0.3);
        return new SimpleMaterial(new SimpleMaterial()
            .withName(String.valueOf("paint") + String.valueOf(index))
            .withAmbient(new ColorRgb(0.25 * diffuse.r(), 0.25 * diffuse.g(), 0.25 * diffuse.b()))
            .withDiffuse(diffuse)
            .withSpecular(new ColorRgb(0.5, 0.5, 0.5))
            .withEmission(new ColorRgb(0.0, 0.05, 0.0))
            .withPhongExponent(32.0)
            .withOpacity(0.75));
    }

    private static SimpleBody addBody(SimpleScene scene, Geometry geometry, Matrix4x4d placement, String name)
    {
        SimpleBody body = new SimpleBody();
        body.setGeometry(geometry);
        assertThat(body.setAffinePlacement(placement, affineInverse(placement))).isEqualTo(AffinePlacementStatus.Valid);
        body.setName(name);
        scene.addBody(body);
        return body;
    }

    private static ArrayList<Vector3Dd> vectors(double[] values, int count)
    {
        ArrayList<Vector3Dd> list = new ArrayList<Vector3Dd>();
        for ( int i = 0; i < count; i++ ) {
            list.add(new Vector3Dd(values[3 * i], values[3 * i + 1], values[3 * i + 2]));
        }
        return list;
    }

    private static ArrayList<Integer> indexes(int... values)
    {
        ArrayList<Integer> list = new ArrayList<Integer>();
        for ( int value : values ) {
            list.add(value);
        }
        return list;
    }

    private static TriangleMesh tetrahedron()
    {
        double[] points = { 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1 };
        int[] triangles = { 0, 2, 1, 0, 1, 3, 0, 3, 2, 1, 2, 3 };
        TriangleMesh mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(4);
        for ( int i = 0; i < 12; i++ ) {
            mesh.getVertexPositions()[i] = points[i];
        }
        mesh.initTriangleArrays(4);
        for ( int i = 0; i < 12; i++ ) {
            mesh.getTriangleIndexes()[i] = triangles[i];
        }
        mesh.calculateNormals();
        return mesh;
    }

    private static QuadMesh cube()
    {
        double[] points = { 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1 };
        QuadMesh mesh = new QuadMesh();
        mesh.initVertexPositionsArray(8);
        for ( int i = 0; i < 24; i++ ) {
            mesh.getVertexPositions()[i] = points[i];
        }
        mesh.initQuadArrays(6);
        mesh.setQuadAt(0, 0, 3, 2, 1);
        mesh.setQuadAt(1, 4, 5, 6, 7);
        mesh.setQuadAt(2, 0, 1, 5, 4);
        mesh.setQuadAt(3, 1, 2, 6, 5);
        mesh.setQuadAt(4, 2, 3, 7, 6);
        mesh.setQuadAt(5, 3, 0, 4, 7);
        return mesh;
    }

    /**
    A pentagon and a triangle with a color per vertex
    */
    private static PolygonMesh polygons()
    {
        double[] points = { 0, 0, 0, 2, 0, 0, 3, 1, 0, 1, 2, 0, -1, 1, 0, 1, 1, 1 };
        ArrayList<ArrayList<Integer> > faces = new ArrayList<ArrayList<Integer> >();
        faces.add(indexes( 0, 1, 2, 3, 4 ));
        faces.add(indexes( 1, 5, 2 ));
        ArrayList<ColorRgb> colors = new ArrayList<ColorRgb>();
        for ( int i = 0; i < 6; i++ ) {
            colors.add(new ColorRgb(0.1 * i, 0.5, 1.0 - 0.1 * i));
        }
        return new PolygonMesh(vectors(points, 6), faces, new ArrayList<Vector3Dd>(), colors,
            new ArrayList<Vector2Dd>(), false, false, 0.0);
    }

    private static ElevationGridSurface grid()
    {
        ArrayList<Double> heights = new ArrayList<Double>();
        double[] values = { 0, 0.5, 1, 0.25, 0.75, 0 };
        for ( double value : values ) {
            heights.add(value);
        }
        return new ElevationGridSurface(3, 2, 0.5, 0.25, heights);
    }

    private static ExtrusionSurface extrusion()
    {
        ArrayList<Vector2Dd> section = new ArrayList<Vector2Dd>();
        section.add(new Vector2Dd(1, 1));
        section.add(new Vector2Dd(1, -1));
        section.add(new Vector2Dd(-1, -1));
        section.add(new Vector2Dd(-1, 1));
        section.add(new Vector2Dd(1, 1));
        double[] spine = { 0, 0, 0, 0, 1, 0, 1, 2, 0 };
        ArrayList<Vector2Dd> scales = new ArrayList<Vector2Dd>();
        scales.add(new Vector2Dd(1, 1));
        scales.add(new Vector2Dd(0.5, 0.5));
        scales.add(new Vector2Dd(0.25, 0.5));
        ArrayList<Vector3Dd> axes = new ArrayList<Vector3Dd>();
        axes.add(new Vector3Dd(0, 1, 0));
        ArrayList<Double> angles = new ArrayList<Double>();
        angles.add(0.3);
        return new ExtrusionSurface(section, vectors(spine, 3), scales, axes, angles, true, false, true, true, false, 0.0);
    }

    private static PolylineSet lines()
    {
        double[] points = { 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 1 };
        ArrayList<ArrayList<Integer> > polylines = new ArrayList<ArrayList<Integer> >();
        polylines.add(indexes( 0, 1, 2 ));
        polylines.add(indexes( 2, 3 ));
        ArrayList<ColorRgb> colors = new ArrayList<ColorRgb>();
        colors.add(new ColorRgb(1, 0, 0));
        colors.add(new ColorRgb(0, 0, 1));
        return new PolylineSet(vectors(points, 4), polylines, colors, false, 0.01);
    }

    private static PointCloud cloud()
    {
        double[] points = { 0, 0, 0, 1, 2, 3, -1, 0.5, 2 };
        ArrayList<ColorRgb> colors = new ArrayList<ColorRgb>();
        colors.add(new ColorRgb(1, 0, 0));
        colors.add(new ColorRgb(0, 1, 0));
        colors.add(new ColorRgb(0, 0, 1));
        return new PointCloud(vectors(points, 3), colors, 0.02);
    }

    private static void expectSameMesh(double[] a, double[] b)
    {
        assertThat(a.length).isEqualTo(b.length);
        for ( int i = 0; i < a.length; i++ ) {
            assertThat(a[i]).as(String.valueOf(i)).isCloseTo(b[i], within(TOLERANCE));
        }
    }

    /**
    The bounds of a geometry; those of a QuadMesh, which does not give them, from its points
    */
    private static GeometryBounds boundsOf(Geometry geometry)
    {
        GeometryBounds bounds = new GeometryBounds();
        geometry.getBounds(bounds);
        QuadMesh quads = (geometry instanceof QuadMesh ? (QuadMesh)(geometry) : null);
        if ( bounds.getKind() == GeometryBounds.Kind.Unsupported && quads != null ) {
            double[] p = quads.getVertexPositions();
            Vector3Dd minimum = new Vector3Dd(p[0], p[1], p[2]);
            Vector3Dd maximum = minimum;
            for ( int i = 3; i + 2 < p.length; i += 3 ) {
                minimum = new Vector3Dd(Math.min(minimum.x(), p[i]), Math.min(minimum.y(), p[i + 1]),
                    Math.min(minimum.z(), p[i + 2]));
                maximum = new Vector3Dd(Math.max(maximum.x(), p[i]), Math.max(maximum.y(), p[i + 1]),
                    Math.max(maximum.z(), p[i + 2]));
            }
            bounds.setFinite(minimum, maximum);
        }
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);
        return bounds;
    }

    private static void expectBounds(Geometry geometry, Vector3Dd minimum, Vector3Dd maximum)
    {
        expectBounds(geometry, minimum, maximum, TOLERANCE);
    }

    private static void expectBounds(Geometry geometry, Vector3Dd minimum, Vector3Dd maximum, double tolerance)
    {
        GeometryBounds bounds = boundsOf(geometry);
        expectNear(bounds.getMinimum(), minimum, tolerance);
        expectNear(bounds.getMaximum(), maximum, tolerance);
    }

    /**
    Six times the volume that the quads enclose: positive when they face outside
    */
    private static double signedVolume(QuadMesh mesh)
    {
        double[] p = mesh.getVertexPositions();
        int[] q = mesh.getQuadIndices();
        double volume = 0;
        for ( int i = 0; i < q.length; i += 4 ) {
            for ( int k = 1; k < 3; k++ ) {
                Vector3Dd a = new Vector3Dd(p[3 * q[i]], p[3 * q[i] + 1], p[3 * q[i] + 2]);
                Vector3Dd b = new Vector3Dd(p[3 * q[i + k]], p[3 * q[i + k] + 1], p[3 * q[i + k] + 2]);
                Vector3Dd c = new Vector3Dd(p[3 * q[i + k + 1]], p[3 * q[i + k + 1] + 1], p[3 * q[i + k + 1] + 2]);
                volume += a.dotProduct(b.crossProduct(c));
            }
        }
        return volume;
    }

    private static final double TOLERANCE = 1e-9;

    @Test
    void EveryGeometryClassSurvivesARoundTrip()
    {
        SimpleScene scene = new SimpleScene();
        Geometry[] geometries = {
            new Sphere(1.5), new Box(new Vector3Dd(-1, 0, 2), new Vector3Dd(1, 3, 5)), new Cone(1, 1, 2, true, false, true),
            new Cone(1.5, 0, 3, true, true, false), tetrahedron(), cube(), polygons(), grid(), extrusion(), lines(),
            cloud()
        };
        int count = geometries.length;
        for ( int i = 0; i < count; i++ ) {
            SimpleBody body = addBody(scene, geometries[i], placementOf(i),
                ("body" + String.valueOf(i)));
            body.setMaterial(materialOf(i));
        }
        ArrayList<WrlDiagnostic> exportDiagnostics = new ArrayList<WrlDiagnostic>();
        String text = exportText(scene, exportDiagnostics);
        assertThat(exportDiagnostics.size()).as(String.valueOf(diagnosticsText(exportDiagnostics))).isEqualTo(0);

        SimpleScene imported = new SimpleScene();
        ArrayList<WrlDiagnostic> importDiagnostics = importText(text, imported);
        assertThat(importDiagnostics.size()).as(String.valueOf(diagnosticsText(importDiagnostics) + text)).isEqualTo(0);
        ArrayList<SimpleBody> bodies = imported.getSimpleBodies();
        assertThat(bodies.size()).as(String.valueOf(text)).isEqualTo(count);

        for ( int i = 0; i < count; i++ ) {
            SimpleBody body = bodies.get(i);
            assertThat(body.getName().equals(scene.getSimpleBodies().get(i).getName())).isTrue();
            if ( i != 1 ) {
                // The Box is centred again, so its placement changes (checked below)
                expectMatrixNear(body.getAffinePlacement(), placementOf(i));
            }
            SimpleMaterial original = scene.getSimpleBodies().get(i).getMaterial();
            SimpleMaterial material = body.getMaterial();
            assertThat(material).isNotNull();
            assertThat(material.getName().equals(original.getName())).isTrue();
            expectColorNear(material.getEmission(), original.getEmission());
            assertThat(material.getOpacity()).isCloseTo(original.getOpacity(), within(TOLERANCE));
            if ( i < 9 ) {
                expectColorNear(material.getAmbient(), original.getAmbient());
                expectColorNear(material.getDiffuse(), original.getDiffuse());
                expectColorNear(material.getSpecular(), original.getSpecular());
                assertThat(material.getPhongExponent()).isCloseTo(original.getPhongExponent(), within(TOLERANCE));
            }
        }

        Sphere sphere = (bodies.get(0).getGeometry() instanceof Sphere ? (Sphere)(bodies.get(0).getGeometry()) : null);
        assertThat(sphere).isNotNull();
        assertThat(sphere.getRadius()).isCloseTo(1.5, within(TOLERANCE));

        Box box = (bodies.get(1).getGeometry() instanceof Box ? (Box)(bodies.get(1).getGeometry()) : null);
        assertThat(box).isNotNull();
        expectNear(box.getSize(), new Vector3Dd(2, 3, 3));
        expectNear(bodies.get(1).getAffinePlacement().multiply(box.getCenter()),
            placementOf(1).multiply(new Vector3Dd(0, 1.5, 3.5)));

        Cone cylinder = (bodies.get(2).getGeometry() instanceof Cone ? (Cone)(bodies.get(2).getGeometry()) : null);
        assertThat(cylinder).isNotNull();
        assertThat(cylinder.getTopRadius()).isCloseTo(1.0, within(TOLERANCE));
        assertThat(cylinder.getHeight()).isCloseTo(2.0, within(TOLERANCE));
        assertThat(cylinder.hasSide()).isTrue();
        assertThat(cylinder.hasBottom()).isFalse();
        assertThat(cylinder.hasTop()).isTrue();

        Cone cone = (bodies.get(3).getGeometry() instanceof Cone ? (Cone)(bodies.get(3).getGeometry()) : null);
        assertThat(cone).isNotNull();
        assertThat(cone.getBottomRadius()).isCloseTo(1.5, within(TOLERANCE));
        assertThat(cone.getTopRadius()).isEqualTo(0.0);
        assertThat(cone.hasBottom()).isTrue();

        TriangleMesh triangles = (bodies.get(4).getGeometry() instanceof TriangleMesh ? (TriangleMesh)(bodies.get(4).getGeometry()) : null);
        assertThat(triangles).isNotNull();
        TriangleMesh reference = tetrahedron();
        expectSameMesh(triangles.getVertexPositions(), reference.getVertexPositions());
        assertThat(triangles.getNumTriangles()).isEqualTo(4);
        assertThat(triangles.getVertexNormals().length).isEqualTo(12);

        QuadMesh quads = (bodies.get(5).getGeometry() instanceof QuadMesh ? (QuadMesh)(bodies.get(5).getGeometry()) : null);
        assertThat(quads).isNotNull();
        assertThat(quads.getNumQuads()).isEqualTo(6);
        assertThat(signedVolume(quads)).isGreaterThan(0.0);

        PolygonMesh mesh = (bodies.get(6).getGeometry() instanceof PolygonMesh ? (PolygonMesh)(bodies.get(6).getGeometry()) : null);
        assertThat(mesh).isNotNull();
        assertThat(mesh.getFaceCount()).isEqualTo(2);
        assertThat(mesh.getFace(0).size()).isEqualTo(5);
        assertThat(mesh.isConvex()).isFalse();
        assertThat(mesh.isSolid()).isFalse();
        assertThat(mesh.hasColors()).isTrue();
        expectColorNear(mesh.getColor(5), new ColorRgb(0.5, 0.5, 0.5));

        ElevationGridSurface elevation = (bodies.get(7).getGeometry() instanceof ElevationGridSurface ? (ElevationGridSurface)(bodies.get(7).getGeometry()) : null);
        assertThat(elevation).isNotNull();
        assertThat(elevation.getXDimension()).isEqualTo(3);
        assertThat(elevation.getZDimension()).isEqualTo(2);
        assertThat(elevation.getZSpacing()).isEqualTo(0.25);
        assertThat(elevation.getHeight(1, 1)).isEqualTo(0.75);

        ExtrusionSurface swept = (bodies.get(8).getGeometry() instanceof ExtrusionSurface ? (ExtrusionSurface)(bodies.get(8).getGeometry()) : null);
        assertThat(swept).isNotNull();
        assertThat(swept.getSpine().size()).isEqualTo(3);
        assertThat(swept.getScales().size()).isEqualTo(3);
        assertThat(swept.getOrientationAngles().get(0)).isEqualTo(0.3);
        assertThat(swept.hasBeginCap()).isTrue();
        assertThat(swept.hasEndCap()).isFalse();
        assertThat(swept.isSolid()).isFalse();

        PolylineSet polylines = (bodies.get(9).getGeometry() instanceof PolylineSet ? (PolylineSet)(bodies.get(9).getGeometry()) : null);
        assertThat(polylines).isNotNull();
        assertThat(polylines.getPoints().size()).isEqualTo(4);
        assertThat(polylines.getPolylines().size()).isEqualTo(2);
        assertThat(polylines.isColorPerVertex()).isFalse();
        expectColorNear(polylines.getColors().get(1), new ColorRgb(0, 0, 1));

        PointCloud points = (bodies.get(10).getGeometry() instanceof PointCloud ? (PointCloud)(bodies.get(10).getGeometry()) : null);
        assertThat(points).isNotNull();
        assertThat(points.getPoints().size()).isEqualTo(3);
        expectNear(points.getPoints().get(1), new Vector3Dd(1, 2, 3));
        expectColorNear(points.getColors().get(2), new ColorRgb(0, 0, 1));
    }

    @Test
    void SharedGeometryMaterialAndTextureAreWrittenOnce()
    {
        SimpleScene scene = new SimpleScene();
        Sphere sphere = new Sphere(1.0);
        SimpleMaterial material = materialOf(1);
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(2, 2);
        image.putPixel(0, 0, (byte)255, (byte)0, (byte)0);
        image.putPixel(1, 0, (byte)0, (byte)200, (byte)0);
        image.putPixel(0, 1, (byte)0, (byte)0, (byte)100);
        image.putPixel(1, 1, (byte)10, (byte)20, (byte)30);
        scene.addImage(image);
        SimpleBody first = addBody(scene, sphere, placementOf(0), "first");
        first.setMaterial(material);
        first.setTextureReference(image);
        SimpleBody second = new SimpleBody();
        second.setGeometryReference(sphere);
        second.setAffinePlacement(placementOf(2), affineInverse(placementOf(2)));
        second.setMaterialReference(material);
        second.setTextureReference(image);
        scene.addBody(second);

        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        String text = exportText(scene, diagnostics);
        assertThat(occurrences(text, "USE")).as(String.valueOf(text)).isEqualTo(3);
        assertThat(occurrences(text, "PixelTexture")).as(String.valueOf(text)).isEqualTo(1);
        // SFImage starts at the lower left: the last row of the VITRAL image
        assertThat(text).as(String.valueOf(text)).contains("0x000064");
        assertThat(text.indexOf("0x000064")).as(String.valueOf(text)).isLessThan(text.indexOf("0xFF0000"));

        SimpleScene imported = new SimpleScene();
        importText(text, imported);
        assertThat(imported.getSimpleBodies().size()).isEqualTo(2);
        SimpleBody a = imported.getSimpleBodies().get(0);
        SimpleBody b = imported.getSimpleBodies().get(1);
        assertThat(a.getGeometry()).isEqualTo(b.getGeometry());
        assertThat(a.getTexture()).isEqualTo(b.getTexture());
        assertThat(a.getTexture()).isNotNull();
        RGBPixel pixel = new RGBPixel();
        a.getTexture().getPixelRgb(1, 0, pixel);
        assertThat(pixel.getG() & 0xFF).isEqualTo(200);
        a.getTexture().getPixelRgb(1, 1, pixel);
        assertThat(pixel.getB() & 0xFF).isEqualTo(30);
        expectMatrixNear(b.getAffinePlacement(), placementOf(2));
    }

    @Test
    void LightsCamerasAndBackgroundSurviveARoundTrip()
    {
        SimpleScene scene = new SimpleScene();
        PointLight point = new PointLight(new Vector3Dd(1, 2, 3), new ColorRgb(0.5, 0.25, 1.0));
        point.setName("lamp");
        scene.addLight(point);
        SpotLight spot = new SpotLight(new Vector3Dd(0, 0, 5), new Vector3Dd(1, 0, 4), new ColorRgb(0.2, 0.2, 0.2), 0.0,
            Math.cos(0.3), Math.cos(0.5));
        scene.addLight(spot);
        scene.addLight(new DirectionalLight(new Vector3Dd(0, -1, -1), new ColorRgb(2.0, 1.0, 1.0)));

        Camera overview = new Camera();
        overview.setName("overview");
        scene.addCamera(overview);
        Camera close = new Camera();
        close.setPosition(new Vector3Dd(3, -4, 2));
        close.setFocusedPositionDirect(new Vector3Dd(0, 0, 1));
        close.setName("close");
        scene.addCamera(close);
        scene.setActiveCameraIndex(1);

        SimpleBackground background = new SimpleBackground();
        background.setColor(0.1, 0.2, 0.3);
        scene.addBackground(background);
        scene.setActiveBackgroundIndex(0);

        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        String text = exportText(scene, diagnostics);
        assertThat(reported(diagnostics, "intensity above 1")).as(String.valueOf(diagnosticsText(diagnostics))).isTrue();

        SimpleScene imported = new SimpleScene();
        ArrayList<WrlDiagnostic> importDiagnostics = importText(text, imported);
        assertThat(importDiagnostics.size()).as(String.valueOf(diagnosticsText(importDiagnostics))).isEqualTo(0);
        assertThat(imported.getLights().size()).isEqualTo(3);

        PointLight lamp = (imported.getLights().get(0) instanceof PointLight ? (PointLight)(imported.getLights().get(0)) : null);
        assertThat(lamp).isNotNull();
        assertThat(lamp.getName().equals("lamp")).isTrue();
        expectNear(lamp.getPosition(), new Vector3Dd(1, 2, 3));
        expectColorNear(lamp.getEmission(), new ColorRgb(0.5, 0.25, 1.0));

        SpotLight beam = (imported.getLights().get(1) instanceof SpotLight ? (SpotLight)(imported.getLights().get(1)) : null);
        assertThat(beam).isNotNull();
        expectNear(beam.getPosition(), new Vector3Dd(0, 0, 5));
        expectNear(beam.getPointsAt().subtract(beam.getPosition()).normalized(), new Vector3Dd(1, 0, -1).normalized());
        assertThat(beam.getRadius()).isCloseTo(Math.cos(0.3), within(TOLERANCE));
        assertThat(beam.getFalloff()).isCloseTo(Math.cos(0.5), within(TOLERANCE));

        DirectionalLight sun = (imported.getLights().get(2) instanceof DirectionalLight ? (DirectionalLight)(imported.getLights().get(2)) : null);
        assertThat(sun).isNotNull();
        expectNear(sun.getPosition(), new Vector3Dd(0, -1, -1).normalized());
        expectColorNear(sun.getEmission(), new ColorRgb(2.0, 1.0, 1.0));

        // The active camera is written first, as the bound Viewpoint
        assertThat(imported.getCameras().size()).isEqualTo(2);
        Camera first = imported.getCameras().get(0);
        assertThat(first.getName().equals("close")).isTrue();
        expectNear(first.getPosition(), close.getPosition());
        expectNear(first.getFront(), close.getFront());
        // The importer gives an up direction orthogonal to the front one
        Vector3Dd front = close.getFront().normalized();
        expectNear(first.getUp(), close.getUp().subtract(front.multiply(close.getUp().dotProduct(front))).normalized());
        assertThat(first.getFov()).isCloseTo(close.getFov(), within(TOLERANCE));
        expectNear(imported.getCameras().get(1).getFront(), overview.getFront());

        assertThat(imported.getActiveBackground()).isNotNull();
        ColorRgb sky = imported.getActiveBackground().colorInDireccion(new Vector3Dd(0, 0, 1));
        expectColorNear(sky, new ColorRgb(0.1, 0.2, 0.3));
    }

    @Test
    void PlacementWithAReflectionIsWrittenAlreadyPlaced()
    {
        SimpleScene scene = new SimpleScene();
        Matrix4x4d mirror = new Matrix4x4d().translation(1, 2, 3).multiply(new Matrix4x4d().scale(1, -1, 2));
        addBody(scene, new Box(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 1)), mirror, "mirrored");
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        String text = exportText(scene, diagnostics);
        assertThat(reported(diagnostics, "reflection")).as(String.valueOf(diagnosticsText(diagnostics))).isTrue();

        SimpleScene imported = new SimpleScene();
        importText(text, imported);
        assertThat(imported.getSimpleBodies().size()).isEqualTo(1);
        SimpleBody body = imported.getSimpleBodies().get(0);
        QuadMesh quads = (body.getGeometry() instanceof QuadMesh ? (QuadMesh)(body.getGeometry()) : null);
        assertThat(quads).as(String.valueOf(text)).isNotNull();
        assertThat(quads.getNumQuads()).isEqualTo(6);
        // The points are written in the Y up coordinates of the file, which the importer turns back to Z up
        expectMatrixNear(body.getAffinePlacement(), WrlSceneImporter.getYUpToZUp());
        // Reversed with the reflection, the faces still look outside
        assertThat(signedVolume(quads)).isGreaterThan(0.0);
        // World x in [1, 2], y in [1, 2], z in [3, 5]; in the file (x, z, -y)
        expectBounds(quads, new Vector3Dd(1, 3, -2), new Vector3Dd(2, 5, -1));
    }

    @Test
    void GeometryWithoutANodeIsWrittenAsPolygons()
    {
        SimpleScene scene = new SimpleScene();
        addBody(scene, new Cone(1.0, 0.5, 2.0), new Matrix4x4d(), "frustum");
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        String text = exportText(scene, diagnostics);
        assertThat(reported(diagnostics, "truncated Cone")).as(String.valueOf(diagnosticsText(diagnostics))).isTrue();
        assertThat(contains(text, "IndexedFaceSet")).isTrue();

        SimpleScene imported = new SimpleScene();
        importText(text, imported);
        assertThat(imported.getSimpleBodies().size()).isEqualTo(1);
        Geometry geometry = imported.getSimpleBodies().get(0).getGeometry();
        assertThat(geometry).isNotNull();
        GeometryBounds bounds = boundsOf(geometry);
        assertThat(bounds.getMinimum().z()).isCloseTo(0.0, within(TOLERANCE));
        assertThat(bounds.getMaximum().z()).isCloseTo(2.0, within(TOLERANCE));
        assertThat(bounds.getMaximum().x()).isLessThanOrEqualTo(1.0 + TOLERANCE);
        assertThat(bounds.getMaximum().x()).isGreaterThanOrEqualTo(0.9);
    }

    @Test
    void NamesBecomeIdentifiers()
    {
        assertThat(WrlSceneExporter.identifierOf("my body.1").equals("my_body_1")).isTrue();
        assertThat(WrlSceneExporter.identifierOf("3d").equals("_3d")).isTrue();
        assertThat(WrlSceneExporter.identifierOf("-x").equals("_-x")).isTrue();
        assertThat(WrlSceneExporter.identifierOf("TRUE").equals("TRUE_")).isTrue();
        assertThat(WrlSceneExporter.identifierOf("a{b}").equals("a_b_")).isTrue();
        assertThat(WrlSceneExporter.identifierOf("").isEmpty()).isTrue();
    }

    @Test
    void ConfigurationWritesWorldInfoNavigationAndAxes()
    {
        SimpleScene scene = new SimpleScene();
        addBody(scene, new Sphere(1.0), new Matrix4x4d().translation(0, 0, 4), "ball");
        WrlExportConfiguration configuration = new WrlExportConfiguration();
        configuration.setTitle("Test world");
        ArrayList<String> types = new ArrayList<String>();
        types.add("EXAMINE");
        types.add("ANY");
        configuration.setNavigationTypes(types);
        configuration.setHeadlight(false);
        configuration.setZUpToYUp(false);
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        String text = exportText(scene, diagnostics, configuration);
        assertThat(contains(text, "title \"Test world\"")).as(String.valueOf(text)).isTrue();
        assertThat(contains(text, "headlight FALSE")).as(String.valueOf(text)).isTrue();
        assertThat(contains(text, "\"EXAMINE\"")).as(String.valueOf(text)).isTrue();
        // Without the axis change, the translation stays along Z
        assertThat(contains(text, "translation 0 0 4")).as(String.valueOf(text)).isTrue();

        configuration.setOmittingDefaults(false);
        text = exportText(scene, diagnostics, configuration);
        assertThat(contains(text, "scale 1 1 1")).as(String.valueOf(text)).isTrue();
    }

    @Test
    void WrittenSceneReadsBackToTheSameText()
    {
        SimpleScene scene = new SimpleScene();
        importFile("transforms.wrl", scene);
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        String text = exportText(scene, diagnostics);
        WrlDocument document = read(text, diagnostics);
        assertThat(document).isNotNull();
        assertThat(write(document, 0)).isEqualTo(text);
    }

    @Test
    void TestScenesSurviveARoundTrip()
    {
        String[] names = {
            "primitives.wrl", "transforms.wrl", "capsCombinations.wrl", "indexedFaceSets.wrl", "elevationGrid.wrl",
            "extrusion.wrl", "linesAndPoints.wrl", "earthPixel.wrl", null
        };
        for ( int n = 0; names[n] != null; n++ ) {
            SimpleScene original = new SimpleScene();
            importFile(names[n], original);
            ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
            String text = exportText(original, diagnostics);
            SimpleScene imported = new SimpleScene();
            ArrayList<WrlDiagnostic> importDiagnostics = importText(text, imported);
            ArrayList<SimpleBody> a = original.getSimpleBodies();
            ArrayList<SimpleBody> b = imported.getSimpleBodies();
            assertThat(a.size()).as(String.valueOf(names[n] + "\n" + diagnosticsText(diagnostics) + text)).isEqualTo(b.size());
            for ( int i = 0; i < a.size(); i++ ) {
                Geometry before = a.get(i).getGeometry();
                Geometry after = b.get(i).getGeometry();
                assertThat(after.getClass()).as(String.valueOf(names[n] + " body " + i)).isEqualTo(before.getClass());
                expectMatrixNear(b.get(i).getAffinePlacement(), a.get(i).getAffinePlacement());
                GeometryBounds boundsBefore = boundsOf(before);
                GeometryBounds boundsAfter = boundsOf(after);
                expectNear(boundsAfter.getMinimum(), boundsBefore.getMinimum());
                expectNear(boundsAfter.getMaximum(), boundsBefore.getMaximum());
            }
            assertThat(original.getLights().size()).as(String.valueOf(names[n])).isEqualTo(imported.getLights().size());
            assertThat(original.getCameras().size()).as(String.valueOf(names[n])).isEqualTo(imported.getCameras().size());
        }
    }

    /**
    Where the body places a point of its geometry
    */
    private static Vector3Dd placed(SimpleBody body, Vector3Dd local)
    {
        return body.getAffinePlacement().multiply(local);
    }

    @Test
    void EveryKindOfGeometryIsWrittenPlacedUnderAReflection()
    {
        String[] names = { "triangles", "quads", "polygons", "grid" };
        Geometry[] geometries = { tetrahedron(), cube(), polygons(), grid() };
        // The world bounds of each geometry after y -> -y
        double[][] bounds = {
            { 0, -1, 0, 1, 0, 1 }, { 0, -1, 0, 1, 0, 1 }, { -1, -2, 0, 3, 0, 1 }, { 0, -1, 0, 1, 0, 0.25 }
        };
        for ( int i = 0; i < names.length; i++ ) {
            SimpleScene scene = new SimpleScene();
            addBody(scene, geometries[i], new Matrix4x4d().scale(1, -1, 1), names[i]);
            ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
            String text = exportText(scene, diagnostics);
            assertThat(reported(diagnostics, "reflection")).as(diagnosticsText(diagnostics)).isTrue();
            SimpleScene imported = new SimpleScene();
            importText(text, imported);
            assertThat(imported.getSimpleBodies()).as(text).hasSize(1);
            // World (x, y, z) is (x, z, -y) in the file
            expectBounds(imported.getSimpleBodies().get(0).getGeometry(),
                new Vector3Dd(bounds[i][0], bounds[i][2], -bounds[i][4]),
                new Vector3Dd(bounds[i][3], bounds[i][5], -bounds[i][1]));
        }
    }

    @Test
    void LinesAndPointsUnderAReflectionKeepTheirColors()
    {
        SimpleScene scene = new SimpleScene();
        Matrix4x4d mirror = new Matrix4x4d().scale(1, -1, 1);
        addBody(scene, lines(), mirror, "lines");
        addBody(scene, cloud(), mirror, "points");
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        String text = exportText(scene, diagnostics);

        SimpleScene imported = new SimpleScene();
        importText(text, imported);
        assertThat(imported.getSimpleBodies()).as(text).hasSize(2);
        PolylineSet polylines = (PolylineSet)imported.getSimpleBodies().get(0).getGeometry();
        expectNear(placed(imported.getSimpleBodies().get(0), polylines.getPoints().get(3)), new Vector3Dd(0, -1, 1));
        assertThat(polylines.getPolylines()).hasSize(2);
        expectColorNear(polylines.getColors().get(1), new ColorRgb(0, 0, 1));
        PointCloud points = (PointCloud)imported.getSimpleBodies().get(1).getGeometry();
        expectNear(placed(imported.getSimpleBodies().get(1), points.getPoints().get(1)), new Vector3Dd(1, -2, 3));
        expectColorNear(points.getColors().get(1), new ColorRgb(0, 1, 0));
    }

    @Test
    void PolygonsKeepTheirNormalsAndTextureCoordinates()
    {
        double[] points = { 0, 0, 0, 2, 0, 0, 3, 1, 0, 1, 2, 0, -1, 1, 0 };
        double[] directions = { 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, -1, -1, 0, 0 };
        ArrayList<ArrayList<Integer> > faces = new ArrayList<ArrayList<Integer> >();
        faces.add(indexes( 0, 1, 2, 3, 4 ));
        ArrayList<Vector2Dd> uvs = new ArrayList<Vector2Dd>();
        for ( int i = 0; i < 5; i++ ) {
            uvs.add(new Vector2Dd(0.25 * i, 1.0 - 0.25 * i));
        }
        SimpleScene scene = new SimpleScene();
        addBody(scene, new PolygonMesh(vectors(points, 5), faces, vectors(directions, 5), new ArrayList<ColorRgb>(),
            uvs, true, true, 0.0), new Matrix4x4d(), "pentagon");
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        String text = exportText(scene, diagnostics);

        SimpleScene imported = new SimpleScene();
        importText(text, imported);
        assertThat(imported.getSimpleBodies()).as(text).hasSize(1);
        PolygonMesh mesh = (PolygonMesh)imported.getSimpleBodies().get(0).getGeometry();
        assertThat(mesh.hasNormals()).isTrue();
        assertThat(mesh.hasUvs()).isTrue();
        assertThat(mesh.hasColors()).isFalse();
        for ( int i = 0; i < 5; i++ ) {
            expectNear(mesh.getNormal(i),
                new Vector3Dd(directions[3 * i], directions[3 * i + 1], directions[3 * i + 2]));
            assertThat(mesh.getUv(i).x()).isCloseTo(0.25 * i, within(TOLERANCE));
            assertThat(mesh.getUv(i).y()).isCloseTo(1.0 - 0.25 * i, within(TOLERANCE));
        }
    }

    @Test
    void FacesWithHolesAreTriangulated()
    {
        // A cube of side 3 with a square tunnel of side 1 through its top and bottom faces
        PolyhedralBoundedSolid a =
            new Box(new Vector3Dd(0, 0, 0), new Vector3Dd(3, 3, 3)).exportToPolyhedralBoundedSolid();
        PolyhedralBoundedSolid b =
            new Box(new Vector3Dd(1, 1, -1), new Vector3Dd(2, 2, 4)).exportToPolyhedralBoundedSolid();
        SimpleScene scene = new SimpleScene();
        addBody(scene, PolyhedralBoundedSolidModeler.setOp(a, b, PolyhedralBoundedSolidModeler.SUBTRACT),
            new Matrix4x4d(), "holed");
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        String text = exportText(scene, diagnostics);

        SimpleScene imported = new SimpleScene();
        importText(text, imported);
        assertThat(imported.getSimpleBodies()).as(text).hasSize(1);
        PolygonMesh mesh = (PolygonMesh)imported.getSimpleBodies().get(0).getGeometry();
        // Six times the enclosed volume, 27 - 3, positive since the faces look outside
        double volume = 0;
        for ( int f = 0; f < mesh.getFaceCount(); f++ ) {
            ArrayList<Integer> face = mesh.getFace(f);
            for ( int k = 1; k + 1 < face.size(); k++ ) {
                volume += mesh.getPosition(face.get(0)).dotProduct(
                    mesh.getPosition(face.get(k)).crossProduct(mesh.getPosition(face.get(k + 1))));
            }
        }
        assertThat(volume).isCloseTo(6.0 * 24.0, within(1e-6));
    }

    @Test
    void MaterialValuesOutsideVrmlAreReported()
    {
        SimpleScene scene = new SimpleScene();
        addBody(scene, new Sphere(1.0), new Matrix4x4d(), "ball").setMaterial(new SimpleMaterial()
            .withName("paint")
            .withAmbient(new ColorRgb(1.0, 0.9, 0.8))
            .withDiffuse(new ColorRgb(0.5, 0.5, 0.5))
            .withPhongExponent(200.0)
            .withReflectionCoefficient(0.1));
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        String text = exportText(scene, diagnostics);
        assertThat(text).contains("ambientIntensity 1\n").contains("shininess 1\n");
        assertThat(diagnostics).as(diagnosticsText(diagnostics)).hasSize(4);
        assertThat(diagnostics.get(0).getMessage()).isEqualTo("material paint: the ambient color is not a multiple of the "
            + "diffuse color, so ambientIntensity is their mean ratio");
        assertThat(diagnostics.get(1).getMessage()).isEqualTo("material paint: ambientIntensity above 1 is written as 1");
        assertThat(diagnostics.get(2).getMessage()).isEqualTo(
            "material paint: a Phong exponent above 128 is written as 128");
        assertThat(diagnostics.get(3).getMessage()).isEqualTo(
            "material paint: reflection, refraction and transmittance are left out");
    }

    @Test
    void WhatVrmlHasNoNodeForIsReported()
    {
        SimpleScene scene = new SimpleScene();
        AmbientLight ambient = new AmbientLight(new ColorRgb(0.1, 0.1, 0.1));
        ambient.setName("everywhere");
        scene.addLight(ambient);
        PointLight dark = new PointLight(new Vector3Dd(1, 2, 3), new ColorRgb(0, 0, 0));
        dark.setName("dark");
        scene.addLight(dark);
        SpotLight spot = new SpotLight(new Vector3Dd(0, 0, 5), new Vector3Dd(0, 0, 0), new ColorRgb(1, 1, 1), 2.0,
            Math.cos(0.3), Math.cos(0.5));
        spot.setName("spot");
        scene.addLight(spot);
        Camera plan = new Camera();
        plan.setName("plan");
        plan.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        scene.addCamera(plan);
        SimpleBody empty = new SimpleBody();
        empty.setName("empty");
        scene.addBody(empty);
        RGBAImageUncompressed image = new RGBAImageUncompressed();
        image.init(1, 1);
        scene.addBackground(new FixedBackground(plan, image));
        scene.setActiveBackgroundIndex(0);

        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        String text = exportText(scene, diagnostics);
        assertThat(reported(diagnostics, "light everywhere has no VRML node and is left out")).isTrue();
        assertThat(reported(diagnostics, "the exponent of SpotLight spot is left out")).isTrue();
        assertThat(reported(diagnostics,
            "VRML 97 has no orthographic Viewpoint: camera plan is written as a perspective one")).isTrue();
        assertThat(reported(diagnostics, "body empty has no geometry and is left out")).isTrue();
        assertThat(reported(diagnostics,
            "only a SimpleBackground is written: the active background is left out")).isTrue();
        assertThat(diagnostics).as(diagnosticsText(diagnostics)).hasSize(5);
        assertThat(text).doesNotContain("Background").doesNotContain("everywhere");

        // A light without emission is a white one with intensity 0
        SimpleScene imported = new SimpleScene();
        importText(text, imported);
        assertThat(imported.getLights()).hasSize(2);
        expectColorNear(imported.getLights().get(0).getEmission(), new ColorRgb(0, 0, 0));
        assertThat(text).contains("intensity 0\n");
    }

    @Test
    void TexturesWithAlphaSurviveARoundTrip()
    {
        SimpleScene scene = new SimpleScene();
        RGBAImageUncompressed image = new RGBAImageUncompressed();
        image.init(1, 2);
        image.putPixel(0, 0, (byte)1, (byte)2, (byte)3, (byte)4);
        image.putPixel(0, 1, (byte)250, (byte)251, (byte)252, (byte)253);
        scene.addImage(image);
        addBody(scene, new Sphere(1.0), new Matrix4x4d(), "ball").setTextureReference(image);
        ArrayList<WrlDiagnostic> diagnostics = new ArrayList<WrlDiagnostic>();
        String text = exportText(scene, diagnostics);
        assertThat(text).contains("0xFAFBFCFD");

        SimpleScene imported = new SimpleScene();
        importText(text, imported);
        assertThat(imported.getSimpleBodies()).hasSize(1);
        RGBAImageUncompressed read = (RGBAImageUncompressed)imported.getSimpleBodies().get(0).getTexture();
        assertThat(read).as(text).isNotNull();
        RGBAPixel pixel = new RGBAPixel();
        read.getPixelRgba(0, 0, pixel);
        assertThat(pixel.getR() & 0xFF).isEqualTo(1);
        assertThat(pixel.getA() & 0xFF).isEqualTo(4);
        read.getPixelRgba(0, 1, pixel);
        assertThat(pixel.getG() & 0xFF).isEqualTo(251);
        assertThat(pixel.getA() & 0xFF).isEqualTo(253);
    }
}
