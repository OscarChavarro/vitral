//= References:                                                             =
//= [BLIN1978b] Blinn, James F. "Simulation of wrinkled surfaces", SIGGRAPH =
//=          proceedings, 1978.                                             =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,           =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =
//= [WHIT1980] Whitted, Turner. "An Improved Illumination Model for Shaded  =
//=            Display", 1980.                                              =
//=   rayable objects, with geometries implementing intersection operation  =
//=   in an object-coordinate basis.                                        =
//=   for inclusion of sub-viewport spec.                                   =
//=   sub-materials inside geometry.                                         =

package vsdk.toolkit.render.raytracing;

import java.util.concurrent.ConcurrentLinkedQueue;
import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.common.statistics.RaytraceStatistics;
import vsdk.toolkit.common.statistics.RenderRayStatistics;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.media.Image;
import vsdk.toolkit.media.NormalMap;
import vsdk.toolkit.media.RGBPixel;
import vsdk.toolkit.media.RGBImageUncompressed;
import vsdk.toolkit.media.ZBuffer;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraSnapshot;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.background.Background;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.RayQueryWorkspace;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethod;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleSceneSnapshot;
import vsdk.toolkit.gui.feedback.ProgressMonitor;
import vsdk.toolkit.render.RenderingElement;
import vsdk.toolkit.render.TraceWorkspace;
import vsdk.toolkit.render.shaders.Shader;
import vsdk.toolkit.render.shaders.ShaderSelector;

/**
This class provides an encaptulation for a rendering algorithm, 
implementing simple recursive raytracing as presented in [WHIT1980].
Includes a normal perturbation for the simulation of wrinkled surfaces,
as described in [BLIN1978b].
This class is appropiate to play a role of "concrete strategy" in
a "Strategy" design pattern.

\todo  Upgrade ArrayList management to Java 1.5 code style (typed templates)
*/
public class SimpleRaytracer extends RenderingElement {
    private static final double TINY = 0.0001;
    private static final int MAX_RECURSION_LEVEL =
        TraceWorkspace.DEFAULT_MAX_RECURSION_LEVEL;
    private static final RasterTileGenerationStrategy TILE_STRATEGY =
        RasterTileGenerationStrategy.SERIAL;
    private static final int TILE_WORKERS_HINT = 1;

    private final ThreadLocal<TraceWorkspace> traceWorkspace =
        ThreadLocal.withInitial(() -> new TraceWorkspace(MAX_RECURSION_LEVEL));

    public SimpleRaytracer()
    {
        // No mutable shared temporaries: keep method-level variables for reentrancy.
    }

    /**
    Rays traced by the `execute` calls of this raytracer since it was
    created or cleared: nearest-hit rays (camera and secondary), shadow rays
    (one per light sample) and the reflected, refracted and transmitted
    rays spawned at the surfaces. The counters live in the trace workspace
    of the calling thread, as the rest of the per-call scratch.
    */
    public RenderRayStatistics getRayStatistics()
    {
        return traceWorkspace.get().rayStatistics;
    }

    public void clearRayStatistics()
    {
        traceWorkspace.get().rayStatistics.clear();
    }

    private static final class SceneObjectRenderData {
        final SimpleMaterial material;
        final Image texture;
        final NormalMap normalMap;
        final int detailMask;

        private SceneObjectRenderData(
            SimpleMaterial material,
            Image texture,
            NormalMap normalMap,
            int detailMask)
        {
            this.material = material;
            this.texture = texture;
            this.normalMap = normalMap;
            this.detailMask = detailMask;
        }
    }

    private static final class SceneRenderCache {
        final SceneObjectRenderData[] objects;

        private SceneRenderCache(
            List<SimpleBody> bodies,
            RenderContext renderContext)
        {
            objects = new SceneObjectRenderData[bodies.size()];
            for ( int i = 0; i < bodies.size(); i++ ) {
                SimpleBody body = bodies.get(i);
                SimpleMaterial material = body.getMaterial();
                Image texture =
                    renderContext.textureEnabled ? body.getTexture() : null;
                NormalMap normalMap =
                    renderContext.bumpMappingEnabled ? body.getNormalMap() : null;
                int detailMask = buildSurfaceDetailMask(
                    material, texture, normalMap, renderContext);
                objects[i] = new SceneObjectRenderData(
                    material,
                    texture,
                    normalMap,
                    detailMask);
            }
        }

        private SceneObjectRenderData objectData(int objectIndex)
        {
            return objects[objectIndex];
        }
    }

    private static boolean hasNonAmbientLights(List<Light> lights)
    {
        for ( Light light : lights ) {
            if ( !light.isAmbient() ) {
                return true;
            }
        }
        return false;
    }

    private static boolean isReflective(SimpleMaterial material)
    {
        return material != null && material.getReflectionCoefficient() > 0;
    }

    private static boolean isTransmissive(SimpleMaterial material)
    {
        return material != null && material.getRefractionCoefficient() > 0;
    }

    private static RenderContext buildRenderContext(
        RendererConfiguration qualitySelection,
        List<Light> lights)
    {
        Shader localShader = ShaderSelector.select(qualitySelection);
        boolean localLightingEnabled =
            qualitySelection.getShadingType() != RendererConfiguration.SHADING_TYPE_NOLIGHT &&
            hasNonAmbientLights(lights);

        return new RenderContext(
            localLightingEnabled,
            qualitySelection.isTextureSet(),
            qualitySelection.isBumpMapSet(),
            localShader);
    }

    private static int buildSurfaceDetailMask(
        SimpleMaterial material,
        Image texture,
        NormalMap normalMap,
        RenderContext renderContext)
    {
        boolean objectReflective = isReflective(material) || isTransmissive(material);
        boolean needsPoint = renderContext.localLightingEnabled || objectReflective;
        boolean needsNormal = needsPoint;
        boolean needsUv =
            (renderContext.textureEnabled && texture != null) ||
            ((renderContext.localLightingEnabled || objectReflective) &&
             normalMap != null);
        boolean needsTangent =
            (renderContext.localLightingEnabled || objectReflective) &&
            normalMap != null;
        int detailMask = RayHit.DETAIL_NONE;

        if ( needsPoint ) {
            detailMask |= RayHit.DETAIL_POINT;
        }
        if ( needsNormal ) {
            detailMask |= RayHit.DETAIL_NORMAL;
        }
        if ( needsUv ) {
            detailMask |= RayHit.DETAIL_UV;
        }
        if ( needsTangent ) {
            detailMask |= RayHit.DETAIL_TANGENT;
        }
        return detailMask;
    }

    private static long[] captureBodyVersions(List<SimpleBody> bodies)
    {
        long[] versions = new long[bodies.size()];
        for ( int i = 0; i < bodies.size(); i++ ) {
            versions[i] = bodies.get(i).getModificationVersion();
        }
        return versions;
    }

    private static void assertSceneUnmodifiedDuringRender(
        long[] expectedBodyVersions,
        List<SimpleBody> bodies)
    {
        if ( expectedBodyVersions.length != bodies.size() ) {
            throw new IllegalStateException(
                "Scene bodies list changed while raytracing. " +
                "Freeze scene edits during SimpleRaytracer.execute.");
        }
        for ( int i = 0; i < bodies.size(); i++ ) {
            if ( bodies.get(i).getModificationVersion() != expectedBodyVersions[i] ) {
                throw new IllegalStateException(
                    "SimpleBody at index " + i +
                    " was modified while raytracing. " +
                    "Freeze scene/body edits during SimpleRaytracer.execute.");
            }
        }
    }

    private static Ray generateRay(CameraSnapshot cameraSnapshot, int x, int y)
    {
        double viewportXSize = cameraSnapshot.getViewportXSize();
        double viewportYSize = cameraSnapshot.getViewportYSize();
        double pixelCenterX = (double)x + 0.5;
        double pixelCenterY = (double)y + 0.5;
        double u = (pixelCenterX - viewportXSize/2.0) / viewportXSize;
        double v =
            ((viewportYSize - pixelCenterY) - viewportYSize/2.0) / viewportYSize;

        if ( cameraSnapshot.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL ) {
            Vector3Dd left = cameraSnapshot.getLeft();
            Vector3Dd up = cameraSnapshot.getUp();
            Vector3Dd front = cameraSnapshot.getFront();
            Vector3Dd eyePosition = cameraSnapshot.getEyePosition();
            double fovFactor = viewportXSize/viewportYSize;
            double duScale =
                (-fovFactor) * (2*u/cameraSnapshot.getOrthogonalZoom());
            double dvScale = 2*v/cameraSnapshot.getOrthogonalZoom();
            Vector3Dd origin = new Vector3Dd(
                eyePosition.x() + left.x()*duScale + up.x()*dvScale,
                eyePosition.y() + left.y()*duScale + up.y()*dvScale,
                eyePosition.z() + left.z()*duScale + up.z()*dvScale);
            return new Ray(origin, front);
        }

        Vector3Dd rightWithScale = cameraSnapshot.getRightWithScale();
        Vector3Dd upWithScale = cameraSnapshot.getUpWithScale();
        Vector3Dd dir = cameraSnapshot.getDir();
        Vector3Dd direction = new Vector3Dd(
            rightWithScale.x()*u + upWithScale.x()*v + dir.x(),
            rightWithScale.y()*u + upWithScale.y()*v + dir.y(),
            rightWithScale.z()*u + upWithScale.z()*v + dir.z());

        return new Ray(cameraSnapshot.getEyePosition(), direction);
    }

    private void prepareSurfaceHit(
        SimpleBody nearestObject,
        SceneObjectRenderData objectData,
        Ray hitRay,
        RayHit firstHit,
        RayHit outHit)
    {
        int detailMask = objectData.detailMask;

        outHit.reset(detailMask);
        outHit.setRay(hitRay);
        // The primitive of the first-hit query, so the geometry need not
        // search it again
        outHit.setMeshIndex(firstHit.getMeshIndex());
        outHit.setTriangleIndex(firstHit.getTriangleIndex());
        if ( detailMask != RayHit.DETAIL_NONE ) {
            nearestObject.doExtraInformation(hitRay, hitRay.getT(), outHit);
            outHit.setRay(hitRay);
        }

        if ( !outHit.needsTextureCoordinates() ) {
            outHit.texture = null;
        }
        else if ( outHit.texture == null ) {
            outHit.texture = objectData.texture;
        }

        if ( !outHit.needsTextureCoordinates() ||
             !outHit.needsNormal() ||
             !outHit.needsTangent() ) {
            outHit.normalMap = null;
        }
        else if ( outHit.normalMap == null ) {
            outHit.normalMap = objectData.normalMap;
        }
    }

    private static SimpleMaterial resolveMaterial(
        RayHit hit,
        SceneObjectRenderData objectData)
    {
        if ( hit.material != null ) {
            return hit.material;
        }
        return objectData.material;
    }

    /*
    @param info.p the point of intersection
    @param info.n unit-length surface normal
    @param viewVector unit-length vector towards the ray's origin

    Note: The info datastructure must contain point and normal in world
    coordinates.

    Warning: This method includes the use of the ray transformation technique
    that permits the representation of geometries centered in its origin,
    and its combination with geometric transformations. (This must be taken
    into account in the reflection and refraction calculations)

    \todo  Check the inconsistent use of tangent vector in bump mapping
    calculation... it is non sense to always be <0, 1, 0>.
    */
    private ColorRgb evaluateIlluminationModel(
        RayHit info,
        double viewX,
        double viewY,
        double viewZ,
        List<Light> lights,
        List<SimpleBody> objects,
        SceneRenderCache sceneRenderCache,
        Background background,
        SimpleMaterial material,
        RenderContext renderContext,
        int recursions,
        int recursionLevel,
        TraceWorkspace workspace)
    {
        Shader.LocalShadingResult localShading = renderContext.localShader.shadeLocal(
            info,
            viewX,
            viewY,
            viewZ,
            lights,
            objects,
            material,
            workspace);
        Vector3Dd surfaceNormal = localShading.normal();
        ColorRgb localColor = localShading.color();
        double outR = localColor.r();
        double outG = localColor.g();
        double outB = localColor.b();
        double surfaceNormalX = surfaceNormal.x();
        double surfaceNormalY = surfaceNormal.y();
        double surfaceNormalZ = surfaceNormal.z();

        // Compute illumination due to reflection
        double kr = material.getReflectionCoefficient();
        if ( kr > 0 && recursions > 0 ) {
            double t =
                viewX*surfaceNormalX +
                viewY*surfaceNormalY +
                viewZ*surfaceNormalZ;
            if ( t > 0 ) {
                double twoT = 2*t;
                double reflectX = twoT*surfaceNormalX - viewX;
                double reflectY = twoT*surfaceNormalY - viewY;
                double reflectZ = twoT*surfaceNormalZ - viewZ;
                Vector3Dd reflect = new Vector3Dd(reflectX, reflectY, reflectZ);
                Vector3Dd poffset = new Vector3Dd(
                    info.point.x() + VSDK.EPSILON*reflectX,
                    info.point.y() + VSDK.EPSILON*reflectY,
                    info.point.z() + VSDK.EPSILON*reflectZ);
                workspace.rayQuery.getStatistics().recordReflectionRay();
                Ray reflected_ray = new Ray(poffset, reflect);
                workspace.rayStatistics.recordReflectedRay();

                //delete reflect;
                //delete poffset;

                ColorRgb rcolor = shadeSecondaryRay(
                    reflected_ray,
                    lights,
                    objects,
                    sceneRenderCache,
                    background,
                    renderContext,
                    recursions,
                    recursionLevel,
                    workspace);
                outR += rcolor.r() * kr;
                outG += rcolor.g() * kr;
                outB += rcolor.b() * kr;
            }
        }

        double kt = material.getRefractionCoefficient();
        if ( kt > 0 && recursions > 0 ) {
            ColorRgb tcolor = shadeTransmission(
                info,
                viewX,
                viewY,
                viewZ,
                surfaceNormal,
                lights,
                objects,
                sceneRenderCache,
                background,
                material,
                renderContext,
                recursions,
                recursionLevel,
                workspace);
            outR += tcolor.r() * kt;
            outG += tcolor.g() * kt;
            outB += tcolor.b() * kt;
        }

        // Clamp outColor to MAX 1.0 intensity.
        return new ColorRgb(
            (outR > 1) ? 1 : outR,
            (outG > 1) ? 1 : outG,
            (outB > 1) ? 1 : outB);
    }

    private ColorRgb shadeSecondaryRay(
        Ray ray,
        List<Light> lights,
        List<SimpleBody> objects,
        SceneRenderCache sceneRenderCache,
        Background background,
        RenderContext renderContext,
        int recursions,
        int recursionLevel,
        TraceWorkspace workspace)
    {
        RayHit secondaryHit = workspace.reflectionHits[recursionLevel];
        int nearestObjectIndex = selectNearestThingInRayDirection(
            ray, objects, secondaryHit, workspace.traversalCandidateHit,
            workspace.rayQuery, workspace.rayStatistics);
        if ( nearestObjectIndex < 0 ) {
            return background.colorInDireccion(ray.getDirection());
        }
        SimpleBody nearestObject = objects.get(nearestObjectIndex);
        SceneObjectRenderData objectData =
            sceneRenderCache.objectData(nearestObjectIndex);
        RayHit subInfo = workspace.shadingHits[recursionLevel + 1];
        Ray hitRay = ray.withT(secondaryHit.getHitDistance());
        prepareSurfaceHit(nearestObject, objectData, hitRay, secondaryHit, subInfo);
        return evaluateIlluminationModel(
            subInfo,
            -ray.getDirection().x(),
            -ray.getDirection().y(),
            -ray.getDirection().z(),
            lights,
            objects,
            sceneRenderCache,
            background,
            resolveMaterial(subInfo, objectData),
            renderContext,
            recursions - 1,
            recursionLevel + 1,
            workspace);
    }

    /**
    Transmitted branch of the illumination model [WHIT1980]: the direction comes
    from Snell's law, n1 sin(i) = n2 sin(t), with n1 the index of the medium the
    ray travels in and n2 that of the medium past the surface. A ray arriving on
    the side opposite to the surface normal leaves the solid, so n2 is the index
    of the enclosing medium (`TraceWorkspace.mediumIndices`). Without a real
    solution the light is totally reflected inside the current medium.
    */
    private ColorRgb shadeTransmission(
        RayHit info,
        double viewX,
        double viewY,
        double viewZ,
        Vector3Dd surfaceNormal,
        List<Light> lights,
        List<SimpleBody> objects,
        SceneRenderCache sceneRenderCache,
        Background background,
        SimpleMaterial material,
        RenderContext renderContext,
        int recursions,
        int recursionLevel,
        TraceWorkspace workspace)
    {
        ArrayList<Double> media = workspace.mediumIndices;
        double nx = surfaceNormal.x(), ny = surfaceNormal.y(), nz = surfaceNormal.z();
        double length = Math.sqrt(nx*nx + ny*ny + nz*nz);
        double vlength = Math.sqrt(viewX*viewX + viewY*viewY + viewZ*viewZ);
        if ( length <= 0 || vlength <= 0 ) {
            return new ColorRgb(0, 0, 0);
        }
        nx /= length; ny /= length; nz /= length;
        double vx = viewX/vlength, vy = viewY/vlength, vz = viewZ/vlength;
        double cosI = vx*nx + vy*ny + vz*nz;
        boolean entering = cosI > 0;
        if ( !entering ) { nx = -nx; ny = -ny; nz = -nz; cosI = -cosI; }

        double currentIndex = media.size() > 0 ? media.get(media.size() - 1) : 1.0;
        double materialIndex = material.getIndexOfRefraction();
        double n1, n2;
        if ( entering ) { n1 = currentIndex; n2 = materialIndex; }
        else { n1 = materialIndex; n2 = media.size() > 1 ? media.get(media.size() - 2) : 1.0; }
        Vector3Dd towardViewer = new Vector3Dd(vx, vy, vz);
        Vector3Dd normal = new Vector3Dd(nx, ny, nz);
        Vector3Dd[] direction = {new Vector3Dd()};
        boolean totalInternalReflection =
            !SnellRefraction.refract(towardViewer, normal, n1 / n2, direction);
        if ( totalInternalReflection ) {
            direction[0] = SnellRefraction.reflect(towardViewer, normal);
            workspace.rayStatistics.recordReflectedRay();
        } else if ( n1 != n2 ) {
            workspace.rayStatistics.recordRefractedRay();
        } else {
            workspace.rayStatistics.recordTransmittedRay();
        }
        double dx = direction[0].x(), dy = direction[0].y(), dz = direction[0].z();
        Vector3Dd origin = new Vector3Dd(
            info.point.x() + VSDK.EPSILON*dx,
            info.point.y() + VSDK.EPSILON*dy,
            info.point.z() + VSDK.EPSILON*dz);
        Ray transmittedRay = new Ray(origin, new Vector3Dd(dx, dy, dz));

        // The medium stack follows the ray: entering pushes the solid's index,
        // leaving pops it; both are undone once the branch is traced.
        double removedIndex = 0;
        boolean pushed = false, popped = false;
        if ( !totalInternalReflection ) {
            if ( entering ) { media.add(materialIndex); pushed = true; }
            else if ( media.size() > 0 ) {
                removedIndex = media.get(media.size() - 1);
                media.remove(media.size() - 1);
                popped = true;
            }
        }
        ColorRgb color = shadeSecondaryRay(
            transmittedRay,
            lights,
            objects,
            sceneRenderCache,
            background,
            renderContext,
            recursions,
            recursionLevel,
            workspace);
        if ( pushed ) media.remove(media.size() - 1);
        if ( popped ) media.add(removedIndex);
        return color;
    }

    /**
    This method intersect the `inOut_Ray` with all of the geometries contained
    in `inSimpleBodiesArray`. If none of the geometries is intersected
    `-1` is returned, otherwise the nearest object index is returned.

    Warning: This method includes the use of the ray transformation technique
    that permits the representation of geometries centered in its origin,
    and its combination with geometric transformations.
    */
    private int 
    selectNearestThingInRayDirection(
        Ray inRay,
        List<SimpleBody> inSimpleBodiesArray,
        RayHit outHit,
        RayHit candidateHit,
        RayQueryWorkspace rayQuery,
        RenderRayStatistics rayStatistics)
    {
        int i;
        int nearestObjectIndex;
        double nearestDistance;
        int nearestMesh = -1;
        int nearestTriangle = -1;

        nearestDistance = Double.MAX_VALUE;
        nearestObjectIndex = -1;
        candidateHit.setStoreRay(false);
        rayStatistics.recordRay();
        rayQuery.getStatistics().recordSceneTraversal();
        for ( i = 0; i < inSimpleBodiesArray.size(); i++ ) {
            SimpleBody gi = inSimpleBodiesArray.get(i);
            candidateHit.resetForDistanceOnly();
            rayQuery.getStatistics().recordObjectIntersectionTest();
            if ( gi.doIntersectionFirstHit(inRay, candidateHit, rayQuery) ) {
                double hitDistance = candidateHit.getHitDistance();
                if ( hitDistance < nearestDistance && hitDistance > VSDK.EPSILON ) {
                    nearestDistance = hitDistance;
                    nearestObjectIndex = i;
                    nearestMesh = candidateHit.getMeshIndex();
                    nearestTriangle = candidateHit.getTriangleIndex();
                }
            }
        }
        if ( nearestObjectIndex >= 0 && outHit != null ) {
            outHit.resetForDistanceOnly();
            outHit.setHitDistance(nearestDistance);
            outHit.setMeshIndex(nearestMesh);
            outHit.setTriangleIndex(nearestTriangle);
        }
        return nearestObjectIndex;
    }

    /**
    Warning: This method includes the use of the ray transformation technique
    that permits the representation of geometries centered in its origin,
    and its combination with geometric transformations.

    Note that this method can return null, that means a transparent pixel
    should be used.
    */
    private ColorRgb followRayPath(Ray inRay,
                               List<SimpleBody> inSimpleBodiesArray,
                               List<Light> inLightsArray,
                               Background in_background,
                               RenderContext renderContext,
                               SceneRenderCache sceneRenderCache,
                               TraceWorkspace workspace)
    {
        RayHit hitInfo = workspace.nearestHit;

        int nearestObjectIndex =
            selectNearestThingInRayDirection(
                inRay,
                inSimpleBodiesArray,
                hitInfo,
                workspace.traversalCandidateHit,
                workspace.rayQuery,
                workspace.rayStatistics);
        if ( nearestObjectIndex >= 0 ) {
            //------------------------------------------------------------
            SimpleBody nearestObject =
                inSimpleBodiesArray.get(nearestObjectIndex);
            SceneObjectRenderData objectData =
                sceneRenderCache.objectData(nearestObjectIndex);
            Ray primaryHitRay = inRay.withT(hitInfo.getHitDistance());
            RayHit shadingInfo = workspace.shadingHits[0];
            prepareSurfaceHit(
                nearestObject,
                objectData,
                primaryHitRay,
                hitInfo,
                shadingInfo);

            return evaluateIlluminationModel(
                shadingInfo,
                -inRay.getDirection().x(),
                -inRay.getDirection().y(),
                -inRay.getDirection().z(),
                inLightsArray,
                inSimpleBodiesArray,
                sceneRenderCache,
                in_background,
                resolveMaterial(shadingInfo, objectData),
                renderContext,
                MAX_RECURSION_LEVEL,
                0,
                workspace);
          }
          else {
            // No hit: the primary distance is read to export depth buffers
            hitInfo.setHitDistance(Double.POSITIVE_INFINITY);
            return in_background.colorInDireccion(inRay.getDirection());
        }
    }

    /**
    Builds (single threaded) the ray acceleration structures of the triangle
    meshes of the bodies for `RendererConfiguration.getMeshAccelerationMethod`
    (null configuration: the default method). `execute` calls it; a
    caller tracing from several threads calls it before starting them, so
    the calls from the threads find everything built and only read.
    @param bodies bodies whose meshes are prepared
    @param qualitySelection quality settings, or null
    */
    public static void prepareAccelerationStructures(List<SimpleBody> bodies,
        RendererConfiguration qualitySelection)
    {
        final TriangleMeshAccelerationMethod method = qualitySelection != null ?
            qualitySelection.getMeshAccelerationMethod() :
            new RendererConfiguration().getMeshAccelerationMethod();
        for ( int i = 0; i < bodies.size(); i++ ) {
            Geometry geometry = bodies.get(i).getGeometry();
            if ( geometry instanceof TriangleMesh mesh ) {
                mesh.prepareAccelerationStructure(method);
                continue;
            }
            if ( geometry instanceof TriangleMeshGroup group ) {
                group.prepareAccelerationStructures(method);
            }
        }
    }

    public void execute(RGBImageUncompressed inoutViewport,
                        RendererConfiguration inQualitySelection,
                        SimpleSceneSnapshot sceneSnapshot,
                        ProgressMonitor report)
    {
        execute(inoutViewport, inQualitySelection,
                sceneSnapshot, report, null, 0, 0,
                inoutViewport.getXSize(), inoutViewport.getYSize());
    }

    public void execute(RGBImageUncompressed inoutViewport,
                        RendererConfiguration inQualitySelection,
                        SimpleSceneSnapshot sceneSnapshot,
                        ProgressMonitor report,
                        ZBuffer depthmap)
    {
        execute(inoutViewport, inQualitySelection, sceneSnapshot,
                report, depthmap, 0, 0,
                inoutViewport.getXSize(), inoutViewport.getYSize());
    }

    public void execute(RGBImageUncompressed inoutViewport,
                        RendererConfiguration inQualitySelection,
                        SimpleSceneSnapshot sceneSnapshot,
                        ProgressMonitor liveReport,
                        ZBuffer outDepthmap,
                        int limx1, int limy1,
                        int limx2, int limy2)
    {
        execute(inoutViewport, inQualitySelection, sceneSnapshot, liveReport,
                outDepthmap, DepthBufferMode.RAY_DISTANCE,
                limx1, limy1, limx2, limy2);
    }

    /**
    Raytraces a rectangular area of the image, optionally exporting a depth
    buffer of the primary rays.
    @param inoutViewport image to fill; its size gives the resolution
    @param inQualitySelection quality settings
    @param sceneSnapshot scene to render, seen from its camera snapshot
    @param liveReport progress monitor, or null
    @param outDepthmap depth buffer of the same size as the image, or null
    @param depthMode kind of values written in `outDepthmap` (see
    `DepthBufferMode`); `NONE` leaves it untouched
    @param limx1 first column of the area
    @param limy1 first row of the area
    @param limx2 column after the last one of the area
    @param limy2 row after the last one of the area
    */
    public void execute(RGBImageUncompressed inoutViewport,
                        RendererConfiguration inQualitySelection,
                        SimpleSceneSnapshot sceneSnapshot,
                        ProgressMonitor liveReport,
                        ZBuffer outDepthmap,
                        DepthBufferMode depthMode,
                        int limx1, int limy1,
                        int limx2, int limy2)
    {
        DepthBufferEncoder depthEncoder = null;

        if ( outDepthmap != null && depthMode != null &&
             depthMode != DepthBufferMode.NONE ) {
            depthEncoder = new DepthBufferEncoder(depthMode,
                sceneSnapshot.getCameraSnapshot());
        }
        execute(inoutViewport, inQualitySelection, sceneSnapshot, liveReport,
                outDepthmap, depthEncoder, limx1, limy1, limx2, limy2);
    }

    /**
    Raytraces a rectangular area of the image, exporting the depth buffer of
    the primary rays with the given encoder (with its own depth range).
    @param inoutViewport image to fill; its size gives the resolution
    @param inQualitySelection quality settings
    @param sceneSnapshot scene to render, seen from its camera snapshot
    @param liveReport progress monitor, or null
    @param outDepthmap depth buffer of the same size as the image, or null
    @param depthEncoder converts the primary ray distances in depth values,
    or null to not export depth
    @param limx1 first column of the area
    @param limy1 first row of the area
    @param limx2 column after the last one of the area
    @param limy2 row after the last one of the area
    */
    public void execute(RGBImageUncompressed inoutViewport,
                        RendererConfiguration inQualitySelection,
                        SimpleSceneSnapshot sceneSnapshot,
                        ProgressMonitor liveReport,
                        ZBuffer outDepthmap,
                        DepthBufferEncoder depthEncoder,
                        int limx1, int limy1,
                        int limx2, int limy2)
    {
        execute(inoutViewport, inQualitySelection,
                sceneSnapshot.getSimpleBodies(),
                sceneSnapshot.getLights(),
                sceneSnapshot.getBackground(),
                sceneSnapshot.getCameraSnapshot(),
                liveReport,
                depthEncoder != null ? outDepthmap : null,
                depthEncoder,
                limx1, limy1,
                limx2, limy2);
    }

    /**
    Macroalgoritmo de control para raytracing. Este m&eacute;todo recibe
    el modelo de una escena 3D previamente construida en memoria y una
    imagen, y modifica la imagen de tal forma que contiene una visualizacion
    de la escena, result de aplicar la t&eacute;cnica de raytracing.

    PARAMETERS
    - `inout_viewport`: imagen RGB en donde el algoritmo calcular&aacute; su
       result.
    - `inSimpleBodiesArray`: arreglo din&aacute;mico de SimpleBodys que constituyen los
       objetos visibles de la escena.
    - `inLightsArray`: arreglo din&aacute;mico de Light'es (luces puntuales)
    - `in_background`: especificaci&oacute;n de un color de fondo para la escena
      (i.e. el color que se ve si no se ve ning&uacute;n objeto!)
    - `cameraSnapshot`: especificaci&oacute;n de la transformaci&oacute;n de
      proyecci&oacute;n 3D a 2D que se lleva a cabo en el proceso de 
      visualizaci&oacute;n.
    - `depthmap`: can be null or a reference to a ZBuffer. If it is null,
      nothing is done with this parameter. If it is not null, the associated
      ZBuffer is filled with the depth of the primary ray of each pixel,
      encoded by `depthEncoder` (see `DepthBufferMode`): native world space
      distances from ray intersections (infinite where nothing is hit), or
      values normalized as OpenGL's depth buffer, ready to be combined
      with it.
    - `liveReport` can be null. In that case no report is updated.


    PRE:
    - Todas las referencias estan creadas, asi sea que apunten a estructuras
      vac&iacute;as.
    - La imagen `inout_viewport` esta creada, y es de el tama&ntilde;o que
      el usuario desea para su visualizaci&oacute;n.
    - In the case the ZBuffer depthmap is not null, the ZBuffer must be
      initialized to the same size of the image inoutViewport.

    POST:
    - `inout_viewport` contiene una representaci&oacute;n visual de la
       escena 3D (`inSimpleBodiesArray`, `inLightsArray`, `in_background`), tal que corresponde a
       una proyecci&oacute;n 3D a 2D controlada por la c&aacute;mara
       virtual congelada en `cameraSnapshot`.

    NOTA: Este algoritmo se inici&oacute; como una modificaci&oacute;n del 
          raytracer del curso 6.837 (computaci&oacute;n gr&aacute;fica) de MIT,
          original de Leonard McMillan y Tomas Lozano Perez, pero puede 
          considerarse que es una re-escritura y re-estructuraci&oacute;n 
          completa de Oscar Chavarro.
    */
    private void execute(RGBImageUncompressed inoutViewport,
                         RendererConfiguration inQualitySelection,
                         List<SimpleBody> inSimpleBodiesArray,
                         List<Light> inLightsArray,
                         Background inBackground,
                         CameraSnapshot cameraSnapshot,
                         ProgressMonitor liveReport,
                         ZBuffer outDepthmap,
                         DepthBufferEncoder depthEncoder,
                         int limx1, int limy1,
                         int limx2, int limy2)
    {
        int x, y;
        Ray rayo;
        ColorRgb color;
        RGBPixel outputPixel = new RGBPixel();
        prepareAccelerationStructures(inSimpleBodiesArray, inQualitySelection);
        RenderContext renderContext =
            buildRenderContext(inQualitySelection, inLightsArray);
        SceneRenderCache sceneRenderCache =
            new SceneRenderCache(inSimpleBodiesArray, renderContext);
        TraceWorkspace workspace = traceWorkspace.get();
        long[] initialBodyVersions = captureBodyVersions(inSimpleBodiesArray);
        RasterTileGenerator tileGenerator = new RasterTileGenerator(
            TILE_STRATEGY,
            inoutViewport,
            limx1, limy1,
            limx2 - limx1, limy2 - limy1,
            TILE_WORKERS_HINT);
        ConcurrentLinkedQueue<RasterTileArea> pendingTiles =
            new ConcurrentLinkedQueue<RasterTileArea>(tileGenerator.getTiles());
        RasterTileArea tile;

        if ( liveReport != null ) {
            liveReport.begin();
        }
        while ( (tile = pendingTiles.poll()) != null ) {
            Image tileImage = tile.getImage();
            int tileX0 = tile.getStartX();
            int tileY0 = tile.getStartY();
            int tileX1 = tileX0 + tile.getWidth();
            int tileY1 = tileY0 + tile.getHeight();

            for ( y = tileY0; y < tileY1; y++ ) {
                assertSceneUnmodifiedDuringRender(
                    initialBodyVersions,
                    inSimpleBodiesArray);
                if ( liveReport != null ) {
                    liveReport.update(0, inoutViewport.getYSize(), y);
                }
                for ( x = tileX0; x < tileX1; x++ ) {
                    //- Trazado individual de un rayo --------------------------
                    workspace.rayQuery.getStatistics().recordPrimaryRay();
                    rayo = generateRay(cameraSnapshot, x, y);
                    color = followRayPath(rayo, inSimpleBodiesArray,
                                          inLightsArray, inBackground,
                                          renderContext, sceneRenderCache, workspace);
                    if ( outDepthmap != null ) {
                        outDepthmap.setZ(x, y, depthEncoder.encode(
                            rayo.getOrigin(), rayo.getDirection(),
                            workspace.nearestHit.getHitDistance()));
                    }
                    //- Exporto el result de color del pixel ----------------
                    outputPixel.r = (byte)(255 * color.r());
                    outputPixel.g = (byte)(255 * color.g());
                    outputPixel.b = (byte)(255 * color.b());
                    tileImage.putPixelRgb(x, y, outputPixel);
                }
            }
        }
        //delete color;
        //delete ray;
        // The counts of this thread reach the totals once per call
        RaytraceStatistics.merge(workspace.rayQuery.getStatistics());

        if ( liveReport != null ) {
            liveReport.end();
        }
    }

}
