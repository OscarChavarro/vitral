package vsdk.toolkit.io.geometry.obj;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Triangle;
import vsdk.toolkit.environment.geometry.element.Vertex;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

/**
What an OBJ file gives for one object (`o` or `g`) up to the next one: the
triangles of its faces, the materials it selects and the textures it maps.
The positions, normals and texture coordinates belong to the whole file.

<p>The material ranges of the mesh are pairs (triangle, material): the
first is (0, 0), and each later one gives the triangle where a selection
ends and the material that was selected. The texture ranges are a pair (0,
texture) for each `usemap` of the object, with 0 for no texture, after a
first (0, 0), in the order of the textures: the triangle where a texture
starts is not kept.</p>
*/
final class _ReaderObjMeshBuilder
{
    private static final Matrix4x4d Y_UP_TO_Z_UP =
        new Matrix4x4d().axisRotation(Math.toRadians(90),
            new Vector3Dd(1, 0, 0));

    private String name;
    private final List<_ReaderObjVertex[]> triangles =
        new ArrayList<_ReaderObjVertex[]>();
    /// BORROW: elements are materials of the library, null for a default, or the default made by
    /// `build`; the mesh of `build` keeps them.
    private final List<SimpleMaterial> materials =
        new ArrayList<SimpleMaterial>();
    /** Pairs (first triangle, material) of each material selection. */
    private final List<int[]> materialSelections = new ArrayList<int[]>();
    /// BORROW: elements are textures of the OBJ read; owned at its end by the mesh group.
    private final List<RGBAImageUncompressed> textures =
        new ArrayList<RGBAImageUncompressed>();
    /** The number of `usemap` of each texture, with 0 for no texture. */
    private final List<Integer> textureSelections = new ArrayList<Integer>();

    _ReaderObjMeshBuilder(String name)
    {
        this.name = name;
        textureSelections.add(1);
    }

    String getName()
    {
        return name;
    }

    void setName(String name)
    {
        this.name = name;
    }

    /** Adds the fan of triangles of a polygon: (0, i - 1, i) for each i. */
    void addPolygon(List<_ReaderObjVertex> corners)
    {
        for ( int i = 2; i < corners.size(); i++ ) {
            triangles.add(new _ReaderObjVertex[] {corners.get(0),
                corners.get(i - 1), corners.get(i)});
        }
    }

    /** Selects a material from the next triangle on; null for a default. */
    /// BORROW: `materialRef`: material of the library, or null; kept in `materials`, and then in
    /// the mesh of `build`.
    void useMaterial(SimpleMaterial materialRef)
    {
        materials.add(materialRef);
        materialSelections.add(
            new int[] {triangles.size(), materials.size() - 1});
    }

    /**
    When the object selects no material, selects the first one of the
    library for all of it.
    */
    void useFirstMaterialOf(_ReaderObjMaterialLibrary library)
    {
        if ( materials.isEmpty() && !library.isEmpty() ) {
            materials.add(library.first());
            materialSelections.add(new int[] {0, 0});
        }
    }

    /** Maps a texture from the next triangle on; null for none. */
    /// BORROW: `textureRef`: texture of the OBJ read, or null; owned at its end by the mesh group.
    void useTexture(RGBAImageUncompressed textureRef)
    {
        int index = 0;
        if ( textureRef != null ) {
            index = textures.indexOf(textureRef) + 1;
            if ( index == 0 ) {
                textures.add(textureRef);
                textureSelections.add(0);
                index = textures.size();
            }
        }
        textureSelections.set(index, textureSelections.get(index) + 1);
    }

    /**
    The mesh, with a vertex for each distinct corner, turned as the other
    readers turn their models: the y axis of the file becomes the z axis.
    */
    TriangleMesh build(List<Vector3Dd> positions, List<Vector3Dd> normals,
        List<Vector3Dd> textureCoordinates)
    {
        Map<_ReaderObjVertex, Integer> vertexIndexes =
            new HashMap<_ReaderObjVertex, Integer>();
        List<Vertex> vertexes = new ArrayList<Vertex>();
        Triangle[] meshTriangles = new Triangle[triangles.size()];
        for ( int i = 0; i < triangles.size(); i++ ) {
            int[] points = new int[3];
            for ( int j = 0; j < 3; j++ ) {
                _ReaderObjVertex corner = triangles.get(i)[j];
                Integer index = vertexIndexes.get(corner);
                if ( index == null ) {
                    index = vertexes.size();
                    vertexIndexes.put(corner, index);
                    vertexes.add(vertex(corner, positions, normals,
                        textureCoordinates));
                }
                points[j] = index;
            }
            meshTriangles[i] = new Triangle(points[0], points[1], points[2]);
        }

        TriangleMesh mesh = new TriangleMesh();
        mesh.setName(name);
        mesh.setVertexes(vertexes.toArray(new Vertex[vertexes.size()]),
            true, false, false, true);
        mesh.setTriangles(meshTriangles);
        if ( materials.isEmpty() ) {
            materials.add(new SimpleMaterial()
                .withName("default obj material").withDoubleSided(false));
        }
        mesh.setMaterials(meshMaterials());
        mesh.setMaterialRanges(materialRanges());
        mesh.setTextures(textures.toArray(
            new RGBAImageUncompressed[textures.size()]));
        mesh.setTextureRanges(textureRanges());
        return mesh;
    }

    /**
    The vertex of a corner; a position out of the file is its first one, and
    a missing normal or texture coordinate is 0.
    */
    private static Vertex vertex(_ReaderObjVertex corner,
        List<Vector3Dd> positions, List<Vector3Dd> normals,
        List<Vector3Dd> textureCoordinates)
    {
        int position = _ReaderObjVertex.resolve(corner.getPosition(),
            positions.size());
        Vertex vertex = new Vertex(Y_UP_TO_Z_UP.multiply(
            positions.get(Math.max(position, 0))));
        int normal = _ReaderObjVertex.resolve(corner.getNormal(), normals.size());
        vertex.setNormal(normal < 0 ? new Vector3Dd(0, 0, 0) :
            Y_UP_TO_Z_UP.multiply(normals.get(normal)));
        int uv = _ReaderObjVertex.resolve(corner.getTextureCoordinate(),
            textureCoordinates.size());
        if ( uv >= 0 ) {
            vertex.setU(textureCoordinates.get(uv).x());
            vertex.setV(textureCoordinates.get(uv).y());
        }
        return vertex;
    }

    /** The materials, with a default one for those that were not found. */
    private SimpleMaterial[] meshMaterials()
    {
        SimpleMaterial[] out = new SimpleMaterial[materials.size()];
        for ( int i = 0; i < out.length; i++ ) {
            out[i] = materials.get(i) != null ? materials.get(i) :
                new SimpleMaterial().withDoubleSided(false);
        }
        return out;
    }

    private int[][] materialRanges()
    {
        List<int[]> selections = new ArrayList<int[]>(materialSelections);
        selections.add(new int[] {triangles.size(), materials.size() - 1});
        int[][] ranges = new int[selections.size()][2];
        for ( int i = 1; i < ranges.length; i++ ) {
            ranges[i][0] = selections.get(i)[0];
            ranges[i][1] = selections.get(i - 1)[1];
        }
        return ranges;
    }

    private int[][] textureRanges()
    {
        List<int[]> ranges = new ArrayList<int[]>();
        for ( int texture = 0; texture < textureSelections.size(); texture++ ) {
            for ( int i = 0; i < textureSelections.get(texture); i++ ) {
                ranges.add(new int[] {0, texture});
            }
        }
        return ranges.toArray(new int[ranges.size()][]);
    }
}
