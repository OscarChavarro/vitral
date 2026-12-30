#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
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
/// BORROW: string constant; never deleted.
static const char *SCENE_TYPE = "vsdk.toolkit.environment.scene.SimpleScene";
/// BORROW: string constant; never deleted.
static const char *BODY_TYPE = "vsdk.toolkit.environment.scene.SimpleBody";

/// Light green, with white highlights, as the materials of imported bodies
/// OWN (return): new object; the caller deletes it.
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
/// OWN: `mesh`: ownership passes to the new body, which deletes it in its destructor.
/// OWN (return): new object; the caller deletes it.
static SimpleBody *
importedBody(TriangleMesh *mesh, const String &name)
{
    /// OWN: returned to the caller.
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
Reader3ds::importEnvironment(PersistenceElement *sourceRef, const String &pathname,
                             const String &sourcename, SimpleScene *inoutSimpleSceneRef)
{
    _Reader3dsFolderImages images(pathname);

    return read(sourceRef, sourcename, &images, inoutSimpleSceneRef);
}

BOOLEAN
Reader3ds::read(PersistenceElement *sourceRef, const String &sourceName,
                Function<const String &, Image *> *texturesRef, SimpleScene *inoutSimpleSceneRef)
{
    _Reader3dsMaterialLibrary materials(texturesRef, inoutSimpleSceneRef);
    _Reader3dsChunk main;
    String problem;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    int result;

    fail(PERSISTENCE_OK, String());
    labelRef = sourceRef->startLabel(_Reader3dsChunk::TYPE, "chunk");
    result = _Reader3dsChunk::readMain(sourceRef, &main);
    if ( result == PERSISTENCE_OK && main.getId() != _Reader3dsChunk::ID_MAIN ) {
        result = _Reader3dsChunk::FORMAT_ERROR;
        problem = String("\"") + sourceName + "\" is not a 3DS format file, doesn't start with " +
            "0x4D4D header chunk.";
    }
    if ( result == PERSISTENCE_OK ) {
        result = readMain(main, &materials, inoutSimpleSceneRef, &problem);
    }
    if ( result == PERSISTENCE_OK ) {
        result = main.skipRest();
    }
    sourceRef->endLabel(labelRef);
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
Reader3ds::readMain(const _Reader3dsChunk &main, _Reader3dsMaterialLibrary *materialsRef,
                    SimpleScene *sceneRef, String *outProblemRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement *dataRef = main.getData();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *chunkLabelRef;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    labelRef = dataRef->startLabel(SCENE_TYPE, "scene");
    result = main.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabelRef = dataRef->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = main.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_MESH ) {
            result = readMesh(chunk, materialsRef, sceneRef, outProblemRef);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        dataRef->endLabel(chunkLabelRef);
        if ( result == PERSISTENCE_OK ) {
            result = main.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    return result;
}

int
Reader3ds::readMesh(const _Reader3dsChunk &mesh, _Reader3dsMaterialLibrary *materialsRef,
                    SimpleScene *sceneRef, String *outProblemRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement *dataRef = mesh.getData();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *chunkLabelRef;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    labelRef = dataRef->startLabel(SCENE_TYPE, "editor");
    result = mesh.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabelRef = dataRef->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = mesh.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_MATERIAL ) {
            result = materialsRef->read(chunk);
        }
        else if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_OBJECT_BLOCK ) {
            result = readObjectBlock(chunk, materialsRef, sceneRef, outProblemRef);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        dataRef->endLabel(chunkLabelRef);
        if ( result == PERSISTENCE_OK ) {
            result = mesh.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    return result;
}

/// An object block is a name followed by the chunks of the object
int
Reader3ds::readObjectBlock(const _Reader3dsChunk &objectBlock, _Reader3dsMaterialLibrary *materialsRef,
                           SimpleScene *sceneRef, String *outProblemRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement *dataRef = objectBlock.getData();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *chunkLabelRef;
    _Reader3dsChunk chunk;
    /// OWN: deleted in this function, handed to `geometry`.
    TriangleMesh *mesh;
    String name;
    BOOLEAN more = FALSE;
    int result;

    labelRef = dataRef->startLabel(BODY_TYPE, "object");
    result = dataRef->readAsciiString(&name);
    if ( result == PERSISTENCE_OK ) {
        result = objectBlock.hasSubChunk(&more);
    }
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabelRef = dataRef->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = objectBlock.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_TRIANGLE_MESH ) {
            mesh = new TriangleMesh();
            result = _Reader3dsMeshBuilder::read(chunk, materialsRef, mesh, outProblemRef);
            if ( result == PERSISTENCE_OK ) {
                sceneRef->getSimpleBodies().add(importedBody(mesh, name));
            }
            else {
                delete mesh;
            }
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        dataRef->endLabel(chunkLabelRef);
        if ( result == PERSISTENCE_OK ) {
            result = objectBlock.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    return result;
}
