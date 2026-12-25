package vsdk.toolkit.io.geometry.ply;

import java.io.BufferedInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.Callable;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.Triangle;
import vsdk.toolkit.environment.geometry.element.Vertex;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;

/**
Reader of PLY polygon files (the Stanford triangle format), in ASCII or in
binary of either byte order.

<p>The vertices give a point cloud, and the faces, cut in fans of triangles,
a triangle mesh. Only the `x`, `y` and `z` properties of the vertices and
the `vertex_indices` (or `vertex_index`) list of the faces are used; other
properties and elements are skipped. The model is turned as `ReaderObj`
turns its models: the y axis of the file becomes the z axis.</p>
*/
public class ReaderPly extends FilePersistenceElement {
    private static class TriangleIndices {
        int point0;
        int point1;
        int point2;

        TriangleIndices(int a, int b, int c) {
            this.point0 = a;
            this.point1 = b;
            this.point2 = c;
        }
    }

    private static SimpleMaterial defaultMaterial() {
        SimpleMaterial m = new SimpleMaterial();
        m = m.withAmbient(new ColorRgb(0.18, 0.18, 0.18));
        m = m.withDiffuse(new ColorRgb(0.72, 0.76, 0.70));
        m = m.withSpecular(new ColorRgb(0.2, 0.2, 0.2));
        m = m.withDoubleSided(false);
        return m;
    }

    private static SimpleBody addThing(
        Geometry geometry,
        ArrayList<SimpleBody> bodies)
    {
        if ( geometry == null || bodies == null ) {
            return null;
        }

        SimpleBody thing = new SimpleBody();
        thing.setGeometry(geometry);
        thing.setPosition(new Vector3Dd());
        thing.setRotation(new Matrix4x4d());
        thing.setRotationInverse(new Matrix4x4d());
        thing.setMaterial(defaultMaterial());
        bodies.add(thing);
        return thing;
    }

    /** The x, y and z of a vertex record; 0 for those it has not. */
    private static Vector3Dd readVertex(
        _ReaderPlyHeader.Element element,
        _ReaderPlyRecords records) throws IOException
    {
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;

        for ( _ReaderPlyHeader.Property property : element.getProperties() ) {
            if ( !records.hasMore() ) {
                break;
            }
            if ( property.isList() ) {
                records.skipList(property);
                continue;
            }
            double value = records.readDouble(property.getType());
            if ( property.getName().equals("x") ) {
                x = value;
            }
            else if ( property.getName().equals("y") ) {
                y = value;
            }
            else if ( property.getName().equals("z") ) {
                z = value;
            }
        }
        return new Vector3Dd(x, y, z);
    }

    /** Adds the triangles of the vertex index lists of a face record. */
    private static void readFace(
        _ReaderPlyHeader.Element element,
        _ReaderPlyRecords records,
        ArrayList<TriangleIndices> triangles) throws IOException
    {
        for ( _ReaderPlyHeader.Property property : element.getProperties() ) {
            if ( !records.hasMore() ) {
                break;
            }
            if ( property.isFaceIndexList() ) {
                int count = records.readInt(property.getCountType());
                ArrayList<Integer> indices = new ArrayList<Integer>();
                for ( int i = 0; i < count && records.hasMore(); i++ ) {
                    indices.add(records.readInt(property.getType()));
                }
                addFaceTriangles(indices, triangles);
            }
            else if ( property.isList() ) {
                records.skipList(property);
            }
            else {
                records.skip(property.getType());
            }
        }
    }

    /** The fan of triangles of a polygon: (0, i - 1, i) for each i. */
    private static void addFaceTriangles(
        List<Integer> indices,
        ArrayList<TriangleIndices> triangles)
    {
        for ( int i = 2; i < indices.size(); i++ ) {
            triangles.add(new TriangleIndices(
                indices.get(0),
                indices.get(i - 1),
                indices.get(i)));
        }
    }

    private static TriangleMesh buildTriangleMesh(
        ArrayList<Vector3Dd> vertices,
        ArrayList<TriangleIndices> triangles) throws Exception
    {
        if ( vertices.isEmpty() || triangles.isEmpty() ) {
            return null;
        }

        ExecutorService executorService = Executors.newFixedThreadPool(2);
        Future<Vertex[]> vertexFuture = executorService.submit(new Callable<Vertex[]>() {
            public Vertex[] call() {
                Vertex[] out = new Vertex[vertices.size()];
                for ( int i = 0; i < vertices.size(); i++ ) {
                    out[i] = new Vertex(vertices.get(i));
                }
                return out;
            }
        });
        Future<Triangle[]> triangleFuture = executorService.submit(new Callable<Triangle[]>() {
            public Triangle[] call() {
                ArrayList<Triangle> out = new ArrayList<Triangle>(triangles.size());
                int vertexCount = vertices.size();
                for ( TriangleIndices t : triangles ) {
                    if ( t.point0 >= 0 && t.point0 < vertexCount &&
                         t.point1 >= 0 && t.point1 < vertexCount &&
                         t.point2 >= 0 && t.point2 < vertexCount ) {
                        out.add(new Triangle(t.point0, t.point1, t.point2));
                    }
                }
                return out.toArray(new Triangle[out.size()]);
            }
        });

        Vertex[] meshVertices = vertexFuture.get();
        Triangle[] meshTriangles = triangleFuture.get();
        executorService.shutdownNow();

        if ( meshTriangles.length == 0 ) {
            return null;
        }

        TriangleMesh mesh = new TriangleMesh();
        mesh.setName("PLY mesh");
        mesh.setVertexes(meshVertices, false, false, false, false);
        mesh.setTriangles(meshTriangles);
        mesh.calculateNormals();
        mesh.setMaterials(new SimpleMaterial[] { defaultMaterial() });
        mesh.setMaterialRanges(new int[][] { { 0, 0 } });
        return mesh;
    }

    private static void rotateLikeObj(ArrayList<Vector3Dd> vertices) {
        Matrix4x4d rotation =
            new Matrix4x4d().axisRotation(Math.PI / 2.0, new Vector3Dd(1, 0, 0));

        for ( int i = 0; i < vertices.size(); i++ ) {
            vertices.set(i, rotation.multiply(vertices.get(i)));
        }
    }

    public static ReaderPlyResult importGeometry(File inSceneFileFd) throws Exception {
        try ( InputStream is = new BufferedInputStream(
                  new FileInputStream(inSceneFileFd)) ) {
            return importGeometry(is);
        }
    }

    /**
    Reads the stream, which is left open.
    @throws IllegalArgumentException when the stream is not PLY or its
    format is not supported
    @throws IOException when the stream ends before its data, or has a
    malformed header or a type that is not supported
    */
    public static ReaderPlyResult importGeometry(InputStream is) throws Exception {
        _ReaderPlyHeader header = _ReaderPlyHeader.read(is);
        _ReaderPlyRecords records = _ReaderPlyRecords.of(header, is);
        ArrayList<Vector3Dd> vertices = new ArrayList<Vector3Dd>();
        ArrayList<TriangleIndices> triangles = new ArrayList<TriangleIndices>();

        for ( _ReaderPlyHeader.Element element : header.getElements() ) {
            if ( element.getName().equals("vertex") ) {
                vertices.ensureCapacity(element.getCount());
            }
            for ( int i = 0; i < element.getCount(); i++ ) {
                records.begin();
                if ( element.getName().equals("vertex") ) {
                    vertices.add(readVertex(element, records));
                }
                else if ( element.getName().equals("face") ) {
                    readFace(element, records, triangles);
                }
                else {
                    records.skipRest(element);
                }
            }
        }

        rotateLikeObj(vertices);

        ReaderPlyResult result = new ReaderPlyResult();
        result.setPointCloud(vertices);
        result.setTriangleMesh(buildTriangleMesh(vertices, triangles));
        return result;
    }

    public static void importEnvironment(
        File inSceneFileFd,
        SimpleScene inoutSimpleScene) throws Exception
    {
        ReaderPlyResult result = importGeometry(inSceneFileFd);
        if ( result.getTriangleMesh() == null ) {
            Logger.reportMessage(null, VSDK.WARNING,
                "ReaderPly.importEnvironment",
                "PLY file contains no triangle mesh");
            return;
        }
        addThing(result.getTriangleMesh(), inoutSimpleScene.getSimpleBodies());
    }
}
