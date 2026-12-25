#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceLabel.h"
#include "vsdk/toolkit/io/geometry/max3ds/Reader3ds.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMeshBuilder.h"

// The label types, as Java names its classes
static const char *SCENE_TYPE = "vsdk.toolkit.environment.scene.SimpleScene";
static const char *BODY_TYPE = "vsdk.toolkit.environment.scene.SimpleBody";

/// Light green, with white highlights, as the materials of imported bodies
static SimpleMaterial *
defaultMaterial()
{
    return new SimpleMaterial(SimpleMaterial()
        .withAmbient(ColorRgb(0.2, 0.2, 0.2))
        .withDiffuse(ColorRgb(0.5, 0.9, 0.5))
        .withSpecular(ColorRgb(1, 1, 1))
        .withDoubleSided(TRUE));
}

/// A body with the geometry at the origin, without rotation
static SimpleBody *
importedBody(TriangleMesh *mesh, const String &name)
{
    SimpleBody *body = new SimpleBody();

    body->setGeometry(mesh);
    body->setPosition(Vector3Dd());
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(defaultMaterial());
    body->setName(name);
    return body;
}

Reader3ds::Reader3ds(): readStatus(PERSISTENCE_OK), readProblem()
{
}

int
Reader3ds::getReadStatus() const
{
    return readStatus;
}

const String &
Reader3ds::getReadProblem() const
{
    return readProblem;
}

void
Reader3ds::fail(int status, const String &problem)
{
    readStatus = status;
    readProblem = problem;
}

BOOLEAN
Reader3ds::importEnvironment(PersistenceElement *source, const String &pathname,
                             const String &sourcename, SimpleScene *inoutSimpleScene)
{
    _Reader3dsFolderImages images(pathname);

    return read(source, sourcename, &images, inoutSimpleScene);
}

BOOLEAN
Reader3ds::read(PersistenceElement *source, const String &sourceName,
                Function<const String &, Image *> *textures, SimpleScene *inoutSimpleScene)
{
    _Reader3dsMaterialLibrary materials(textures, inoutSimpleScene);
    _Reader3dsChunk main;
    String problem;
    PersistenceLabel *label;
    int result;

    fail(PERSISTENCE_OK, String());
    label = source->startLabel(_Reader3dsChunk::TYPE, "chunk");
    result = _Reader3dsChunk::readMain(source, &main);
    if ( result == PERSISTENCE_OK && main.getId() != _Reader3dsChunk::ID_MAIN ) {
        result = _Reader3dsChunk::FORMAT_ERROR;
        problem = String("\"") + sourceName + "\" is not a 3DS format file, doesn't start with " +
            "0x4D4D header chunk.";
    }
    if ( result == PERSISTENCE_OK ) {
        result = readMain(main, &materials, inoutSimpleScene, &problem);
    }
    if ( result == PERSISTENCE_OK ) {
        result = main.skipRest();
    }
    source->endLabel(label);
    if ( result == _Reader3dsChunk::FORMAT_ERROR ) {
        fail(PERSISTENCE_OK, problem);
        return FALSE;
    }
    if ( result == PERSISTENCE_END_OF_STREAM ) {
        fail(result, String("3DS data \"") + sourceName + "\" end before their chunks");
        return FALSE;
    }
    if ( result != PERSISTENCE_OK ) {
        fail(result, String("3DS data \"") + sourceName + "\" cannot be read");
        return FALSE;
    }
    return TRUE;
}

int
Reader3ds::readMain(const _Reader3dsChunk &main, _Reader3dsMaterialLibrary *materials,
                    SimpleScene *scene, String *outProblem)
{
    PersistenceElement *data = main.getData();
    PersistenceLabel *label;
    PersistenceLabel *chunkLabel;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    label = data->startLabel(SCENE_TYPE, "scene");
    result = main.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabel = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = main.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_MESH ) {
            result = readMesh(chunk, materials, scene, outProblem);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        data->endLabel(chunkLabel);
        if ( result == PERSISTENCE_OK ) {
            result = main.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return result;
}

int
Reader3ds::readMesh(const _Reader3dsChunk &mesh, _Reader3dsMaterialLibrary *materials,
                    SimpleScene *scene, String *outProblem)
{
    PersistenceElement *data = mesh.getData();
    PersistenceLabel *label;
    PersistenceLabel *chunkLabel;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    label = data->startLabel(SCENE_TYPE, "editor");
    result = mesh.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabel = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = mesh.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_MATERIAL ) {
            result = materials->read(chunk);
        }
        else if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_OBJECT_BLOCK ) {
            result = readObjectBlock(chunk, materials, scene, outProblem);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        data->endLabel(chunkLabel);
        if ( result == PERSISTENCE_OK ) {
            result = mesh.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return result;
}

/// An object block is a name followed by the chunks of the object
int
Reader3ds::readObjectBlock(const _Reader3dsChunk &objectBlock, _Reader3dsMaterialLibrary *materials,
                           SimpleScene *scene, String *outProblem)
{
    PersistenceElement *data = objectBlock.getData();
    PersistenceLabel *label;
    PersistenceLabel *chunkLabel;
    _Reader3dsChunk chunk;
    TriangleMesh *mesh;
    String name;
    BOOLEAN more = FALSE;
    int result;

    label = data->startLabel(BODY_TYPE, "object");
    result = data->readAsciiString(&name);
    if ( result == PERSISTENCE_OK ) {
        result = objectBlock.hasSubChunk(&more);
    }
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabel = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = objectBlock.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_TRIANGLE_MESH ) {
            mesh = new TriangleMesh();
            result = _Reader3dsMeshBuilder::read(chunk, materials, mesh, outProblem);
            if ( result == PERSISTENCE_OK ) {
                scene->getSimpleBodies().add(importedBody(mesh, name));
            }
            else {
                delete mesh;
            }
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        data->endLabel(chunkLabel);
        if ( result == PERSISTENCE_OK ) {
            result = objectBlock.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return result;
}
