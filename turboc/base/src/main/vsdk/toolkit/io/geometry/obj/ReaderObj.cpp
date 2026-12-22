#include "java/io/BufferedReader.h"
#include "java/io/FileReader.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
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
  public:
    String path;
    ArrayList<Vector3Dd> positions;
    ArrayList<Vector3Dd> normals;
    ArrayList<Vector3Dd> textureCoordinates;
    HashMap<String, Image*> textures;
    TriangleMeshGroup* group;
    _ReaderObjMaterialLibrary materials;
    _ReaderObjMeshBuilder object;
    String problem;

    explicit _ReaderObjReading(const String& inPath)
        : path(inPath), group(new TriangleMeshGroup()), object("OBJ_default_material")
    {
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
static Image* textureOf(_ReaderObjReading& reading, const String& name)
{
    if ( !reading.textures.containsKey(name) ) {
        Image* texture = 0;
        if ( !name.equals("(null)") ) {
            texture = (Image*)ImagePersistence::importRGBA(File(sibling(reading.path, name)));
        }
        reading.textures.put(name, texture);
    }
    return *reading.textures.get(name);
}

// The vector of the first numbers after the keyword; 0 for the rest.
static BOOLEAN vectorOf(_ReaderObjReading& reading, const ArrayList<String>& tokens, int count,
                        const String& line, Vector3Dd* vector)
{
    double values[3];
    values[0] = values[1] = values[2] = 0.0;
    int i;
    for ( i = 0; i < count; i++ ) {
        String text;
        if ( !_ReaderObjLines::token(tokens, i + 1, line, &text, &reading.problem) ) {
            return FALSE;
        }
        if ( !_ReaderObjLines::parseDouble(text, &values[i]) ) {
            return _ReaderObjLines::malformed(line, &reading.problem);
        }
    }
    if ( count < 3 && tokens.size() > 3 &&
         !_ReaderObjLines::parseDouble(tokens.get(3), &values[2]) ) {
        values[2] = 0.0;
    }
    *vector = Vector3Dd(values[0], values[1], values[2]);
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
            reading.positions.add(vector);
        }
        else {
            reading.normals.add(vector);
        }
    }
    else if ( keyword.equals("vt") ) {
        if ( !vectorOf(reading, tokens, 2, line, &vector) ) {
            return FALSE;
        }
        reading.textureCoordinates.add(vector);
    }
    else if ( keyword.equals("f") ) {
        ArrayList<_ReaderObjVertex> corners;
        long int i;
        for ( i = 1; i < tokens.size(); i++ ) {
            corners.add(_ReaderObjVertex::parse(tokens.get(i)));
        }
        reading.object.addPolygon(corners);
    }
    else if ( keyword.equals("mtllib") || keyword.equals("usemtl") || keyword.equals("usemap") ) {
        // The name after the keyword
        if ( !_ReaderObjLines::token(tokens, 1, line, &argument, &reading.problem) ) {
            return FALSE;
        }
        if ( keyword.equals("mtllib") ) {
            reading.materials = _ReaderObjMaterialLibrary();
            return _ReaderObjMaterialLibrary::read(sibling(reading.path, argument),
                                                   &reading.materials, &reading.problem);
        }
        if ( keyword.equals("usemtl") ) {
            reading.object.useMaterial(reading.materials.get(argument));
        }
        else {
            reading.object.useTexture(textureOf(reading, argument));
        }
    }
    else if ( keyword.equals("o") || keyword.equals("g") ) {
        String name = tokens.size() > 1 ? tokens.get(1) : reading.object.getName();
        if ( reading.positions.size() == 0 ) {
            // Before the first position, the object only gets a name
            reading.object.setName(name);
        }
        else {
            reading.endObject();
            reading.object = _ReaderObjMeshBuilder(name);
        }
    }
    // comments, smoothing groups and other statements are not used
    return TRUE;
}

// The group of the meshes of the file; NULL, with the problem, where Java
// throws.
static TriangleMeshGroup* readFile(const File& file, String* problem)
{
    if ( !file.isFile() || !file.canRead() ) {
        *problem = String("OBJ file \"") + file.getPath() + "\" cannot be read";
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
        *problem = reading.problem;
        reading.group->takeOwnershipOfMeshResources();
        delete reading.group;
        return 0;
    }
    reading.endObject();
    // The materials and textures built for the meshes go with the group
    reading.group->takeOwnershipOfMeshResources();
    return reading.group;
}

static SimpleMaterial defaultMaterial()
{
    return SimpleMaterial()
        .withAmbient(ColorRgb(0.2, 0.2, 0.2))
        .withDiffuse(ColorRgb(0.5, 0.9, 0.5))
        .withSpecular(ColorRgb(1, 1, 1))
        .withDoubleSided(FALSE);
}

void ReaderObj::importEnvironment(const File& sceneFile, SimpleScene* scene, String* problem)
{
    if ( scene == 0 ) {
        return;
    }
    String failure;
    TriangleMeshGroup* group = readFile(sceneFile, &failure);
    if ( group == 0 ) {
        if ( problem != 0 ) {
            *problem = failure;
        }
        else {
            Logger::reportMessage("ReaderObj", Logger::ERROR, "importEnvironment", failure);
        }
        return;
    }
    SimpleBody* body = new SimpleBody();
    body->setGeometry(group);
    body->setPosition(Vector3Dd());
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(new SimpleMaterial(defaultMaterial()));
    scene->getSimpleBodies().add(body);
}
