package vsdk.toolkit.gui.viewer.md2;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.render.Md2FrameBuilder;

/**
What an MD2 viewer draws for a selection in the pose being shown: the
selected triangles, their edges, the labels of their vertices, a line that
describes the selection, its center, and the direction it faces.

The positions and the vertex normals interpolate the two key frames of the
pose as `Md2FrameBuilder` does, so the highlight stays on the animated model;
strips and fans are expanded into triangles with its windings.

It has no technology: the adapters of each graphics library draw it.
*/
public final class Md2ViewerSelectionGeometry
{
    private static final int MAX_COMMAND_LABELS = 16;
    private static final double MIN_NORMAL_LENGTH = 1.0e-9;

    /** Which strip or fan an OpenGL command is. */
    public static final class CommandList
    {
        private final boolean strip;
        private final int index;

        public CommandList(boolean strip, int index)
        {
            this.strip = strip;
            this.index = index;
        }

        /** True for a triangle strip, false for a fan. */
        public boolean isStrip()
        {
            return strip;
        }

        /** The index in `glCmdVertIndexStrip` or `glCmdVertIndexFan`. */
        public int getIndex()
        {
            return index;
        }
    }

    /** Positions and normals of the vertices of the model in the pose being shown. */
    private static final class Pose
    {
        private final float[] from;
        private final float[] to;
        private final short[] fromNormals;
        private final short[] toNormals;
        private final float fraction;

        private Pose(float[] from, float[] to, short[] fromNormals,
            short[] toNormals, float fraction)
        {
            this.from = from;
            this.to = to;
            this.fromNormals = fromNormals;
            this.toNormals = toNormals;
            this.fraction = fraction;
        }

        private float lerp(float a, float b)
        {
            return a + fraction * (b - a);
        }

        private Vector3Dd position(int vertex)
        {
            return new Vector3Dd(
                lerp(from[3 * vertex], to[3 * vertex]),
                lerp(from[3 * vertex + 1], to[3 * vertex + 1]),
                lerp(from[3 * vertex + 2], to[3 * vertex + 2]));
        }

        private Vector3Dd normal(int vertex)
        {
            float[] a = Md2Mesh.anorms[fromNormals[vertex]];
            float[] b = Md2Mesh.anorms[toNormals[vertex]];
            return new Vector3Dd(lerp(a[0], b[0]), lerp(a[1], b[1]),
                lerp(a[2], b[2]));
        }
    }

    private final float[] triangles;
    private final float[] edges;
    private final List<Md2ViewerCornerLabel> corners;
    private final String description;
    private final Vector3Dd center;
    private final Vector3Dd normal;

    private Md2ViewerSelectionGeometry(float[] triangles, float[] edges,
        List<Md2ViewerCornerLabel> corners, String description,
        Vector3Dd center, Vector3Dd normal)
    {
        this.triangles = triangles;
        this.edges = edges;
        this.corners = corners;
        this.description = description;
        this.center = center;
        this.normal = normal;
    }

    /** x, y, z of the three vertices of each selected triangle. */
    public float[] getTriangles()
    {
        return triangles;
    }

    /** x, y, z of the two ends of each edge, three edges per triangle. */
    public float[] getEdges()
    {
        return edges;
    }

    /** The labels of the vertices; none for a command of many vertices. */
    public List<Md2ViewerCornerLabel> getCorners()
    {
        return corners;
    }

    /** The line of the HUD that describes the selection. */
    public String getDescription()
    {
        return description;
    }

    /** The mean of the vertices of the selection. */
    public Vector3Dd getCenter()
    {
        return center;
    }

    /**
    The unit vector the selection faces, from its center toward a viewer
    that sees its outer side; null when its triangles have no area.
    */
    public Vector3Dd getNormal()
    {
        return normal;
    }

    /**
    @return the geometry of the selection in the current pose, or null when
    the model has no frames
    */
    public static Md2ViewerSelectionGeometry build(Md2Mesh mesh,
        Md2ViewerSelection selection)
    {
        if ( mesh.getFrameVertices().isEmpty() ||
             mesh.getFrameNormalIndices().isEmpty() ) {
            return null;
        }
        Pose pose = pose(mesh);
        return selection.getKind() == Md2ViewerSelectionKind.TRIANGLE ?
            triangle(mesh, selection, pose) : command(mesh, selection, pose);
    }

    /**
    Which strip or fan an OpenGL command is: its kind and its index in the
    list of that kind.
    */
    public static CommandList commandList(Md2Mesh mesh, int command)
    {
        boolean strip = mesh.getGlCmdIsStrip().get(command);
        int index = 0;
        for ( int i = 0; i < command; i++ ) {
            if ( mesh.getGlCmdIsStrip().get(i) == strip ) {
                index++;
            }
        }
        return new CommandList(strip, index);
    }

    private static Pose pose(Md2Mesh mesh)
    {
        float[] frames = Md2FrameBuilder.selectFrames(mesh);
        int frame = (int)frames[0];
        int nextFrame = (int)frames[1];
        return new Pose(mesh.getFrameVertices().get(frame),
            mesh.getFrameVertices().get(nextFrame),
            mesh.getFrameNormalIndices().get(frame),
            mesh.getFrameNormalIndices().get(nextFrame), frames[2]);
    }

    private static Md2ViewerSelectionGeometry triangle(Md2Mesh mesh,
        Md2ViewerSelection selection, Pose pose)
    {
        int[] vertices = mesh.getTriangles()[2 * selection.getIndex()];
        int[] texCoords = mesh.getTriangles()[2 * selection.getIndex() + 1];
        List<Md2ViewerCornerLabel> corners = new ArrayList<>();
        for ( int j = 0; j < vertices.length; j++ ) {
            corners.add(new Md2ViewerCornerLabel(pose.position(vertices[j]),
                "v " + vertices[j] + " · t " + texCoords[j],
                j == selection.getCorner()));
        }
        String description = "triangle " + selection.getIndex() +
            " · vertices " + join(vertices) +
            " · texture coordinates " + join(texCoords);
        List<int[]> triangles = new ArrayList<>();
        triangles.add(vertices);
        return of(pose, triangles, vertices, corners, description);
    }

    private static Md2ViewerSelectionGeometry command(Md2Mesh mesh,
        Md2ViewerSelection selection, Pose pose)
    {
        CommandList list = commandList(mesh, selection.getIndex());
        int[] indices = (list.isStrip() ? mesh.getGlCmdVertIndexStrip() :
            mesh.getGlCmdVertIndexFan()).get(list.getIndex());
        List<int[]> triangles = new ArrayList<>();
        for ( int j = 2; j < indices.length; j++ ) {
            if ( list.isStrip() ) {
                int a = (j & 1) == 0 ? j - 2 : j - 1;
                int b = (j & 1) == 0 ? j - 1 : j - 2;
                triangles.add(new int[] {indices[a], indices[b], indices[j]});
            }
            else {
                triangles.add(new int[] {indices[0], indices[j - 1],
                    indices[j]});
            }
        }
        List<Md2ViewerCornerLabel> corners = new ArrayList<>();
        if ( indices.length <= MAX_COMMAND_LABELS ) {
            for ( int j = 0; j < indices.length; j++ ) {
                corners.add(new Md2ViewerCornerLabel(
                    pose.position(indices[j]), j + ": v " + indices[j],
                    false));
            }
        }
        String description = "glCommand " + selection.getIndex() +
            " · triangle " + (list.isStrip() ? "strip" : "fan") + " of " +
            indices.length + " vertices";
        return of(pose, triangles, indices, corners, description);
    }

    /**
    @param triangles the vertex indices of each triangle
    @param vertices the vertex indices whose mean is the center
    */
    private static Md2ViewerSelectionGeometry of(Pose pose,
        List<int[]> triangles, int[] vertices,
        List<Md2ViewerCornerLabel> corners, String description)
    {
        float[] fill = new float[9 * triangles.size()];
        float[] edges = new float[18 * triangles.size()];
        Vector3Dd facing = new Vector3Dd();
        for ( int i = 0; i < triangles.size(); i++ ) {
            int[] triangle = triangles.get(i);
            Vector3Dd[] points = new Vector3Dd[triangle.length];
            for ( int j = 0; j < triangle.length; j++ ) {
                points[j] = pose.position(triangle[j]);
            }
            for ( int j = 0; j < points.length; j++ ) {
                Vector3Dd p = points[j];
                Vector3Dd q = points[(j + 1) % 3];
                put(fill, 9 * i + 3 * j, p);
                put(edges, 18 * i + 6 * j, p);
                put(edges, 18 * i + 6 * j + 3, q);
            }
            facing = facing.add(outerNormal(pose, triangle, points));
        }
        Vector3Dd center = new Vector3Dd();
        for ( int vertex : vertices ) {
            center = center.add(pose.position(vertex));
        }
        if ( vertices.length > 0 ) {
            center = center.multiply(1.0 / vertices.length);
        }
        Vector3Dd normal = facing.length() > MIN_NORMAL_LENGTH ?
            facing.normalized() : null;
        return new Md2ViewerSelectionGeometry(fill, edges,
            Collections.unmodifiableList(corners), description, center,
            normal);
    }

    /**
    The normal of a triangle, as long as twice its area, turned to the side
    its vertex normals point to: the winding of the triangles of a model does
    not tell which of their sides is the outer one, its vertex normals do.
    */
    private static Vector3Dd outerNormal(Pose pose, int[] triangle,
        Vector3Dd[] points)
    {
        Vector3Dd normal = points[1].subtract(points[0])
            .crossProduct(points[2].subtract(points[0]));
        Vector3Dd outward = new Vector3Dd();
        for ( int vertex : triangle ) {
            outward = outward.add(pose.normal(vertex));
        }
        return normal.dotProduct(outward) < 0 ? normal.multiply(-1) : normal;
    }

    private static void put(float[] target, int offset, Vector3Dd p)
    {
        target[offset] = (float)p.x();
        target[offset + 1] = (float)p.y();
        target[offset + 2] = (float)p.z();
    }

    private static String join(int[] values)
    {
        StringBuilder text = new StringBuilder();
        for ( int i = 0; i < values.length; i++ ) {
            if ( i > 0 ) {
                text.append(", ");
            }
            text.append(values[i]);
        }
        return text.toString();
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
