#include "io/SceneLoader.h"
#include "java/util/ArrayList.txx"

#include "java/lang/Math.h"
#include <cstdio>

#include "model/WaveFrontMaterial.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/obj/ReaderObj.h"
#include "java/io/File.h"

SimpleMaterial
SceneLoader::toLinearMaterial(const SimpleMaterial &m)
{
    const ColorRgb ambient = m.getAmbientReference();
    const ColorRgb diffuse = m.getDiffuseReference();
    const ColorRgb specular = m.getSpecularReference();

    return m.withAmbient(ColorRgb(java::Math::pow(ambient.r(), 2.2), java::Math::pow(ambient.g(), 2.2),
                java::Math::pow(ambient.b(), 2.2)))
        .withDiffuse(ColorRgb(java::Math::pow(diffuse.r(), 2.2), java::Math::pow(diffuse.g(), 2.2),
            java::Math::pow(diffuse.b(), 2.2)))
        .withSpecular(ColorRgb(java::Math::pow(specular.r(), 2.2),
            java::Math::pow(specular.g(), 2.2), java::Math::pow(specular.b(), 2.2)));
}

WaveFrontMaterial
SceneLoader::toWaveFrontMaterial(const SimpleMaterial &m)
{
    WaveFrontMaterial out{};
    const ColorRgb ambient = m.getAmbientReference();
    const ColorRgb diffuse = m.getDiffuseReference();
    const ColorRgb specular = m.getSpecularReference();
    const ColorRgb emission = m.getEmissionReference();
    const ColorRgb transmittance = m.getTransmittanceReference();
    out.ambient = Vector3Df((float)ambient.r(), (float)ambient.g(), (float)ambient.b());
    out.diffuse = Vector3Df((float)diffuse.r(), (float)diffuse.g(), (float)diffuse.b());
    out.specular = Vector3Df((float)specular.r(), (float)specular.g(), (float)specular.b());
    out.emission = Vector3Df((float)emission.r(), (float)emission.g(), (float)emission.b());
    out.transmittance = Vector3Df(
        (float)transmittance.r(), (float)transmittance.g(), (float)transmittance.b());
    out.shininess = (float)m.getPhongExponent();
    out.ior = (float)m.getIndexOfRefraction();
    out.dissolve = (float)m.getOpacity();
    out.illum = WaveFrontMaterial::LAYERS_MASK;
    return out;
}

WaveFrontMaterial
SceneLoader::defaultWaveFrontMaterial()
{
    WaveFrontMaterial out{};
    out.ambient = Vector3Df(0.1f, 0.1f, 0.1f);
    out.diffuse = Vector3Df(0.7f, 0.7f, 0.7f);
    out.specular = Vector3Df(1.0f, 1.0f, 1.0f);
    out.transmittance = Vector3Df(0.0f, 0.0f, 0.0f);
    out.emission = Vector3Df(0.0f, 0.0f, 0.10f);
    out.shininess = 0.0f;
    out.ior = 1.0f;
    out.dissolve = 1.0f;
    out.illum = WaveFrontMaterial::LAYERS_MASK;
    out.textureId = -1;
    return out;
}

int32_t
SceneLoader::resolveTriangleMaterialIndex(
    int triIdx, java::ArrayList<java::ArrayList<int> > &materialRanges)
{
    if (materialRanges.size() == 0) {
        return 0;
    }
    for (long int i = 0; i + 1 < materialRanges.size(); i++) {
        if (materialRanges.get(i).size() >= 1 && materialRanges.get(i + 1).size() >= 2 &&
            triIdx >= materialRanges.get(i).get(0) && triIdx < materialRanges.get(i + 1).get(0)) {
            return materialRanges.get(i + 1).get(1);
        }
    }
    return 0;
}

void
SceneLoader::loadWithVitral(const java::String &filename, ObjSceneData &out)
{
    SimpleScene scene;
    ReaderObj::importEnvironment(java::File(filename.c_str()), &scene);

    auto &simpleBodies = scene.getSimpleBodies();
    for (long int bi = 0; bi < simpleBodies.size(); bi++) {
        SimpleBody *body = simpleBodies.get(bi);
        if (body == nullptr || body->getGeometry() == nullptr) {
            continue;
        }
        auto *group = dynamic_cast<TriangleMeshGroup *>(body->getGeometry());
        if (group == nullptr) {
            continue;
        }

        auto &meshes = group->getMeshes();
        for (long int mi = 0; mi < meshes.size(); mi++) {
            TriangleMesh &mesh = meshes.get(mi);
            auto &positions = mesh.getVertexPositions();
            auto &normals = mesh.getVertexNormals();
            auto &uvs = mesh.getVertexUvs();
            auto &triangles = mesh.getTriangleIndexes();
            auto &materials = mesh.getMaterials();
            auto &materialRanges = mesh.getMaterialRanges();

            const size_t vertexBase = out.vertices.size();
            const size_t numVertices = positions.size() / 3;
            for (size_t vi = 0; vi < numVertices; vi++) {
                AppVertex v{};
                v.pos = Vector3Df((float)positions.get(vi * 3 + 0),
                    (float)positions.get(vi * 3 + 1), (float)positions.get(vi * 3 + 2));
                if (normals.size() >= static_cast<long int>((vi + 1) * 3)) {
                    v.nrm = Vector3Df((float)normals.get(vi * 3 + 0),
                        (float)normals.get(vi * 3 + 1), (float)normals.get(vi * 3 + 2));
                }
                if (uvs.size() >= static_cast<long int>((vi + 1) * 2)) {
                    v.texCoord =
                        Vector2Df((float)uvs.get(vi * 2 + 0), (float)uvs.get(vi * 2 + 1));
                }
                out.vertices.add(v);
            }

            const int32_t materialBase =
                static_cast<int32_t>(out.materials.size());
            for (long int mati = 0; mati < materials.size(); mati++) {
                SimpleMaterial *m = materials.get(mati);
                if (m != nullptr) {
                    out.materials.add(
                        toWaveFrontMaterial(toLinearMaterial(*m)));
                }
            }
            if (out.materials.size() == 0) {
                out.materials.add(defaultWaveFrontMaterial());
            }

            const size_t triCount = triangles.size() / 3;
            for (size_t ti = 0; ti < triCount; ti++) {
                out.indices.add(
                    static_cast<uint32_t>(vertexBase + triangles.get(ti * 3 + 0)));
                out.indices.add(
                    static_cast<uint32_t>(vertexBase + triangles.get(ti * 3 + 1)));
                out.indices.add(
                    static_cast<uint32_t>(vertexBase + triangles.get(ti * 3 + 2)));
                const int32_t localIdx =
                    resolveTriangleMaterialIndex((int)ti, materialRanges);
                out.materialIndices.add(java::Math::max(0, static_cast<int>(materialBase + localIdx)));
            }
        }
    }
    if (out.materials.size() == 0) {
        out.materials.add(defaultWaveFrontMaterial());
    }

}

void
SceneLoader::loadModel(Scene &scene, ObjSceneData &loaded, const java::String &filename, Matrix4x4f transform,
    uint32_t sbtRecordOffset) const
{
    printf("Reading OBJ file: %s\n", filename.c_str());

    loaded.vertices.clear();
    loaded.indices.clear();
    loaded.materials.clear();
    loaded.textures.clear();
    loaded.materialIndices.clear();
    loadWithVitral(filename, loaded);

    ObjectInstance instance;
    instance.transform = transform;
    const long int objIndex = scene.objModels.size();
    instance.objIndex = static_cast<uint32_t>(objIndex);
    instance.sbtRecordOffset = sbtRecordOffset;

    // Avoid copying ObjModel by value: ArrayList has shallow-copy semantics.
    scene.objModels.add(ObjModel());
    ObjModel &modelRef = scene.objModels.get(objIndex);
    modelRef.nbIndices = static_cast<uint32_t>(loaded.indices.size());
    modelRef.nbVertices = static_cast<uint32_t>(loaded.vertices.size());
    for (long int i = 0; i < loaded.materials.size(); i++) {
        modelRef.materialsHost.add(loaded.materials.get(i));
    }

    scene.instances.add(instance);
}
