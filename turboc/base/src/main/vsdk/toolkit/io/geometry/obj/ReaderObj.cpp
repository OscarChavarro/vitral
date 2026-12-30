#include "java/io/BufferedReader.h"
#include "java/io/FileReader.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/logging/Logger.h"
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

// The state of a read.
class _ReaderObjReading {
  private:
    String path;
    ArrayList<Vector3Dd> positions;
    ArrayList<Vector3Dd> normals;
    ArrayList<Vector3Dd> textureCoordinates;
    /// BORROW: elements of `loadedImages`; null for a file not read.
    HashMap<String, Image*> textures;
    /// OWN: in `finish`, the images that a mesh uses pass to the group and the others are deleted.
    ArrayList<Image*> loadedImages;
    /// OWN: returned by `read` to its caller, or deleted there when the read fails.
    TriangleMeshGroup* group;
    _ReaderObjMaterialLibrary materials;
    _ReaderObjMeshBuilder object;
    String problem;

  public:
    explicit _ReaderObjReading(const String& inPath)
        : path(inPath), group(new TriangleMeshGroup()), object("OBJ_default_material")
    {
    }

    // Ends the read, also one that failed: the group owns the materials and
    // the images of its meshes, and what no mesh uses is deleted.
    void finish()
    {
        long int i;
        long int j;
        object.releaseMaterials();
        group->takeOwnershipOfMeshResources();
        for ( i = 0; i < loadedImages.size(); i++ ) {
            BOOLEAN used = FALSE;
            for ( j = 0; j < group->getMeshes().size() && !used; j++ ) {
                used = group->getMeshes().get(j).getTextures().contains(loadedImages.get(i));
            }
            if ( !used ) {
                delete loadedImages.get(i);
            }
        }
        loadedImages.clear();
    }

    // Adds the mesh of the object, if it has triangles.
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
            mesh.setOwnsMaterials(TRUE);
        }
    }

    const String& getPath() const { return path; }
    ArrayList<Vector3Dd>& getPositions() { return positions; }
    ArrayList<Vector3Dd>& getNormals() { return normals; }
    ArrayList<Vector3Dd>& getTextureCoordinates() { return textureCoordinates; }
    HashMap<String, Image*>& getTextures() { return textures; }
    ArrayList<Image*>& getLoadedImages() { return loadedImages; }
    /// OWN (return): the attribute `group`: `readFile` returns it to its caller, or deletes it when
    /// the read fails; this state never deletes it.
    TriangleMeshGroup* getGroup() const { return group; }
    _ReaderObjMaterialLibrary& getMaterials() { return materials; }
    void setMaterials(const _ReaderObjMaterialLibrary& value) { materials = value; }
    _ReaderObjMeshBuilder& getObject() { return object; }
    void setObject(const _ReaderObjMeshBuilder& value) { object = value; }
    String& getProblem() { return problem; }
};

// The file of the name beside the file of the path.
static String sibling(const String& path, const String& name)
{
    int end = path.lastIndexOf('/');
    if ( path.lastIndexOf('\\') > end ) {
        end = path.lastIndexOf('\\');
    }
    return path.substring(0, end + 1) + name;
}

// The texture of a file beside the OBJ file, read once; NULL for `(null)`
// and for files that cannot be read.
/// BORROW (return): image of `loadedImages`; may be null; never deleted by the caller.
static Image* textureOf(_ReaderObjReading& reading, const String& name)
{
    if ( !reading.getTextures().containsKey(name) ) {
        /// OWN: handed to list `loadedImages`; may be null.
        Image* texture = 0;
        if ( !name.equals("(null)") ) {
            texture = (Image*)ImagePersistence::importRGBA(File(sibling(reading.getPath(), name)));
        }
        if ( texture != 0 ) {
            reading.getLoadedImages().add(texture);
        }
        reading.getTextures().put(name, texture);
    }
    return *reading.getTextures().get(name);
}

// The vector of the first numbers after the keyword; 0 for the rest.
/// BORROW: `vectorRef`: valid during the call; never deleted here.
static BOOLEAN vectorOf(_ReaderObjReading& reading, const ArrayList<String>& tokens, int count,
                        const String& line, Vector3Dd* vectorRef)
{
    double values[3];
    values[0] = values[1] = values[2] = 0.0;
    int i;
    for ( i = 0; i < count; i++ ) {
        String text;
        if ( !_ReaderObjLines::token(tokens, i + 1, line, &text, &reading.getProblem()) ) {
            return FALSE;
        }
        if ( !_ReaderObjLines::parseDouble(text, &values[i]) ) {
            return _ReaderObjLines::malformed(line, &reading.getProblem());
        }
    }
    if ( count < 3 && tokens.size() > 3 &&
         !_ReaderObjLines::parseDouble(tokens.get(3), &values[2]) ) {
        values[2] = 0.0;
    }
    *vectorRef = Vector3Dd(values[0], values[1], values[2]);
    return TRUE;
}

static BOOLEAN readLine(_ReaderObjReading& reading, const ArrayList<String>& tokens,
                        const String& line)
{
    const String& keyword = tokens.get(0);
    Vector3Dd vector;
    String argument;
    if ( keyword.equals("v") || keyword.equals("vn") ) {
        if ( !vectorOf(reading, tokens, 3, line, &vector) ) {
            return FALSE;
        }
        if ( keyword.equals("v") ) {
            reading.getPositions().add(vector);
        }
        else {
            reading.getNormals().add(vector);
        }
    }
    else if ( keyword.equals("vt") ) {
        if ( !vectorOf(reading, tokens, 2, line, &vector) ) {
            return FALSE;
        }
        reading.getTextureCoordinates().add(vector);
    }
    else if ( keyword.equals("f") ) {
        ArrayList<_ReaderObjVertex> corners;
        long int i;
        for ( i = 1; i < tokens.size(); i++ ) {
            corners.add(_ReaderObjVertex::parse(tokens.get(i)));
        }
        reading.getObject().addPolygon(corners);
    }
    else if ( keyword.equals("mtllib") || keyword.equals("usemtl") || keyword.equals("usemap") ) {
        // The name after the keyword
        if ( !_ReaderObjLines::token(tokens, 1, line, &argument, &reading.getProblem()) ) {
            return FALSE;
        }
        if ( keyword.equals("mtllib") ) {
            reading.setMaterials(_ReaderObjMaterialLibrary());
            return _ReaderObjMaterialLibrary::read(sibling(reading.getPath(), argument),
                                                   &reading.getMaterials(), &reading.getProblem());
        }
        if ( keyword.equals("usemtl") ) {
            reading.getObject().useMaterial(reading.getMaterials().get(argument));
        }
        else {
            reading.getObject().useTexture(textureOf(reading, argument));
        }
    }
    else if ( keyword.equals("o") || keyword.equals("g") ) {
        String name = tokens.size() > 1 ? tokens.get(1) : reading.getObject().getName();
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
    return TRUE;
}

// The group of the meshes of the file; NULL, with the problem, where Java
// throws.
/// BORROW: `problemRef`: valid during the call; never deleted here.
/// OWN (return): new object; the caller deletes it.
static TriangleMeshGroup* readFile(const File& file, String* problemRef)
{
    if ( !file.isFile() || !file.canRead() ) {
        *problemRef = String("OBJ file \"") + file.getPath() + "\" cannot be read";
        return 0;
    }
    _ReaderObjReading reading(file.getPath());
    FileReader fileReader(file);
    BufferedReader input(&fileReader);
    String line;
    BOOLEAN read = TRUE;
    while ( read && input.readLine(line) ) {
        ArrayList<String> tokens = _ReaderObjLines::tokens(line);
        if ( tokens.size() > 0 ) {
            read = readLine(reading, tokens, line);
        }
    }
    input.close();
    if ( !read ) {
        *problemRef = reading.getProblem();
        reading.finish();
        delete reading.getGroup();
        return 0;
    }
    reading.endObject();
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
        .withDoubleSided(FALSE);
}

void ReaderObj::importEnvironment(const File& sceneFile, SimpleScene* sceneRef, String* problemRef)
{
    if ( sceneRef == 0 ) {
        return;
    }
    String failure;
    /// OWN: handed to `body`; null when the file cannot be read.
    TriangleMeshGroup* group = readFile(sceneFile, &failure);
    if ( group == 0 ) {
        if ( problemRef != 0 ) {
            *problemRef = failure;
        }
        else {
            Logger::reportMessage("ReaderObj", Logger::ERROR, "importEnvironment", failure);
        }
        return;
    }
    /// OWN: handed to list `getSimpleBodies`.
    SimpleBody* body = new SimpleBody();
    body->setGeometry(group);
    body->setPosition(Vector3Dd());
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(new SimpleMaterial(defaultMaterial()));
    sceneRef->getSimpleBodies().add(body);
}
