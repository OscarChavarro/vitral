package vsdk.toolkit.render.jogl;

import vsdk.toolkit.render.TriangleArrayBuilder;

/**
Builds a `Jogl2MeshRenderer.Mesh` from the triangles of a tessellated
surface: the triangles and their arrays come from `TriangleArrayBuilder`,
of `base`. No tangents nor binormals are built, as there is no bump mapping
in the fixed function pipeline (as in the C++ `OpenGL1MeshBuilder`).
*/
public final class Jogl2MeshBuilder extends TriangleArrayBuilder {
    public Jogl2MeshBuilder(double characteristicSize)
    {
        super(characteristicSize, false);
    }

    /**
    @return a new mesh with the triangles added
    */
    public Jogl2MeshRenderer.Mesh build()
    {
        return toMesh(buildArrays());
    }

    /**
    @param a triangle arrays (i.e. from
    `GeometryTessellator.tessellate(geometry, false)`), or null
    @return a new mesh with the arrays, or null if there are none
    */
    public static Jogl2MeshRenderer.Mesh toMesh(TriangleArrays a)
    {
        if ( a == null ) {
            return null;
        }
        Jogl2MeshRenderer.Mesh mesh = new Jogl2MeshRenderer.Mesh(a.getPositions(), a.getNormals(), a.getUvs(),
            a.getCharacteristicSize());

        mesh.setFrontVertexCount(a.getFrontVertexCount());
        return mesh;
    }
}
