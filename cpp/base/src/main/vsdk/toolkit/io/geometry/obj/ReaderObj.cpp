#include "java/io/BufferedReader.h"
#include "java/io/FileReader.h"
#include "java/io/IOException.h"
#include "java/lang/Double.h"
#include "java/lang/Exception.h"
#include "java/lang/NumberFormatException.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/io/geometry/obj/ReaderObj.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjLines.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjMaterialLibrary.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjMeshBuilder.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjVertex.h"

/** The state of a read. */
class _ReaderObjReading {
  private:
    java::String path;
    java::ArrayList<Vector3Dd> positions;
    java::ArrayList<Vector3Dd> normals;
    java::ArrayList<Vector3Dd> textureCoordinates;
    /// BORROW: elements of `loadedImages`; null for a file not read.
    java::HashMap<java::String, Image*> textures;
    /// OWN: in `finish`, the images that a mesh uses pass to the group and the others are deleted.
    java::ArrayList<Image*> loadedImages;
    /// OWN: returned by `read` to its caller, or deleted there when an exception leaves it.
    TriangleMeshGroup* group;
    _ReaderObjMaterialLibrary materials;
    _ReaderObjMeshBuilder object;

  public:
    explicit _ReaderObjReading(const java::String& path)
        : path(path), group(new TriangleMeshGroup()), object("OBJ_default_material")
    {
    }

    /**
    Ends the read, also after an exception: the group owns the materials and
    the images of its meshes, and what no mesh uses is deleted.
    */
    void finish()
    {
        object.releaseMaterials();
        group->takeOwnershipOfMeshResources();
        for ( long int i = 0; i < loadedImages.size(); i++ ) {
            bool used = false;
            for ( long int j = 0; j < group->getMeshes().size() && !used; j++ ) {
                used = group->getMeshes().get(j).getTextures().contains(loadedImages.get(i));
            }
            if ( !used ) {
                delete loadedImages.get(i);
            }
        }
        loadedImages.clear();
    }

    /** Adds the mesh of the object, if it has triangles. */
    void endObject()
    {
        if ( positions.size() == 0 ) {
            return;
        }
        object.useFirstMaterialOf(materials);
        TriangleMesh mesh = object.build(positions, normals, textureCoordinates);
        if ( mesh.getNumVertices() > 0 ) {
            group->addMesh(mesh);
        }
        else {
            // Nobody else references the materials built for it
            mesh.setOwnsMaterials(true);
        }
    }

    const java::String& getPath() const { return path; }
    java::ArrayList<Vector3Dd>& getPositions() { return positions; }
    java::ArrayList<Vector3Dd>& getNormals() { return normals; }
    java::ArrayList<Vector3Dd>& getTextureCoordinates() { return textureCoordinates; }
    java::HashMap<java::String, Image*>& getTextures() { return textures; }
    java::ArrayList<Image*>& getLoadedImages() { return loadedImages; }
    /// OWN (return): the attribute `group`: `read` returns it to its caller, or deletes it when an
    /// exception leaves it; this state never deletes it.
    TriangleMeshGroup* getGroup() const { return group; }
    _ReaderObjMaterialLibrary& getMaterials() { return materials; }
    void setMaterials(const _ReaderObjMaterialLibrary& value) { materials = value; }
    _ReaderObjMeshBuilder& getObject() { return object; }
    void setObject(const _ReaderObjMeshBuilder& value) { object = value; }
};

/** The file of the name beside the file of the path. */
static java::String sibling(const java::String& path, const java::String& name)
{
    int end = path.lastIndexOf('/');
    if ( path.lastIndexOf('\\') > end ) {
        end = path.lastIndexOf('\\');
    }
    return path.substring(0, end + 1) + name;
}

/** The name after the keyword. */
static java::String argument(const java::ArrayList<java::String>& tokens, const java::String& line)
{
    return _ReaderObjLines::token(tokens, 1, line);
}

/**
The texture of a file beside the OBJ file, read once; null for `(null)` and
for files that cannot be read.
*/
/// BORROW (return): image of `loadedImages`; may be null; never deleted by the caller.
static Image* texture(_ReaderObjReading& reading, const java::String& name)
{
    if ( !reading.getTextures().containsKey(name) ) {
        /// OWN: handed to list `loadedImages`; may be null.
        Image* texture = 0;
        if ( !name.equals("(null)") ) {
            try {
                texture = ImagePersistence::importRGBA(java::File(sibling(reading.getPath(), name)));
            }
            catch ( const java::Exception& ) {
                texture = 0;
            }
        }
        if ( texture != 0 ) {
            reading.getLoadedImages().add(texture);
        }
        reading.getTextures().put(name, texture);
    }
    return *reading.getTextures().get(name);
}

/** The vector of the first numbers after the keyword; 0 for the rest. */
static Vector3Dd vector(const java::ArrayList<java::String>& tokens, int count,
                        const java::String& line)
{
    double values[3] = {0.0, 0.0, 0.0};
    for ( int i = 0; i < count; i++ ) {
        java::String text = _ReaderObjLines::token(tokens, i + 1, line);
        try {
            values[i] = java::Double::parseDouble(text);
        }
        catch ( const java::NumberFormatException& ) {
            throw _ReaderObjLines::malformed(line);
        }
    }
    if ( count < 3 && tokens.size() > 3 ) {
        try {
            values[2] = java::Double::parseDouble(tokens.get(3));
        }
        catch ( const java::NumberFormatException& ) {
            values[2] = 0.0;
        }
    }
    return Vector3Dd(values[0], values[1], values[2]);
}

static void readLine(_ReaderObjReading& reading, const java::ArrayList<java::String>& tokens,
                     const java::String& line)
{
    const java::String& keyword = tokens.get(0);
    if ( keyword.equals("v") ) {
        reading.getPositions().add(vector(tokens, 3, line));
    }
    else if ( keyword.equals("vn") ) {
        reading.getNormals().add(vector(tokens, 3, line));
    }
    else if ( keyword.equals("vt") ) {
        reading.getTextureCoordinates().add(vector(tokens, 2, line));
    }
    else if ( keyword.equals("f") ) {
        java::ArrayList<_ReaderObjVertex> corners;
        for ( long int i = 1; i < tokens.size(); i++ ) {
            corners.add(_ReaderObjVertex::parse(tokens.get(i)));
        }
        reading.getObject().addPolygon(corners);
    }
    else if ( keyword.equals("mtllib") ) {
        reading.setMaterials(
            _ReaderObjMaterialLibrary::read(sibling(reading.getPath(), argument(tokens, line))));
    }
    else if ( keyword.equals("usemtl") ) {
        reading.getObject().useMaterial(reading.getMaterials().get(argument(tokens, line)));
    }
    else if ( keyword.equals("usemap") ) {
        reading.getObject().useTexture(texture(reading, argument(tokens, line)));
    }
    else if ( keyword.equals("o") || keyword.equals("g") ) {
        java::String name = tokens.size() > 1 ? tokens.get(1) : reading.getObject().getName();
        if ( reading.getPositions().size() == 0 ) {
            // Before the first position, the object only gets a name
            reading.getObject().setName(name);
        }
        else {
            reading.endObject();
            reading.setObject(_ReaderObjMeshBuilder(name));
        }
    }
    // comments, smoothing groups and other statements are not used
}

/** @throws java::IOException as importEnvironment */
/// OWN (return): new group; the caller deletes it or gives it to a body.
static TriangleMeshGroup* read(const java::File& file)
{
    if ( !file.isFile() || !file.canRead() ) {
        throw java::IOException(java::String("OBJ file \"") + file.getPath() +
                                "\" cannot be read");
    }
    _ReaderObjReading reading(file.getPath());
    try {
        java::FileReader fileReader(file);
        java::BufferedReader input(&fileReader);
        java::String line;
        while ( input.readLine(line) ) {
            java::ArrayList<java::String> tokens = _ReaderObjLines::tokens(line);
            if ( tokens.size() > 0 ) {
                readLine(reading, tokens, line);
            }
        }
        input.close();
        reading.endObject();
    }
    catch ( ... ) {
        reading.finish();
        delete reading.getGroup();
        throw;
    }
    // The materials and textures built for the meshes go with the group
    reading.finish();
    return reading.getGroup();
}

static SimpleMaterial defaultMaterial()
{
    return SimpleMaterial()
        .withAmbient(ColorRgb(0.2, 0.2, 0.2))
        .withDiffuse(ColorRgb(0.5, 0.9, 0.5))
        .withSpecular(ColorRgb(1, 1, 1))
        .withDoubleSided(false);
}

void ReaderObj::importEnvironment(const java::File& sceneFile, SimpleScene* sceneRef)
{
    if ( sceneRef == 0 ) {
        return;
    }
    // Read first: nothing is left to release when the file is broken
    /// BORROW: result of `read`; valid in this function; never deleted here.
    TriangleMeshGroup* groupRef = read(sceneFile);
    /// OWN: handed to list `getSimpleBodies`.
    SimpleBody* body = new SimpleBody();
    body->setGeometry(groupRef);
    body->setPosition(Vector3Dd());
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(new SimpleMaterial(defaultMaterial()));
    sceneRef->getSimpleBodies().add(body);
}
