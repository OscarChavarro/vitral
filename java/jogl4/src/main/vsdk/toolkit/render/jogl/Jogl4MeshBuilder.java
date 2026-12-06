package vsdk.toolkit.render.jogl;

import vsdk.toolkit.render.TriangleArrayBuilder;

/**
Builds a `Jogl4MeshRenderer.Mesh` from the triangles of a tessellated
surface, with tangents and binormals for bump mapping: the triangles and
their arrays come from `TriangleArrayBuilder`, of `base`.
*/
public final class Jogl4MeshBuilder extends TriangleArrayBuilder {
    public Jogl4MeshBuilder(double characteristicSize)
    {
        super(characteristicSize, true);
    }

    /**
    @return a new mesh with the triangles added
    */
    public Jogl4MeshRenderer.Mesh build()
    {
        return toMesh(buildArrays());
    }

    /**
    @param a triangle arrays with tangent frames (i.e. from
    `GeometryTessellator.tessellate(geometry, true)`), or null
    @return a new mesh with the arrays, or null if there are none
    */
    public static Jogl4MeshRenderer.Mesh toMesh(TriangleArrays a)
    {
        if ( a == null ) {
            return null;
        }
        Jogl4MeshRenderer.Mesh mesh = new Jogl4MeshRenderer.Mesh(a.getPositions(), a.getNormals(), a.getUvs(),
            a.getTangents(), a.getBiNormals(), a.getCharacteristicSize());

        mesh.setFrontVertexCount(a.getFrontVertexCount());
        return mesh;
    }
}
