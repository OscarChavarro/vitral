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

import vsdk.toolkit.mathCore.statistics.RaytraceStatistics;
import vsdk.toolkit.mathCore.statistics.RenderRayStatistics;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.ZBuffer;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.background.Background;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethod;
import vsdk.toolkit.environment.scene.PreparedSimpleScene;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleSceneSnapshot;
import vsdk.toolkit.environment.scene.SurfaceAppearance;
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
        return traceWorkspace.get().getRayStatistics();
    }

    public void clearRayStatistics()
    {
        traceWorkspace.get().getRayStatistics().clear();
    }

    /** What the rays of one `execute` call read; the scene is borrowed */
    private static final class RenderPass {
        /// BORROW: tables of the snapshot or of the `execute` call; valid during the pass.
        private final PreparedSimpleScene sceneRef;
        /// BORROW: of the scene snapshot; valid during the pass.
        private final List<Light> lightsRef;
        /// BORROW: of the scene snapshot; valid during the pass.
        private final Background backgroundRef;
        private final RenderContext context;
        private final int[] detailMasks; // Surface data each body needs

        /// BORROW: `sceneRef`: kept in attribute `sceneRef` (see its owner).
        /// BORROW: `lightsRef`: kept in attribute `lightsRef` (see its owner).
        /// BORROW: `backgroundRef`: kept in attribute `backgroundRef` (see its owner).
        private RenderPass(
            PreparedSimpleScene sceneRef,
            List<Light> lightsRef,
            Background backgroundRef,
            RenderContext context)
        {
            this.sceneRef = sceneRef;
            this.lightsRef = lightsRef;
            this.backgroundRef = backgroundRef;
            this.context = context;
            detailMasks = new int[sceneRef.getNumberOfBodies()];
            for ( int i = 0; i < sceneRef.getNumberOfBodies(); i++ ) {
                detailMasks[i] = buildSurfaceDetailMask(sceneRef.getBodyAppearance(i), context);
            }
        }

        /// BORROW (return): attribute `sceneRef`.
        PreparedSimpleScene getScene()
        {
            return sceneRef;
        }

        List<Light> getLights()
        {
            return lightsRef;
        }

        /// BORROW (return): attribute `backgroundRef`.
        Background getBackground()
        {
            return backgroundRef;
        }

        RenderContext getContext()
        {
            return context;
        }

        int[] getDetailMasks()
        {
            return detailMasks;
        }
    }

    private static boolean hasNonAmbientLights(List<Light> lights)
    {
        /// BORROW: element of `lights`; valid in this loop.
        for ( Light lightRef : lights ) {
            if ( !lightRef.isAmbient() ) {
                return true;
            }
        }
        return false;
    }

    /// BORROW: `materialRef`: valid during the call.
    private static boolean isReflective(SimpleMaterial materialRef)
    {
        return materialRef != null && materialRef.getReflectionCoefficient() > 0;
    }

    /// BORROW: `materialRef`: valid during the call.
    private static boolean isTransmissive(SimpleMaterial materialRef)
    {
        return materialRef != null && materialRef.getRefractionCoefficient() > 0;
    }

    /// BORROW: `qualitySelectionRef`: valid during the call.
    private static RenderContext buildRenderContext(
        RendererConfiguration qualitySelectionRef,
        List<Light> lights)
    {
        /// OWN: handed to `localShader`.
        Shader localShader = ShaderSelector.select(qualitySelectionRef);
        boolean localLightingEnabled =
            qualitySelectionRef.getShadingType() != RendererConfiguration.SHADING_TYPE_NOLIGHT &&
            hasNonAmbientLights(lights);

        return new RenderContext(
            localLightingEnabled,
            qualitySelectionRef.isTextureSet(),
            qualitySelectionRef.isBumpMapSet(),
            localShader);
    }

    private static int buildSurfaceDetailMask(
        SurfaceAppearance appearance,
        RenderContext renderContext)
    {
        final boolean needsPoint = renderContext.isLocalLightingEnabled() ||
            isReflective(appearance.getMaterial()) || isTransmissive(appearance.getMaterial());
        final boolean needsTangent =
            needsPoint && renderContext.isBumpMappingEnabled() && appearance.getNormalMap() != null;
        final boolean needsUv =
            needsTangent || (renderContext.isTextureEnabled() && appearance.getTexture() != null);
        int detailMask = RayHit.DETAIL_NONE;

        if ( needsPoint ) {
            detailMask |= RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL;
        }
        if ( needsUv ) {
            detailMask |= RayHit.DETAIL_UV;
        }
        if ( needsTangent ) {
            detailMask |= RayHit.DETAIL_TANGENT;
        }
        return detailMask;
    }

    private static void assertSceneUnmodifiedDuringRender(
        PreparedSimpleScene scene,
        List<SimpleBody> bodies)
    {
        if ( !scene.isUpToDate(bodies) ) {
            throw new IllegalStateException(
                "Scene bodies modified while raytracing. " +
                "Freeze scene/body edits during SimpleRaytracer.execute.");
        }
    }

    /*
    @param infoRef.p the point of intersection
    @param infoRef.n unit-length surface normal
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
    /// BORROW: `infoRef`: kept in attribute `hitRef` (see its owner).
    /// BORROW: `workspaceRef`: valid during the call.
    private ColorRgb evaluateIlluminationModel(
        RayHit infoRef,
        double viewX,
        double viewY,
        double viewZ,
        SurfaceAppearance surface,
        RenderPass pass,
        int recursions,
        int recursionLevel,
        TraceWorkspace workspaceRef)
    {
        /// BORROW: result of `SurfaceAppearance.getMaterial`; valid in this method.
        final SimpleMaterial materialRef = surface.getMaterial();
        Shader.LocalShadingResult localShading = pass.getContext().getLocalShader().shadeLocal(
            infoRef,
            viewX,
            viewY,
            viewZ,
            pass.getLights(),
            pass.getScene(),
            surface,
            workspaceRef);
        Vector3Dd surfaceNormal = localShading.normal();
        ColorRgb localColor = localShading.color();
        double outR = localColor.r();
        double outG = localColor.g();
        double outB = localColor.b();
        double surfaceNormalX = surfaceNormal.x();
        double surfaceNormalY = surfaceNormal.y();
        double surfaceNormalZ = surfaceNormal.z();

        // Compute illumination due to reflection
        double kr = materialRef.getReflectionCoefficient();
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
                    infoRef.getPoint().x() + VSDK.EPSILON*reflectX,
                    infoRef.getPoint().y() + VSDK.EPSILON*reflectY,
                    infoRef.getPoint().z() + VSDK.EPSILON*reflectZ);
                workspaceRef.getRayQuery().getStatistics().recordReflectionRay();
                Ray reflected_ray = new Ray(poffset, reflect);
                workspaceRef.getRayStatistics().recordReflectedRay();

                //delete reflect;
                //delete poffset;

                ColorRgb rcolor = shadeSecondaryRay(
                    reflected_ray,
                    pass,
                    recursions,
                    recursionLevel,
                    workspaceRef);
                outR += rcolor.r() * kr;
                outG += rcolor.g() * kr;
                outB += rcolor.b() * kr;
            }
        }

        double kt = materialRef.getRefractionCoefficient();
        if ( kt > 0 && recursions > 0 ) {
            ColorRgb tcolor = shadeTransmission(
                infoRef,
                viewX,
                viewY,
                viewZ,
                surfaceNormal,
                materialRef,
                pass,
                recursions,
                recursionLevel,
                workspaceRef);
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

    /// BORROW: `workspaceRef`: valid during the call.
    private ColorRgb shadeHit(
        Ray ray,
        RayHit firstHit,
        RenderPass pass,
        int recursions,
        int recursionLevel,
        TraceWorkspace workspaceRef)
    {
        /// BORROW: `get`; valid in this method.
        RayHit infoRef = workspaceRef.getShadingHits()[recursionLevel];
        pass.getScene().resolveSurface(ray.withT(firstHit.getHitDistance()), firstHit,
            pass.getDetailMasks()[firstHit.getInstanceIndex()], infoRef);
        // The maps are only read with the surface data they need
        final SurfaceAppearance appearance = pass.getScene().getAppearance(infoRef.getMaterialIndex());
        final boolean hasUv = infoRef.needsTextureCoordinates();
        final SurfaceAppearance surface = new SurfaceAppearance(
            appearance.getMaterial(),
            hasUv ? appearance.getTexture() : null,
            hasUv && infoRef.needsNormal() && infoRef.needsTangent() ? appearance.getNormalMap() : null);
        return evaluateIlluminationModel(
            infoRef,
            -ray.getDirection().x(),
            -ray.getDirection().y(),
            -ray.getDirection().z(),
            surface,
            pass,
            recursions,
            recursionLevel,
            workspaceRef);
    }

    /// BORROW: `workspaceRef`: valid during the call.
    private ColorRgb shadeSecondaryRay(
        Ray ray,
        RenderPass pass,
        int recursions,
        int recursionLevel,
        TraceWorkspace workspaceRef)
    {
        /// BORROW: `get`; valid in this method.
        RayHit secondaryHitRef = workspaceRef.getReflectionHits()[recursionLevel];
        if ( !findNearestHit(ray, pass, secondaryHitRef, workspaceRef) ) {
            return pass.getBackground().colorInDireccion(ray.getDirection());
        }
        return shadeHit(ray, secondaryHitRef, pass, recursions - 1, recursionLevel + 1, workspaceRef);
    }

    /**
    Transmitted branch of the illumination model [WHIT1980]: the direction comes
    from Snell's law, n1 sin(i) = n2 sin(t), with n1 the index of the medium the
    ray travels in and n2 that of the medium past the surface. A ray arriving on
    the side opposite to the surface normal leaves the solid, so n2 is the index
    of the enclosing medium (`TraceWorkspace.mediumIndices`). Without a real
    solution the light is totally reflected inside the current medium.
    */
    /// BORROW: `infoRef`, `materialRef`, `workspaceRef`: valid during the call.
    private ColorRgb shadeTransmission(
        RayHit infoRef,
        double viewX,
        double viewY,
        double viewZ,
        Vector3Dd surfaceNormal,
        SimpleMaterial materialRef,
        RenderPass pass,
        int recursions,
        int recursionLevel,
        TraceWorkspace workspaceRef)
    {
        ArrayList<Double> media = workspaceRef.getMediumIndices();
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
        double materialIndex = materialRef.getIndexOfRefraction();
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
            workspaceRef.getRayStatistics().recordReflectedRay();
        } else if ( n1 != n2 ) {
            workspaceRef.getRayStatistics().recordRefractedRay();
        } else {
            workspaceRef.getRayStatistics().recordTransmittedRay();
        }
        double dx = direction[0].x(), dy = direction[0].y(), dz = direction[0].z();
        Vector3Dd origin = new Vector3Dd(
            infoRef.getPoint().x() + VSDK.EPSILON*dx,
            infoRef.getPoint().y() + VSDK.EPSILON*dy,
            infoRef.getPoint().z() + VSDK.EPSILON*dz);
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
            pass,
            recursions,
            recursionLevel,
            workspaceRef);
        if ( pushed ) media.remove(media.size() - 1);
        if ( popped ) media.add(removedIndex);
        return color;
    }

    /**
    @param outHitRef receives the distance and the body of the nearest hit
    @return true if the ray hits a body
    */
    /// BORROW: `outHitRef`, `workspaceRef`: valid during the call.
    private boolean findNearestHit(
        Ray ray,
        RenderPass pass,
        RayHit outHitRef,
        TraceWorkspace workspaceRef)
    {
        workspaceRef.getRayStatistics().recordRay();
        return pass.getScene().closestHit(ray, VSDK.EPSILON, outHitRef,
            workspaceRef.getTraversalCandidateHit(), workspaceRef.getRayQuery());
    }

    /**
    Warning: This method includes the use of the ray transformation technique
    that permits the representation of geometries centered in its origin,
    and its combination with geometric transformations.
    */
    /// BORROW: `workspaceRef`: valid during the call.
    private ColorRgb followRayPath(
        Ray ray,
        RenderPass pass,
        TraceWorkspace workspaceRef)
    {
        /// BORROW: result of `TraceWorkspace.getNearestHit`; valid in this method.
        RayHit hitInfoRef = workspaceRef.getNearestHit();
        if ( findNearestHit(ray, pass, hitInfoRef, workspaceRef) ) {
            return shadeHit(ray, hitInfoRef, pass, MAX_RECURSION_LEVEL, 0, workspaceRef);
        }
        // No hit: the primary distance is read to export depth buffers
        hitInfoRef.setHitDistance(Double.POSITIVE_INFINITY);
        return pass.getBackground().colorInDireccion(ray.getDirection());
    }

    /**
    Builds (single threaded) the ray acceleration structures of the triangle
    meshes of the bodies for `RendererConfiguration.getMeshAccelerationMethod`
    (null configuration: the default method). `execute` calls it; a
    caller tracing from several threads calls it before starting them, so
    the calls from the threads find everything built and only read.
    @param bodies bodies whose meshes are prepared
    @param qualitySelectionRef quality settings, or null
    */
    /// BORROW: `qualitySelectionRef`: valid during the call.
    public static void prepareAccelerationStructures(List<SimpleBody> bodies,
        RendererConfiguration qualitySelectionRef)
    {
        final TriangleMeshAccelerationMethod method = qualitySelectionRef != null ?
            qualitySelectionRef.getMeshAccelerationMethod() :
            new RendererConfiguration().getMeshAccelerationMethod();
        for ( int i = 0; i < bodies.size(); i++ ) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this method.
            Geometry geometryRef = bodies.get(i).getGeometry();
            /// BORROW: `meshRef`: `geometryRef`; valid in this method.
            if ( geometryRef instanceof TriangleMesh meshRef ) {
                meshRef.prepareAccelerationStructure(method);
                continue;
            }
            /// BORROW: `groupRef`: `geometryRef`; valid in this method.
            if ( geometryRef instanceof TriangleMeshGroup groupRef ) {
                groupRef.prepareAccelerationStructures(method);
            }
        }
    }

    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef` (see its owner).
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `reportRef`: valid during the call.
    public void execute(RGBImageUncompressed inoutViewportRef,
                        RendererConfiguration inQualitySelectionRef,
                        SimpleSceneSnapshot sceneSnapshotRef,
                        ProgressMonitor reportRef)
    {
        execute(inoutViewportRef, inQualitySelectionRef,
                sceneSnapshotRef, reportRef, null, 0, 0,
                inoutViewportRef.getXSize(), inoutViewportRef.getYSize());
    }

    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef` (see its owner).
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `reportRef`, `depthmapRef`: valid
    /// during the call.
    public void execute(RGBImageUncompressed inoutViewportRef,
                        RendererConfiguration inQualitySelectionRef,
                        SimpleSceneSnapshot sceneSnapshotRef,
                        ProgressMonitor reportRef,
                        ZBuffer depthmapRef)
    {
        execute(inoutViewportRef, inQualitySelectionRef, sceneSnapshotRef,
                reportRef, depthmapRef, 0, 0,
                inoutViewportRef.getXSize(), inoutViewportRef.getYSize());
    }

    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef` (see its owner).
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `liveReportRef`, `outDepthmapRef`:
    /// valid during the call.
    public void execute(RGBImageUncompressed inoutViewportRef,
                        RendererConfiguration inQualitySelectionRef,
                        SimpleSceneSnapshot sceneSnapshotRef,
                        ProgressMonitor liveReportRef,
                        ZBuffer outDepthmapRef,
                        int limx1, int limy1,
                        int limx2, int limy2)
    {
        execute(inoutViewportRef, inQualitySelectionRef, sceneSnapshotRef, liveReportRef,
                outDepthmapRef, DepthBufferMode.RAY_DISTANCE,
                limx1, limy1, limx2, limy2);
    }

    /**
    Raytraces a rectangular area of the image, optionally exporting a depth
    buffer of the primary rays.
    @param inoutViewportRef image to fill; its size gives the resolution
    @param inQualitySelectionRef quality settings
    @param sceneSnapshotRef scene to render, seen from its camera snapshot
    @param liveReportRef progress monitor, or null
    @param outDepthmapRef depth buffer of the same size as the image, or null
    @param depthMode kind of values written in `outDepthmapRef` (see
    `DepthBufferMode`); `NONE` leaves it untouched
    @param limx1 first column of the area
    @param limy1 first row of the area
    @param limx2 column after the last one of the area
    @param limy2 row after the last one of the area
    */
    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef` (see its owner).
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `liveReportRef`, `outDepthmapRef`:
    /// valid during the call.
    public void execute(RGBImageUncompressed inoutViewportRef,
                        RendererConfiguration inQualitySelectionRef,
                        SimpleSceneSnapshot sceneSnapshotRef,
                        ProgressMonitor liveReportRef,
                        ZBuffer outDepthmapRef,
                        DepthBufferMode depthMode,
                        int limx1, int limy1,
                        int limx2, int limy2)
    {
        DepthBufferEncoder depthEncoder = null;

        if ( outDepthmapRef != null && depthMode != null &&
             depthMode != DepthBufferMode.NONE ) {
            depthEncoder = new DepthBufferEncoder(depthMode,
                sceneSnapshotRef.getCameraSnapshot());
        }
        execute(inoutViewportRef, inQualitySelectionRef, sceneSnapshotRef, liveReportRef,
                outDepthmapRef, depthEncoder, limx1, limy1, limx2, limy2);
    }

    /**
    Macroalgoritmo de control para raytracing. Este m&eacute;todo recibe
    el modelo de una escena 3D previamente construida en memoria y una
    imagen, y modifica la imagen de tal forma que contiene una visualizacion
    de la escena, result de aplicar la t&eacute;cnica de raytracing.

    PARAMETERS
    - `inoutViewportRef`: imagen RGB en donde el algoritmo calcular&aacute; su
       result.
    - `sceneSnapshotRef`: los SimpleBodys que constituyen los objetos visibles
      de la escena, sus Light'es (luces puntuales), el color de fondo (i.e. el
      color que se ve si no se ve ning&uacute;n objeto!) y la c&aacute;mara: la
      transformaci&oacute;n de proyecci&oacute;n 3D a 2D que se lleva a cabo en
      el proceso de visualizaci&oacute;n.
    - `outDepthmapRef`: can be null or a reference to a ZBuffer. If it is null,
      nothing is done with this parameter. If it is not null, the associated
      ZBuffer is filled with the depth of the primary ray of each pixel,
      encoded by `depthEncoderRef` (see `DepthBufferMode`): native world space
      distances from ray intersections (infinite where nothing is hit), or
      values normalized as OpenGL's depth buffer, ready to be combined
      with it.
    - `liveReportRef` can be null. In that case no report is updated.


    PRE:
    - Todas las referencias estan creadas, asi sea que apunten a estructuras
      vac&iacute;as.
    - La imagen `inoutViewportRef` esta creada, y es de el tama&ntilde;o que
      el usuario desea para su visualizaci&oacute;n.
    - In the case the ZBuffer outDepthmap is not null, the ZBuffer must be
      initialized to the same size of the image inoutViewport.

    POST:
    - `inoutViewportRef` contiene una representaci&oacute;n visual de la
       escena 3D de `sceneSnapshotRef`, tal que corresponde a una
       proyecci&oacute;n 3D a 2D controlada por su c&aacute;mara virtual
       congelada.

    NOTA: Este algoritmo se inici&oacute; como una modificaci&oacute;n del 
          raytracer del curso 6.837 (computaci&oacute;n gr&aacute;fica) de MIT,
          original de Leonard McMillan y Tomas Lozano Perez, pero puede 
          considerarse que es una re-escritura y re-estructuraci&oacute;n 
          completa de Oscar Chavarro.

    Raytraces a rectangular area of the image, exporting the depth buffer of
    the primary rays with the given encoder (with its own depth range).
    @param inoutViewportRef image to fill; its size gives the resolution
    @param inQualitySelectionRef quality settings
    @param sceneSnapshotRef scene to render, seen from its camera snapshot
    @param liveReportRef progress monitor, or null
    @param outDepthmapRef depth buffer of the same size as the image, or null
    @param depthEncoderRef converts the primary ray distances in depth values,
    or null to not export depth
    @param limx1 first column of the area
    @param limy1 first row of the area
    @param limx2 column after the last one of the area
    @param limy2 row after the last one of the area
    */
    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef` (see its owner).
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `liveReportRef`, `outDepthmapRef`,
    /// `depthEncoderRef`: valid during the call.
    public void execute(RGBImageUncompressed inoutViewportRef,
                        RendererConfiguration inQualitySelectionRef,
                        SimpleSceneSnapshot sceneSnapshotRef,
                        ProgressMonitor liveReportRef,
                        ZBuffer outDepthmapRef,
                        DepthBufferEncoder depthEncoderRef,
                        int limx1, int limy1,
                        int limx2, int limy2)
    {
        final List<SimpleBody> bodies = sceneSnapshotRef.getSimpleBodies();
        if ( depthEncoderRef == null ) {
            outDepthmapRef = null;
        }
        prepareAccelerationStructures(bodies, inQualitySelectionRef);
        // The tables of the snapshot when it was prepared; otherwise, tables of this call
        /// BORROW: tables of the snapshot, or the ones built by this call; valid during the call.
        PreparedSimpleScene sceneRef = sceneSnapshotRef.getPreparedScene();
        if ( sceneRef == null ) {
            sceneRef = new PreparedSimpleScene(bodies);
        }
        final RenderPass pass = new RenderPass(
            sceneRef,
            sceneSnapshotRef.getLights(),
            sceneSnapshotRef.getBackground(),
            buildRenderContext(inQualitySelectionRef, sceneSnapshotRef.getLights()));
        /// BORROW: element of `traceWorkspace`; valid in this method.
        TraceWorkspace workspaceRef = traceWorkspace.get();
        int x, y;
        Ray rayo;
        ColorRgb color;
        RGBPixel outputPixel = new RGBPixel();
        RasterTileGenerator tileGenerator = new RasterTileGenerator(
            TILE_STRATEGY,
            inoutViewportRef,
            limx1, limy1,
            limx2 - limx1, limy2 - limy1,
            TILE_WORKERS_HINT);
        ConcurrentLinkedQueue<RasterTileArea> pendingTiles =
            new ConcurrentLinkedQueue<RasterTileArea>(tileGenerator.getTiles());
        RasterTileArea tile;
        final CameraRaySampler raySampler = new CameraRaySampler(sceneSnapshotRef.getCameraSnapshot());

        if ( liveReportRef != null ) {
            liveReportRef.begin();
        }
        while ( (tile = pendingTiles.poll()) != null ) {
            /// BORROW: result of `RasterTileArea.getImage`; valid in this method.
            Image tileImageRef = tile.getImage();
            int tileX0 = tile.getStartX();
            int tileY0 = tile.getStartY();
            int tileX1 = tileX0 + tile.getWidth();
            int tileY1 = tileY0 + tile.getHeight();

            for ( y = tileY0; y < tileY1; y++ ) {
                assertSceneUnmodifiedDuringRender(sceneRef, bodies);
                if ( liveReportRef != null ) {
                    liveReportRef.update(0, inoutViewportRef.getYSize(), y);
                }
                for ( x = tileX0; x < tileX1; x++ ) {
                    //- Trazado individual de un rayo --------------------------
                    workspaceRef.getRayQuery().getStatistics().recordPrimaryRay();
                    // Through the pixel center
                    rayo = raySampler.generateRay(x + 0.5, y + 0.5);
                    color = followRayPath(rayo, pass, workspaceRef);
                    if ( outDepthmapRef != null ) {
                        outDepthmapRef.setZ(x, y, depthEncoderRef.encode(
                            rayo.getOrigin(), rayo.getDirection(),
                            workspaceRef.getNearestHit().getHitDistance()));
                    }
                    //- Exporto el result de color del pixel ----------------
                    outputPixel.setR((byte)(255 * color.r()));
                    outputPixel.setG((byte)(255 * color.g()));
                    outputPixel.setB((byte)(255 * color.b()));
                    tileImageRef.putPixelRgb(x, y, outputPixel);
                }
            }
        }
        //delete color;
        //delete ray;
        // The counts of this thread reach the totals once per call
        RaytraceStatistics.merge(workspaceRef.getRayQuery().getStatistics());

        if ( liveReportRef != null ) {
            liveReportRef.end();
        }
    }

}
