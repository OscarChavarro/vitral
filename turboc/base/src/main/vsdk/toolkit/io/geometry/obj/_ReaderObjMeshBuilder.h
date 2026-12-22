#ifndef __READER_OBJ_MESH_BUILDER__
#define __READER_OBJ_MESH_BUILDER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjMaterialLibrary.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjVertex.h"
#include "vsdk/toolkit/media/image/Image.h"

// What an OBJ file gives for one object (`o` or `g`) up to the next one: the
// triangles of its faces, the materials it selects and the textures it maps.
// The positions, normals and texture coordinates belong to the whole file.
//
// The material ranges of the mesh are pairs (triangle, material): the first
// is (0, 0), and each later one gives the triangle where a selection ends
// and the material that was selected. The texture ranges are a pair (0,
// texture) for each `usemap` of the object, with 0 for no texture, after a
// first (0, 0), in the order of the textures: the triangle where a texture
// starts is not kept.
//
// The mesh does not own its materials, as in the other readers of this port.
class _ReaderObjMeshBuilder {
  private:
    String name;
    // Three corners for each triangle.
    ArrayList<_ReaderObjVertex> corners;
    // NULL for a default material.
    ArrayList<SimpleMaterial*> materials;
    // Pairs (first triangle, material) of each material selection.
    ArrayList< ArrayList<int> > materialSelections;
    ArrayList<Image*> textures;
    // The number of `usemap` of each texture, with 0 for no texture.
    ArrayList<int> textureSelections;

    int numTriangles() const;
    ArrayList< ArrayList<int> > materialRanges() const;
    ArrayList< ArrayList<int> > textureRanges() const;

  public:
    explicit _ReaderObjMeshBuilder(const String& name);

    String getName() const;
    void setName(const String& name);

    // Adds the fan of triangles of a polygon: (0, i - 1, i) for each i.
    void addPolygon(const ArrayList<_ReaderObjVertex>& polygon);

    // Selects a copy of a material from the next triangle on; NULL for a
    // default.
    void useMaterial(const SimpleMaterial* material);

    // When the object selects no material, selects the first one of the
    // library for all of it.
    void useFirstMaterialOf(const _ReaderObjMaterialLibrary& library);

    // Maps a texture from the next triangle on; NULL for none.
    void useTexture(Image* texture);

    // The mesh, with a vertex for each distinct corner, turned as the other
    // readers turn their models: the y axis of the file becomes the z axis.
    TriangleMesh build(const ArrayList<Vector3Dd>& positions, const ArrayList<Vector3Dd>& normals,
                       const ArrayList<Vector3Dd>& textureCoordinates);
};

#endif
