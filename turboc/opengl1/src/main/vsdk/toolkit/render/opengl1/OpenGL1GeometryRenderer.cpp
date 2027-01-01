#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include "java/util/ArrayDeque.h"
#include "java/util/TreeMap.h"
#include "java/util/TreeSet.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/ImplicitSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Volume.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/ParametricCurvePainter.h"
#include "vsdk/toolkit/render/TriangleArrayBuilder.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ColoredPrimitiveRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MeshBuilder.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MeshRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MinMaxRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1SelectionCornersRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1SphereRenderer.h"
#include "vsdk/toolkit/render/opengl1/curve/OpenGL1NurbsCurveRenderer.h"
#include "vsdk/toolkit/render/opengl1/volume/OpenGL1PlanarHalfSpaceRenderer.h"
#include "vsdk/toolkit/render/opengl1/volume/OpenGL1VolumeRenderer.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/util/Collections.h"

/*
Geometries other than spheres and curves are presented as triangle meshes
drawn by `OpenGL1MeshRenderer` with the fixed function state of the shading
type, as the OpenGL 4 port does (see `OpenGL4GeometryRenderer`). The meshes
are tessellated by `GeometryTessellator` and cached by its key of the
geometry (made of its parameters, or its identity for the ones that are not
edited while shown), and built again when it changes.
*/

static const long MAX_CACHED_MESHES = 256;
static TreeMap<String, OpenGL1MeshRenderer::Mesh*> meshes;
static TreeSet<String> reportedUnsupported;

static void releaseMeshes()
{
    ArrayList<OpenGL1MeshRenderer::Mesh*> values = meshes.values();
    for ( long i = 0; i < values.size(); i++ ) {
        OpenGL1MeshRenderer::release(values.get(i));
        delete values.get(i);
    }
    meshes.clear();
}

static String format(const char* pattern, ...)
    __attribute__((format(printf, 1, 2)));

static String format(const char* pattern, ...)
{
    char buffer[512];
    va_list args;
    va_start(args, pattern);
    vsnprintf(buffer, sizeof(buffer), pattern, args);
    va_end(args);
    return buffer;
}

/** Characteristic size of a `getMinMax` box, which is deleted here */
static double maxAbsExtent(double* minmax)
{
    double size = OpenGL1MeshBuilder::characteristicSize(minmax);
    delete[] minmax;
    return size;
}

//= Boundary representations ==============================================

/**
Triangles produced by the GLU tessellator for the faces of a boundary
representation, as `Jogl2PolyhedralBoundedSolidRenderer` does in Java: its
faces are planar polygons, maybe with holes (several loops).
*/
struct SolidTessellation {
    ArrayList<Vector3Dd> triangles;
    /// Vertices given to GLU, and the ones it creates at intersections.
    /// GLU keeps pointers to them, so each one is allocated on its own (a
    ArrayList<Vector3Dd*> vertices;

    ~SolidTessellation()
    {
        for ( long i = 0; i < vertices.size(); i++ ) {
            delete vertices.get(i);
        }
    }

    Vector3Dd* addVertex(const Vector3Dd& position)
    {
        Vector3Dd* vertex = new Vector3Dd(position);
        vertices.add(vertex);
        return vertex;
    }
};

static void GLAPIENTRY tessVertex(void* vertex, void* data)
{
    ((SolidTessellation*)data)->triangles.add(*(const Vector3Dd*)vertex);
}

// With an edge flag callback, GLU gives only separate triangles
static void GLAPIENTRY tessEdgeFlag(GLboolean, void*)
{
}

static void GLAPIENTRY tessCombine(GLdouble coords[3], void*[4], GLfloat[4],
                            void** out, void* data)
{
    SolidTessellation* t = (SolidTessellation*)data;
    *out = t->addVertex(Vector3Dd(coords[0], coords[1], coords[2]));
}

/**
@return the key of a position, quantized so vertices shared by faces match
*/
static String vertexKey(const Vector3Dd& p)
{
    const double q = 1.0e6;
    return format("%lld/%lld/%lld", (long long)Cpp98Support::llround(p.x() * q),
                  (long long)Cpp98Support::llround(p.y() * q), (long long)Cpp98Support::llround(p.z() * q));
}

/**
Normal of a vertex of a face: the normal of the face, or (smooth shading)
the average of the normals of the faces sharing the vertex that are within
the smoothing threshold of it.
*/
static Vector3Dd resolveVertexNormal(
    const TreeMap<String, ArrayList<Vector3Dd> >* incident,
    const Vector3Dd& position, const Vector3Dd& faceNormal,
    double thresholdDegrees)
{
    if ( incident == NULL ) {
        return faceNormal;
    }
    const ArrayList<Vector3Dd>* normals = incident->get(vertexKey(position));
    if ( normals == NULL ) {
        return faceNormal;
    }
    double minimumCosine = cos(thresholdDegrees * M_PI / 180.0);
    Vector3Dd sum;
    for ( long i = 0; i < normals->size(); i++ ) {
        if ( (*normals).get(i).dotProduct(faceNormal) >= minimumCosine - 1e-9 ) {
            sum = sum.add((*normals).get(i));
        }
    }
    return sum.length() > 1e-12 ? sum.normalized() : faceNormal;
}

static OpenGL1MeshRenderer::Mesh* buildPolyhedralBoundedSolid(
    PolyhedralBoundedSolid& solid, const RendererConfiguration* quality,
    BOOLEAN doubleSided)
{
    CircularArrayList<_PolyhedralBoundedSolidFace*>& faces = solid.getPolygonsList();
    BOOLEAN smoothNormals =
        quality->getShadingType() != RendererConfiguration::SHADING_TYPE_FLAT &&
        quality->getShadingType() != RendererConfiguration::SHADING_TYPE_NOLIGHT;

    //- Normals of the faces incident to each vertex ----------------------
    TreeMap<String, ArrayList<Vector3Dd> > incident;
    ArrayList<Vector3Dd> faceNormals(Collections<Vector3Dd>::nCopies(faces.size(), Vector3Dd()));
    long f;
    for ( f = 0; f < faces.size(); f++ ) {
        _PolyhedralBoundedSolidFace* face = faces.get(f);
        InfinitePlane* plane = face != NULL ? face->getContainingPlane() : NULL;
        if ( plane == NULL || !(plane->getNormal().length() > 1e-12) ) {
            continue;
        }
        faceNormals.get((long)f) = plane->getNormal().normalized();
        if ( !smoothNormals ) {
            continue;
        }
        for ( long l = 0; l < face->getBoundariesList().size(); l++ ) {
            _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(l);
            if ( loop == NULL || loop->getBoundaryStartHalfEdge() == NULL ) {
                continue;
            }
            _PolyhedralBoundedSolidHalfEdge* start = loop->getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge* he = start;
            do {
                if ( he->getStartingVertex() != NULL ) {
                    const String key = vertexKey(he->getStartingVertex()->getPosition());
                    incident.putIfAbsent(key, ArrayList<Vector3Dd>());
                    incident.get(key)->add(faceNormals.get(f));
                }
                he = he->next();
            } while ( he != NULL && he != start );
        }
    }

    //- Tessellation of each face -----------------------------------------
    GLUtesselator* tess = gluNewTess();
    if ( tess == NULL ) {
        return NULL;
    }
    gluTessCallback(tess, GLU_TESS_VERTEX_DATA, (OpenGL1GluCallback)tessVertex);
    gluTessCallback(tess, GLU_TESS_EDGE_FLAG_DATA, (OpenGL1GluCallback)tessEdgeFlag);
    gluTessCallback(tess, GLU_TESS_COMBINE_DATA, (OpenGL1GluCallback)tessCombine);

    OpenGL1MeshBuilder builder(maxAbsExtent(solid.getMinMax()));
    builder.setDoubleSided(doubleSided);
    for ( f = 0; f < faces.size(); f++ ) {
        _PolyhedralBoundedSolidFace* face = faces.get(f);
        const Vector3Dd& normal = faceNormals.get(f);
        if ( face == NULL || !(normal.length() > 1e-12) ) {
            continue;
        }
        SolidTessellation t;
        // Triangles counterclockwise seen from the outside of the face
        gluTessNormal(tess, normal.x(), normal.y(), normal.z());
        gluTessBeginPolygon(tess, &t);
        for ( long l = 0; l < face->getBoundariesList().size(); l++ ) {
            _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(l);
            if ( loop == NULL || loop->getBoundaryStartHalfEdge() == NULL ) {
                continue;
            }
            gluTessBeginContour(tess);
            _PolyhedralBoundedSolidHalfEdge* start = loop->getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge* he = start;
            do {
                he = he->next();
                if ( he == NULL || he->getStartingVertex() == NULL ) {
                    break;
                }
                Vector3Dd* vertex = t.addVertex(he->getStartingVertex()->getPosition());
                GLdouble c[3] = { vertex->x(), vertex->y(), vertex->z() };
                gluTessVertex(tess, c, vertex);
            } while ( he != start );
            gluTessEndContour(tess);
        }
        gluTessEndPolygon(tess);

        // Port note: no `?:` with NULL as an argument (gcc 2.7.2)
        const TreeMap<String, ArrayList<Vector3Dd> >* incidentNormals = NULL;
        if ( smoothNormals ) {
            incidentNormals = &incident;
        }
        for ( long i = 0; i + 2 < t.triangles.size(); i += 3 ) {
            Vector3Dd n[3];
            for ( int k = 0; k < 3; k++ ) {
                n[k] = resolveVertexNormal(incidentNormals,
                    t.triangles.get(i + k), normal,
                    quality->getVertexNormalSmoothingThresholdDegrees());
            }
            builder.addTriangle(t.triangles.get(i), n[0], 0, 0,
                                t.triangles.get(i + 1), n[1], 0, 0,
                                t.triangles.get(i + 2), n[2], 0, 0);
        }
    }
    gluDeleteTess(tess);
    return builder.build();
}

//= Cache =================================================================

/**
@return a string that identifies the mesh of the geometry (see
`GeometryTessellator::meshKey`), or an empty one (Java's null) if the
geometry is not tessellated to a mesh
*/
static String keyOf(Geometry* geometry)
{
    return GeometryTessellator::meshKey(geometry);
}

/**
@return the mesh of the geometry (see `GeometryTessellator::tessellate`),
or null if it can not be tessellated
*/
static OpenGL1MeshRenderer::Mesh* buildMesh(Geometry* geometry)
{
    TriangleArrayBuilder::TriangleArrays* arrays =
        GeometryTessellator::tessellate(geometry, FALSE);
    OpenGL1MeshRenderer::Mesh* mesh = OpenGL1MeshBuilder::toMesh(arrays);

    delete arrays;
    return mesh;
}

static OpenGL1MeshRenderer::Mesh* obtainMesh(Geometry* geometry)
{
    String key = keyOf(geometry);
    if ( key.isEmpty() ) {
        return NULL;
    }
    OpenGL1MeshRenderer::Mesh** known = meshes.get(key);
    if ( known != NULL ) {
        return (*known);
    }
    OpenGL1MeshRenderer::Mesh* mesh = buildMesh(geometry);
    if ( mesh == NULL ) {
        return NULL;
    }
    if ( meshes.size() >= MAX_CACHED_MESHES ) {
        // Stale meshes (i.e. from geometries edited many times) are
        // recreated on demand
        releaseMeshes();
    }
    meshes.put(key, mesh);
    return mesh;
}

static void reportUnsupported(Geometry* geometry)
{
    String name = geometry->getClassSimpleName();
    if ( reportedUnsupported.add(name) ) {
        fprintf(stderr, "OpenGL1GeometryRenderer: geometry not supported by "
                "the OpenGL 1.2 pipeline yet: %s\n", name.c_str());
    }
}

/**
Draws each mesh of a group (without their bounding volumes nor selection
corners), and then the bounding volume and the selection corners of the
group.
*/
static void drawTriangleMeshGroup(TriangleMeshGroup* group, Camera* camera,
    const ArrayList<Light*>* lights, const SimpleMaterial* material,
    const RendererConfiguration* quality, RGBImageUncompressed* textureMap,
    RGBImageUncompressed* normalMap, const Matrix4x4d& local)
{
    RendererConfiguration meshQuality = quality->clone();
    meshQuality.setBoundingVolume(FALSE);
    meshQuality.setSelectionCorners(FALSE);
    for ( long i = 0; i < group->getMeshes().size(); i++ ) {
        OpenGL1GeometryRenderer::draw(&group->getMeshes().get(i), camera,
            lights, material, &meshQuality, textureMap, normalMap, local);
    }
    if ( quality->isBoundingVolumeSet() ) {
        OpenGL1MinMaxRenderer::draw(group, camera, local);
    }
    if ( quality->isSelectionCornersSet() ) {
        OpenGL1SelectionCornersRenderer::draw(group, camera, local);
    }
}


void OpenGL1GeometryRenderer::draw(Geometry* geometry, Camera* camera,
    const ArrayList<Light*>* lights, const SimpleMaterial* material,
    const RendererConfiguration* quality, RGBImageUncompressed* textureMap,
    RGBImageUncompressed* normalMap,
    const Matrix4x4d& local)
{
    if(!geometry||!camera||!quality)return;
    ParametricCurve* curve = (geometry != NULL && geometry->instanceOf(ParametricCurve::CLASS) ? (ParametricCurve*)geometry : NULL);
    if ( curve != 0 ) {
        // C++ port note: the `OpenGL1ParametricCurveRenderer::draw` of the
        // cpp port, inline
        if ( curve->getPointSize() < 2 ) {
            return;
        }
        Matrix4x4d mvp = camera->calculateProjectionMatrix().multiply(local);
        Gizmo3DDrawList lines;

        ParametricCurvePainter::paintPolylines(&lines, curve,
            quality->getWireColor());
        if ( quality->isPointsSet() ) {
            ParametricCurvePainter::paintVertexCrosses(&lines, curve);
        }
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        OpenGL1LineRenderer::drawLineList(mvp, lines);
        if(quality->isBoundingVolumeSet())OpenGL1MinMaxRenderer::draw(geometry,camera,local);
        if(quality->isSelectionCornersSet())OpenGL1SelectionCornersRenderer::draw(geometry,camera,local);
        glDepthFunc(GL_LESS);
        return;
    }
    if ( geometry->instanceOf(NurbsCurve::CLASS) ) {
        OpenGL1NurbsCurveRenderer::draw((NurbsCurve*)geometry, camera, quality, local);
        return;
    }
    Sphere* sphere = (geometry != NULL && geometry->instanceOf(Sphere::CLASS) ? (Sphere*)geometry : NULL);
    if ( sphere != 0 ) {
        // As in Java, without lights the scene is lit from the camera
        PointLight cameraLight(camera->getPosition(), ColorRgb(1, 1, 1));
        const Light* light = lights && lights->size() ? (*lights).get(0) : &cameraLight;
        const SimpleMaterial defaultMaterial;
        OpenGL1SphereRenderer::draw(sphere, camera, light,
            material ? material : &defaultMaterial, quality,
            textureMap, normalMap, local, 32, 16);
        if(quality->isBoundingVolumeSet())OpenGL1MinMaxRenderer::draw(geometry,camera,local);
        if(quality->isSelectionCornersSet())OpenGL1SelectionCornersRenderer::draw(geometry,camera,local);
        return;
    }

    // C++ port note: the meshes of a group are drawn one by one, as the
    // `OpenGL1TriangleMeshGroupRenderer` of the cpp port does
    if ( geometry->instanceOf(TriangleMeshGroup::CLASS) ) {
        drawTriangleMeshGroup((TriangleMeshGroup*)geometry, camera, lights,
            material, quality, textureMap, normalMap, local);
        return;
    }

    PlanarHalfSpace* halfSpace = (geometry->instanceOf(PlanarHalfSpace::CLASS) ? (PlanarHalfSpace*)geometry : NULL);
    if ( halfSpace != 0 ) {
        OpenGL1PlanarHalfSpaceRenderer::draw(halfSpace, camera, lights,
            material, quality, textureMap, normalMap, local);
        return;
    }

    // Boundary representations are tessellated at each frame, as in Java
    PolyhedralBoundedSolid* solid = (geometry != NULL && geometry->instanceOf(PolyhedralBoundedSolid::CLASS) ? (PolyhedralBoundedSolid*)geometry : NULL);
    if ( solid != 0 ) {
        OpenGL1MeshRenderer::Mesh* mesh = buildPolyhedralBoundedSolid(*solid,
            quality, material != 0 && material->isDoubleSided());
        if ( mesh != 0 ) {
            OpenGL1MeshRenderer::draw(mesh, geometry, camera, lights, material,
                quality, textureMap, normalMap, local);
            OpenGL1MeshRenderer::release(mesh);
            delete mesh;
        }
        return;
    }

    // Other volumes are drawn through their exported boundary representation
    if ( keyOf(geometry).isEmpty() && geometry->instanceOf(Volume::CLASS) &&
         OpenGL1VolumeRenderer::draw((Volume*)geometry, camera, lights,
             material, quality, local) ) {
        return;
    }

    OpenGL1MeshRenderer::Mesh* mesh = obtainMesh(geometry);
    if ( mesh == 0 ) {
        reportUnsupported(geometry);
        return;
    }
    InfinitePlane* plane = (geometry != NULL && geometry->instanceOf(InfinitePlane::CLASS) ? (InfinitePlane*)geometry : NULL);
    if ( plane == 0 ) {
        OpenGL1MeshRenderer::draw(mesh, geometry, camera, lights, material,
            quality, textureMap, normalMap, local);
        return;
    }

    // The bounding volume of an infinite plane is infinite: the bounding
    // volume and the selection corners are drawn around the square shown
    RendererConfiguration meshQuality = quality->clone();
    meshQuality.setBoundingVolume(FALSE);
    meshQuality.setSelectionCorners(FALSE);
    OpenGL1MeshRenderer::draw(mesh, geometry, camera, lights, material,
        &meshQuality, textureMap, normalMap, local);
    double shown[6];
    GeometryTessellator::calculateInfinitePlaneShownMinMax(plane, shown);
    if(quality->isBoundingVolumeSet())OpenGL1MinMaxRenderer::draw(shown,camera,local);
    if(quality->isSelectionCornersSet())OpenGL1SelectionCornersRenderer::draw(shown,camera,local);
}

void OpenGL1GeometryRenderer::dispose()
{
    releaseMeshes();
    OpenGL1VolumeRenderer::dispose();
    OpenGL1MeshRenderer::dispose();
    OpenGL1ColoredPrimitiveRenderer::release();
    OpenGL1LineRenderer::release();
}
