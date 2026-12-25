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
        final PreparedSimpleScene scene;
        final List<Light> lights;
        final Background background;
        final RenderContext context;
        final int[] detailMasks; // Surface data each body needs

        private RenderPass(
            PreparedSimpleScene scene,
            List<Light> lights,
            Background background,
            RenderContext context)
        {
            this.scene = scene;
            this.lights = lights;
            this.background = background;
            this.context = context;
            detailMasks = new int[scene.getNumberOfBodies()];
            for ( int i = 0; i < scene.getNumberOfBodies(); i++ ) {
                detailMasks[i] = buildSurfaceDetailMask(scene.getBodyAppearance(i), context);
            }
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
        SurfaceAppearance surface,
        RenderPass pass,
        int recursions,
        int recursionLevel,
        TraceWorkspace workspace)
    {
        final SimpleMaterial material = surface.getMaterial();
        Shader.LocalShadingResult localShading = pass.context.getLocalShader().shadeLocal(
            info,
            viewX,
            viewY,
            viewZ,
            pass.lights,
            pass.scene,
            surface,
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
                    info.getPoint().x() + VSDK.EPSILON*reflectX,
                    info.getPoint().y() + VSDK.EPSILON*reflectY,
                    info.getPoint().z() + VSDK.EPSILON*reflectZ);
                workspace.getRayQuery().getStatistics().recordReflectionRay();
                Ray reflected_ray = new Ray(poffset, reflect);
                workspace.getRayStatistics().recordReflectedRay();

                //delete reflect;
                //delete poffset;

                ColorRgb rcolor = shadeSecondaryRay(
                    reflected_ray,
                    pass,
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
                material,
                pass,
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

    private ColorRgb shadeHit(
        Ray ray,
        RayHit firstHit,
        RenderPass pass,
        int recursions,
        int recursionLevel,
        TraceWorkspace workspace)
    {
        RayHit info = workspace.getShadingHits()[recursionLevel];
        pass.scene.resolveSurface(ray.withT(firstHit.getHitDistance()), firstHit,
            pass.detailMasks[firstHit.getInstanceIndex()], info);
        // The maps are only read with the surface data they need
        final SurfaceAppearance appearance = pass.scene.getAppearance(info.getMaterialIndex());
        final boolean hasUv = info.needsTextureCoordinates();
        final SurfaceAppearance surface = new SurfaceAppearance(
            appearance.getMaterial(),
            hasUv ? appearance.getTexture() : null,
            hasUv && info.needsNormal() && info.needsTangent() ? appearance.getNormalMap() : null);
        return evaluateIlluminationModel(
            info,
            -ray.getDirection().x(),
            -ray.getDirection().y(),
            -ray.getDirection().z(),
            surface,
            pass,
            recursions,
            recursionLevel,
            workspace);
    }

    private ColorRgb shadeSecondaryRay(
        Ray ray,
        RenderPass pass,
        int recursions,
        int recursionLevel,
        TraceWorkspace workspace)
    {
        RayHit secondaryHit = workspace.getReflectionHits()[recursionLevel];
        if ( !findNearestHit(ray, pass, secondaryHit, workspace) ) {
            return pass.background.colorInDireccion(ray.getDirection());
        }
        return shadeHit(ray, secondaryHit, pass, recursions - 1, recursionLevel + 1, workspace);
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
        SimpleMaterial material,
        RenderPass pass,
        int recursions,
        int recursionLevel,
        TraceWorkspace workspace)
    {
        ArrayList<Double> media = workspace.getMediumIndices();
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
            workspace.getRayStatistics().recordReflectedRay();
        } else if ( n1 != n2 ) {
            workspace.getRayStatistics().recordRefractedRay();
        } else {
            workspace.getRayStatistics().recordTransmittedRay();
        }
        double dx = direction[0].x(), dy = direction[0].y(), dz = direction[0].z();
        Vector3Dd origin = new Vector3Dd(
            info.getPoint().x() + VSDK.EPSILON*dx,
            info.getPoint().y() + VSDK.EPSILON*dy,
            info.getPoint().z() + VSDK.EPSILON*dz);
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
            workspace);
        if ( pushed ) media.remove(media.size() - 1);
        if ( popped ) media.add(removedIndex);
        return color;
    }

    /**
    @param outHit receives the distance and the body of the nearest hit
    @return true if the ray hits a body
    */
    private boolean findNearestHit(
        Ray ray,
        RenderPass pass,
        RayHit outHit,
        TraceWorkspace workspace)
    {
        workspace.getRayStatistics().recordRay();
        return pass.scene.closestHit(ray, VSDK.EPSILON, outHit,
            workspace.getTraversalCandidateHit(), workspace.getRayQuery());
    }

    /**
    Warning: This method includes the use of the ray transformation technique
    that permits the representation of geometries centered in its origin,
    and its combination with geometric transformations.
    */
    private ColorRgb followRayPath(
        Ray ray,
        RenderPass pass,
        TraceWorkspace workspace)
    {
        RayHit hitInfo = workspace.getNearestHit();
        if ( findNearestHit(ray, pass, hitInfo, workspace) ) {
            return shadeHit(ray, hitInfo, pass, MAX_RECURSION_LEVEL, 0, workspace);
        }
        // No hit: the primary distance is read to export depth buffers
        hitInfo.setHitDistance(Double.POSITIVE_INFINITY);
        return pass.background.colorInDireccion(ray.getDirection());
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
    Macroalgoritmo de control para raytracing. Este m&eacute;todo recibe
    el modelo de una escena 3D previamente construida en memoria y una
    imagen, y modifica la imagen de tal forma que contiene una visualizacion
    de la escena, result de aplicar la t&eacute;cnica de raytracing.

    PARAMETERS
    - `inoutViewport`: imagen RGB en donde el algoritmo calcular&aacute; su
       result.
    - `sceneSnapshot`: los SimpleBodys que constituyen los objetos visibles
      de la escena, sus Light'es (luces puntuales), el color de fondo (i.e. el
      color que se ve si no se ve ning&uacute;n objeto!) y la c&aacute;mara: la
      transformaci&oacute;n de proyecci&oacute;n 3D a 2D que se lleva a cabo en
      el proceso de visualizaci&oacute;n.
    - `outDepthmap`: can be null or a reference to a ZBuffer. If it is null,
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
    - La imagen `inoutViewport` esta creada, y es de el tama&ntilde;o que
      el usuario desea para su visualizaci&oacute;n.
    - In the case the ZBuffer outDepthmap is not null, the ZBuffer must be
      initialized to the same size of the image inoutViewport.

    POST:
    - `inoutViewport` contiene una representaci&oacute;n visual de la
       escena 3D de `sceneSnapshot`, tal que corresponde a una
       proyecci&oacute;n 3D a 2D controlada por su c&aacute;mara virtual
       congelada.

    NOTA: Este algoritmo se inici&oacute; como una modificaci&oacute;n del 
          raytracer del curso 6.837 (computaci&oacute;n gr&aacute;fica) de MIT,
          original de Leonard McMillan y Tomas Lozano Perez, pero puede 
          considerarse que es una re-escritura y re-estructuraci&oacute;n 
          completa de Oscar Chavarro.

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
        final List<SimpleBody> bodies = sceneSnapshot.getSimpleBodies();
        if ( depthEncoder == null ) {
            outDepthmap = null;
        }
        prepareAccelerationStructures(bodies, inQualitySelection);
        // The tables of the snapshot when it was prepared; otherwise, tables of this call
        PreparedSimpleScene scene = sceneSnapshot.getPreparedScene();
        if ( scene == null ) {
            scene = new PreparedSimpleScene(bodies);
        }
        final RenderPass pass = new RenderPass(
            scene,
            sceneSnapshot.getLights(),
            sceneSnapshot.getBackground(),
            buildRenderContext(inQualitySelection, sceneSnapshot.getLights()));
        TraceWorkspace workspace = traceWorkspace.get();
        int x, y;
        Ray rayo;
        ColorRgb color;
        RGBPixel outputPixel = new RGBPixel();
        RasterTileGenerator tileGenerator = new RasterTileGenerator(
            TILE_STRATEGY,
            inoutViewport,
            limx1, limy1,
            limx2 - limx1, limy2 - limy1,
            TILE_WORKERS_HINT);
        ConcurrentLinkedQueue<RasterTileArea> pendingTiles =
            new ConcurrentLinkedQueue<RasterTileArea>(tileGenerator.getTiles());
        RasterTileArea tile;
        final CameraRaySampler raySampler = new CameraRaySampler(sceneSnapshot.getCameraSnapshot());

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
                assertSceneUnmodifiedDuringRender(scene, bodies);
                if ( liveReport != null ) {
                    liveReport.update(0, inoutViewport.getYSize(), y);
                }
                for ( x = tileX0; x < tileX1; x++ ) {
                    //- Trazado individual de un rayo --------------------------
                    workspace.getRayQuery().getStatistics().recordPrimaryRay();
                    // Through the pixel center
                    rayo = raySampler.generateRay(x + 0.5, y + 0.5);
                    color = followRayPath(rayo, pass, workspace);
                    if ( outDepthmap != null ) {
                        outDepthmap.setZ(x, y, depthEncoder.encode(
                            rayo.getOrigin(), rayo.getDirection(),
                            workspace.getNearestHit().getHitDistance()));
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
        RaytraceStatistics.merge(workspace.getRayQuery().getStatistics());

        if ( liveReport != null ) {
            liveReport.end();
        }
    }

}
