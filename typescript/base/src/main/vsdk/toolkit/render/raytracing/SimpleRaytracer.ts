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

import { ConcurrentLinkedQueue } from "../../../../java/util/concurrent/ConcurrentLinkedQueue.js";
import { IllegalStateException } from "../../../../java/lang/IllegalStateException.js";
import type { List } from "../../../../java/util/List.js";
import { ThreadLocal } from "../../../../java/lang/ThreadLocal.js";

import { RaytraceStatistics } from "../../mathCore/statistics/RaytraceStatistics.js";
import type { RenderRayStatistics } from "../../mathCore/statistics/RenderRayStatistics.js";
import { VSDK } from "../../common/VSDK.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Ray } from "../../environment/geometry/element/Ray.js";
import { RendererConfiguration } from "../../environment/material/RendererConfiguration.js";
import type { Image } from "../../media/image/Image.js";
import type { NormalMap } from "../../media/image/NormalMap.js";
import { RGBPixel } from "../../media/image/RGBPixel.js";
import type { RGBImageUncompressed } from "../../media/image/RGBImageUncompressed.js";
import type { ZBuffer } from "../../media/image/ZBuffer.js";
import { DepthBufferEncoder } from "./DepthBufferEncoder.js";
import { DepthBufferMode } from "./DepthBufferMode.js";
import { CameraRaySampler } from "../../environment/camera/CameraRaySampler.js";
import type { Light } from "../../environment/light/Light.js";
import type { SimpleMaterial } from "../../environment/material/SimpleMaterial.js";
import type { Background } from "../../environment/background/Background.js";
import { RayHit } from "../../environment/geometry/element/RayHit.js";
import { TriangleMesh } from "../../environment/geometry/surface/TriangleMesh.js";
import { TriangleMeshGroup } from "../../environment/geometry/surface/TriangleMeshGroup.js";
import type { TriangleMeshAccelerationMethod } from "../../environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.js";
import { PreparedSimpleScene } from "../../environment/scene/PreparedSimpleScene.js";
import type { SimpleBody } from "../../environment/scene/SimpleBody.js";
import type { SimpleSceneSnapshot } from "../../environment/scene/SimpleSceneSnapshot.js";
import { SurfaceAppearance } from "../../environment/scene/SurfaceAppearance.js";
import type { ProgressMonitor } from "../../gui/feedback/ProgressMonitor.js";
import { RenderingElement } from "../RenderingElement.js";
import { TraceWorkspace } from "../TraceWorkspace.js";
import type { Shader } from "../shaders/Shader.js";
import { ShaderSelector } from "../shaders/ShaderSelector.js";
import { RasterTileArea } from "./RasterTileArea.js";
import { RasterTileGenerationStrategy } from "./RasterTileGenerationStrategy.js";
import { RasterTileGenerator } from "./RasterTileGenerator.js";
import { RenderContext } from "./RenderContext.js";
import { SnellRefraction } from "./SnellRefraction.js";

/** What the rays of one `execute` call read; the scene is borrowed */
class _RenderPass {
    private readonly detailMasks: Int32Array; // Surface data each body needs

    /// BORROW: `sceneRef`: tables of the snapshot or of the `execute` call; valid during the pass
    /// BORROW: `lightsRef`, `backgroundRef`: of the scene snapshot; valid during the pass
    public constructor(
        private readonly sceneRef: PreparedSimpleScene,
        private readonly lightsRef: List<Light>,
        private readonly backgroundRef: Background,
        private readonly context: RenderContext,
    ) {
        this.detailMasks = new Int32Array(sceneRef.getNumberOfBodies());
        for (let i = 0; i < sceneRef.getNumberOfBodies(); i++) {
            this.detailMasks[i] = SimpleRaytracer.buildSurfaceDetailMask(sceneRef.getBodyAppearance(i), context);
        }
    }

    public getDetailMasks(): Int32Array {
        return this.detailMasks;
    }

    public getScene(): PreparedSimpleScene {
        return this.sceneRef;
    }

    public getLights(): List<Light> {
        return this.lightsRef;
    }

    /// BORROW (return): attribute `backgroundRef`
    public getBackground(): Background {
        return this.backgroundRef;
    }

    public getContext(): RenderContext {
        return this.context;
    }
}

/**
This class provides an encaptulation for a rendering algorithm,
implementing simple recursive raytracing as presented in [WHIT1980].
Includes a normal perturbation for the simulation of wrinkled surfaces,
as described in [BLIN1978b].
This class is appropiate to play a role of "concrete strategy" in
a "Strategy" design pattern.
*/
export class SimpleRaytracer extends RenderingElement {
    private static readonly TINY = 0.0001;
    private static readonly MAX_RECURSION_LEVEL = TraceWorkspace.DEFAULT_MAX_RECURSION_LEVEL;
    private static readonly TILE_STRATEGY = RasterTileGenerationStrategy.SERIAL;
    private static readonly TILE_WORKERS_HINT = 1;

    /// OWN: part of this object; released with it
    private readonly traceWorkspace: ThreadLocal<TraceWorkspace> = new ThreadLocal<TraceWorkspace>(
        () => new TraceWorkspace(SimpleRaytracer.MAX_RECURSION_LEVEL),
    );

    public constructor() {
        // No mutable shared temporaries: keep method-level variables for reentrancy.
        super();
    }

    /**
    Rays traced by the `execute` calls of this raytracer since it was
    created or cleared: nearest-hit rays (camera and secondary), shadow rays
    (one per light sample) and the reflected, refracted and transmitted
    rays spawned at the surfaces.
    */
    public getRayStatistics(): RenderRayStatistics {
        return this.traceWorkspace.get()!.getRayStatistics();
    }

    public clearRayStatistics(): void {
        this.traceWorkspace.get()!.getRayStatistics().clear();
    }

    private static hasNonAmbientLights(lights: List<Light>): boolean {
        for (let i = 0; i < lights.size(); i++) {
            if (!lights.get(i).isAmbient()) {
                return true;
            }
        }
        return false;
    }

    /// BORROW: `materialRef`: valid during the call
    private static isReflective(materialRef: SimpleMaterial | null): boolean {
        return materialRef !== null && materialRef.getReflectionCoefficient() > 0;
    }

    /// BORROW: `materialRef`: valid during the call
    private static isTransmissive(materialRef: SimpleMaterial | null): boolean {
        return materialRef !== null && materialRef.getRefractionCoefficient() > 0;
    }

    /// BORROW: `qualitySelectionRef`: valid during the call
    private static buildRenderContext(qualitySelectionRef: RendererConfiguration, lights: List<Light>): RenderContext {
        /// OWN: released at the end of this function
        const localShader: Shader = ShaderSelector.select(qualitySelectionRef);
        const localLightingEnabled: boolean =
            qualitySelectionRef.getShadingType() !== RendererConfiguration.SHADING_TYPE_NOLIGHT &&
            SimpleRaytracer.hasNonAmbientLights(lights);

        return new RenderContext(
            localLightingEnabled,
            qualitySelectionRef.isTextureSet(),
            qualitySelectionRef.isBumpMapSet(),
            localShader,
        );
    }

    public static buildSurfaceDetailMask(appearance: SurfaceAppearance, renderContext: RenderContext): number {
        const needsPoint: boolean =
            renderContext.isLocalLightingEnabled() ||
            SimpleRaytracer.isReflective(appearance.getMaterial()) ||
            SimpleRaytracer.isTransmissive(appearance.getMaterial());
        const needsTangent: boolean =
            needsPoint && renderContext.isBumpMappingEnabled() && appearance.getNormalMap() !== null;
        const needsUv: boolean = needsTangent || (renderContext.isTextureEnabled() && appearance.getTexture() !== null);
        let detailMask: number = RayHit.DETAIL_NONE;

        if (needsPoint) {
            detailMask |= RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL;
        }
        if (needsUv) {
            detailMask |= RayHit.DETAIL_UV;
        }
        if (needsTangent) {
            detailMask |= RayHit.DETAIL_TANGENT;
        }
        return detailMask;
    }

    private static assertSceneUnmodifiedDuringRender(scene: PreparedSimpleScene, bodies: List<SimpleBody>): void {
        if (!scene.isUpToDate(bodies)) {
            throw new IllegalStateException("Scene bodies modified while raytracing");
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
    /// BORROW: `infoRef`, `workspaceRef`: valid during the call
    private evaluateIlluminationModel(
        infoRef: RayHit,
        viewX: number,
        viewY: number,
        viewZ: number,
        surface: SurfaceAppearance,
        pass: _RenderPass,
        recursions: number,
        recursionLevel: number,
        workspaceRef: TraceWorkspace,
    ): ColorRgb {
        /// BORROW: result of `SurfaceAppearance.getMaterial`; valid in this function
        const materialRef: SimpleMaterial = surface.getMaterial()!;
        const localShading: Shader.LocalShadingResult = pass
            .getContext()
            .getLocalShader()
            .shadeLocal(infoRef, viewX, viewY, viewZ, pass.getLights(), pass.getScene(), surface, workspaceRef);
        const surfaceNormal: Vector3Dd = localShading.normal();
        const localColor: ColorRgb = localShading.color();
        let outR: number = localColor.r();
        let outG: number = localColor.g();
        let outB: number = localColor.b();
        const surfaceNormalX: number = surfaceNormal.x();
        const surfaceNormalY: number = surfaceNormal.y();
        const surfaceNormalZ: number = surfaceNormal.z();

        // Compute illumination due to reflection
        const kr: number = materialRef.getReflectionCoefficient();
        if (kr > 0 && recursions > 0) {
            const t: number = viewX * surfaceNormalX + viewY * surfaceNormalY + viewZ * surfaceNormalZ;
            if (t > 0) {
                const twoT: number = 2 * t;
                const reflectX: number = twoT * surfaceNormalX - viewX;
                const reflectY: number = twoT * surfaceNormalY - viewY;
                const reflectZ: number = twoT * surfaceNormalZ - viewZ;
                const reflect: Vector3Dd = new Vector3Dd(reflectX, reflectY, reflectZ);
                const poffset: Vector3Dd = new Vector3Dd(
                    infoRef.getPoint().x() + VSDK.EPSILON * reflectX,
                    infoRef.getPoint().y() + VSDK.EPSILON * reflectY,
                    infoRef.getPoint().z() + VSDK.EPSILON * reflectZ,
                );
                workspaceRef.getRayQuery().getStatistics().recordReflectionRay();
                const reflected_ray: Ray = new Ray(poffset, reflect);
                workspaceRef.getRayStatistics().recordReflectedRay();

                //delete reflect;
                //delete poffset;

                const rcolor: ColorRgb = this.shadeSecondaryRay(
                    reflected_ray,
                    pass,
                    recursions,
                    recursionLevel,
                    workspaceRef,
                );
                outR += rcolor.r() * kr;
                outG += rcolor.g() * kr;
                outB += rcolor.b() * kr;
            }
        }

        const kt: number = materialRef.getRefractionCoefficient();
        if (kt > 0 && recursions > 0) {
            const tcolor: ColorRgb = this.shadeTransmission(
                infoRef,
                viewX,
                viewY,
                viewZ,
                surfaceNormal,
                materialRef,
                pass,
                recursions,
                recursionLevel,
                workspaceRef,
            );
            outR += tcolor.r() * kt;
            outG += tcolor.g() * kt;
            outB += tcolor.b() * kt;
        }

        // Clamp outColor to MAX 1.0 intensity.
        return new ColorRgb(outR > 1 ? 1 : outR, outG > 1 ? 1 : outG, outB > 1 ? 1 : outB);
    }

    /// BORROW: `workspaceRef`: valid during the call
    private shadeHit(
        ray: Ray,
        firstHit: RayHit,
        pass: _RenderPass,
        recursions: number,
        recursionLevel: number,
        workspaceRef: TraceWorkspace,
    ): ColorRgb {
        /// BORROW: element of `workspaceRef.getShadingHits()`; valid in this function
        const infoRef: RayHit = workspaceRef.getShadingHits()[recursionLevel]!;
        pass.getScene().resolveSurface(
            ray.withT(firstHit.getHitDistance()),
            firstHit,
            pass.getDetailMasks()[firstHit.getInstanceIndex()]!,
            infoRef,
        );
        // The maps are only read with the surface data they need
        const appearance: SurfaceAppearance = pass.getScene().getAppearance(infoRef.getMaterialIndex());
        const hasUv: boolean = infoRef.needsTextureCoordinates();
        /// BORROW: result of `SurfaceAppearance.getTexture`; valid in this function
        const textureRef: Image | null = hasUv ? appearance.getTexture() : null;
        /// BORROW: result of `SurfaceAppearance.getNormalMap`; valid in this function
        const normalMapRef: NormalMap | null =
            hasUv && infoRef.needsNormal() && infoRef.needsTangent() ? appearance.getNormalMap() : null;
        // The appearance of the scene itself when it has no other map: no
        // allocation (cpp: always a local copy)
        const surface: SurfaceAppearance =
            textureRef === appearance.getTexture() && normalMapRef === appearance.getNormalMap()
                ? appearance
                : new SurfaceAppearance(appearance.getMaterial(), textureRef, normalMapRef);
        return this.evaluateIlluminationModel(
            infoRef,
            -ray.getDirection().x(),
            -ray.getDirection().y(),
            -ray.getDirection().z(),
            surface,
            pass,
            recursions,
            recursionLevel,
            workspaceRef,
        );
    }

    /// BORROW: `workspaceRef`: valid during the call
    private shadeSecondaryRay(
        ray: Ray,
        pass: _RenderPass,
        recursions: number,
        recursionLevel: number,
        workspaceRef: TraceWorkspace,
    ): ColorRgb {
        /// BORROW: element of `workspaceRef.getReflectionHits()`; valid in this function
        const secondaryHitRef: RayHit = workspaceRef.getReflectionHits()[recursionLevel]!;
        if (!SimpleRaytracer.findNearestHit(ray, pass, secondaryHitRef, workspaceRef)) {
            // `Background.colorInDireccion` is declared to return a
            // `ColorRgb` in Java but `FixedBackground` answers null; Java
            // returns that null and fails at the caller, as here.
            return pass.getBackground().colorInDireccion(ray.getDirection())!;
        }
        return this.shadeHit(ray, secondaryHitRef, pass, recursions - 1, recursionLevel + 1, workspaceRef);
    }

    /**
    Transmitted branch of the illumination model [WHIT1980]: the direction comes
    from Snell's law, n1 sin(i) = n2 sin(t), with n1 the index of the medium the
    ray travels in and n2 that of the medium past the surface. A ray arriving on
    the side opposite to the surface normal leaves the solid, so n2 is the index
    of the enclosing medium (`TraceWorkspace.mediumIndices`). Without a real
    solution the light is totally reflected inside the current medium.
    */
    /// BORROW: `infoRef`, `materialRef`, `workspaceRef`: valid during the call
    private shadeTransmission(
        infoRef: RayHit,
        viewX: number,
        viewY: number,
        viewZ: number,
        surfaceNormal: Vector3Dd,
        materialRef: SimpleMaterial,
        pass: _RenderPass,
        recursions: number,
        recursionLevel: number,
        workspaceRef: TraceWorkspace,
    ): ColorRgb {
        const media = workspaceRef.getMediumIndices();
        let nx: number = surfaceNormal.x(),
            ny: number = surfaceNormal.y(),
            nz: number = surfaceNormal.z();
        const length: number = Math.sqrt(nx * nx + ny * ny + nz * nz);
        const vlength: number = Math.sqrt(viewX * viewX + viewY * viewY + viewZ * viewZ);
        if (length <= 0 || vlength <= 0) {
            return new ColorRgb(0, 0, 0);
        }
        nx /= length;
        ny /= length;
        nz /= length;
        const vx: number = viewX / vlength,
            vy: number = viewY / vlength,
            vz: number = viewZ / vlength;
        let cosI: number = vx * nx + vy * ny + vz * nz;
        const entering: boolean = cosI > 0;
        if (!entering) {
            nx = -nx;
            ny = -ny;
            nz = -nz;
            cosI = -cosI;
        }

        const currentIndex: number = media.size() > 0 ? media.get(media.size() - 1) : 1.0;
        const materialIndex: number = materialRef.getIndexOfRefraction();
        let n1: number, n2: number;
        if (entering) {
            n1 = currentIndex;
            n2 = materialIndex;
        } else {
            n1 = materialIndex;
            n2 = media.size() > 1 ? media.get(media.size() - 2) : 1.0;
        }
        const towardViewer: Vector3Dd = new Vector3Dd(vx, vy, vz);
        const normal: Vector3Dd = new Vector3Dd(nx, ny, nz);
        const direction: Vector3Dd[] = [new Vector3Dd()];
        const totalInternalReflection: boolean = !SnellRefraction.refract(towardViewer, normal, n1 / n2, direction);
        if (totalInternalReflection) {
            direction[0] = SnellRefraction.reflect(towardViewer, normal);
            workspaceRef.getRayStatistics().recordReflectedRay();
        } else if (n1 !== n2) {
            workspaceRef.getRayStatistics().recordRefractedRay();
        } else {
            workspaceRef.getRayStatistics().recordTransmittedRay();
        }
        const dx: number = direction[0]!.x(),
            dy: number = direction[0]!.y(),
            dz: number = direction[0]!.z();
        const origin: Vector3Dd = new Vector3Dd(
            infoRef.getPoint().x() + VSDK.EPSILON * dx,
            infoRef.getPoint().y() + VSDK.EPSILON * dy,
            infoRef.getPoint().z() + VSDK.EPSILON * dz,
        );
        const transmittedRay: Ray = new Ray(origin, new Vector3Dd(dx, dy, dz));

        // The medium stack follows the ray: entering pushes the solid's index,
        // leaving pops it; both are undone once the branch is traced.
        let removedIndex: number = 0;
        let pushed: boolean = false,
            popped: boolean = false;
        if (!totalInternalReflection) {
            if (entering) {
                media.add(materialIndex);
                pushed = true;
            } else if (media.size() > 0) {
                removedIndex = media.get(media.size() - 1);
                media.remove(media.size() - 1);
                popped = true;
            }
        }
        const color: ColorRgb = this.shadeSecondaryRay(transmittedRay, pass, recursions, recursionLevel, workspaceRef);
        if (pushed) media.remove(media.size() - 1);
        if (popped) media.add(removedIndex);
        return color;
    }

    /// BORROW: `outHitRef`, `workspaceRef`: valid during the call
    private static findNearestHit(
        ray: Ray,
        pass: _RenderPass,
        outHitRef: RayHit,
        workspaceRef: TraceWorkspace,
    ): boolean {
        workspaceRef.getRayStatistics().recordRay();
        return pass
            .getScene()
            .closestHit(
                ray,
                VSDK.EPSILON,
                outHitRef,
                workspaceRef.getTraversalCandidateHit(),
                workspaceRef.getRayQuery(),
            );
    }

    /**
    Note that this method can return null, that means a transparent pixel
    should be used.
    */
    /// BORROW: `workspaceRef`: valid during the call
    private followRayPath(ray: Ray, pass: _RenderPass, workspaceRef: TraceWorkspace): ColorRgb {
        /// BORROW: result of `TraceWorkspace.getNearestHit`; valid in this function
        const hitInfoRef: RayHit = workspaceRef.getNearestHit();
        if (SimpleRaytracer.findNearestHit(ray, pass, hitInfoRef, workspaceRef)) {
            return this.shadeHit(ray, hitInfoRef, pass, SimpleRaytracer.MAX_RECURSION_LEVEL, 0, workspaceRef);
        }
        // No hit: the primary distance is read to export depth buffers
        hitInfoRef.setHitDistance(Number.POSITIVE_INFINITY);
        // See the note in shadeSecondaryRay: a null here is the
        // Java NullPointerException of a FixedBackground scene.
        return pass.getBackground().colorInDireccion(ray.getDirection())!;
    }

    /**
    Builds (single threaded) the ray acceleration structures of the triangle
    meshes of the bodies for `RendererConfiguration.getMeshAccelerationMethod`
    (null configuration: the default method). `execute` calls it; a
    caller tracing from several threads calls it before starting them, so
    the calls from the threads find everything built and only read.
    */
    /// BORROW: `qualitySelectionRef`: valid during the call
    public static prepareAccelerationStructures(
        bodies: List<SimpleBody>,
        qualitySelectionRef: RendererConfiguration | null,
    ): void {
        const method: TriangleMeshAccelerationMethod =
            qualitySelectionRef !== null
                ? qualitySelectionRef.getMeshAccelerationMethod()
                : new RendererConfiguration().getMeshAccelerationMethod();
        for (let i = 0; i < bodies.size(); i++) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
            const geometryRef = bodies.get(i).getGeometry();
            if (geometryRef instanceof TriangleMesh) {
                geometryRef.prepareAccelerationStructure(method);
                continue;
            }
            if (geometryRef instanceof TriangleMeshGroup) geometryRef.prepareAccelerationStructures(method);
        }
    }

    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef`
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `reportRef`: valid during the call
    public execute(
        inoutViewportRef: RGBImageUncompressed,
        inQualitySelectionRef: RendererConfiguration,
        sceneSnapshotRef: SimpleSceneSnapshot,
        reportRef: ProgressMonitor | null,
    ): void;
    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef`
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `reportRef`, `depthmapRef`: valid during the call
    public execute(
        inoutViewportRef: RGBImageUncompressed,
        inQualitySelectionRef: RendererConfiguration,
        sceneSnapshotRef: SimpleSceneSnapshot,
        reportRef: ProgressMonitor | null,
        depthmapRef: ZBuffer | null,
    ): void;
    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef`
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `liveReportRef`, `outDepthmapRef`: valid during the call
    public execute(
        inoutViewportRef: RGBImageUncompressed,
        inQualitySelectionRef: RendererConfiguration,
        sceneSnapshotRef: SimpleSceneSnapshot,
        liveReportRef: ProgressMonitor | null,
        outDepthmapRef: ZBuffer | null,
        limx1: number,
        limy1: number,
        limx2: number,
        limy2: number,
    ): void;
    /**
    Raytraces a rectangular area of the image, optionally exporting a depth
    buffer of the primary rays.
    @param outDepthmapRef depth buffer of the same size as the image, or null
    @param depthMode kind of values written in `outDepthmapRef` (see
    `DepthBufferMode`); `NONE` leaves it untouched. It can also be a
    `DepthBufferEncoder` (with its own depth range), or null to not export depth
    */
    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef`
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `liveReportRef`, `outDepthmapRef`: valid during the call
    public execute(
        inoutViewportRef: RGBImageUncompressed,
        inQualitySelectionRef: RendererConfiguration,
        sceneSnapshotRef: SimpleSceneSnapshot,
        liveReportRef: ProgressMonitor | null,
        outDepthmapRef: ZBuffer | null,
        depthMode: DepthBufferMode | DepthBufferEncoder | null,
        limx1: number,
        limy1: number,
        limx2: number,
        limy2: number,
    ): void;
    public execute(
        inoutViewportRef: RGBImageUncompressed,
        inQualitySelectionRef: RendererConfiguration,
        sceneSnapshotRef: SimpleSceneSnapshot,
        liveReportRef: ProgressMonitor | null,
        outDepthmapRef?: ZBuffer | null,
        ...limits: (number | DepthBufferMode | DepthBufferEncoder | null)[]
    ): void {
        // Without an explicit mode, a depth buffer gets native distances
        let depthEncoder: DepthBufferEncoder | null = null;
        let numericLimits: (number | DepthBufferMode | DepthBufferEncoder | null)[] = limits;
        /// BORROW: attribute `RAY_DISTANCE`, element of `limits`; valid in this function
        let depthModeRef: DepthBufferMode | DepthBufferEncoder | null = DepthBufferMode.RAY_DISTANCE;
        if (limits.length === 5) {
            depthModeRef = limits[0] as DepthBufferMode | DepthBufferEncoder | null;
            numericLimits = limits.slice(1);
        }
        /// BORROW: parameter `outDepthmapRef`; valid in this function
        const depthmapRef: ZBuffer | null = outDepthmapRef === undefined ? null : outDepthmapRef;
        if (depthmapRef !== null && depthModeRef !== null) {
            if (depthModeRef instanceof DepthBufferEncoder) {
                depthEncoder = depthModeRef;
            } else if (depthModeRef !== DepthBufferMode.NONE) {
                depthEncoder = new DepthBufferEncoder(depthModeRef, sceneSnapshotRef.getCameraSnapshot());
            }
        }
        this.executeInternal(
            inoutViewportRef,
            inQualitySelectionRef,
            sceneSnapshotRef,
            liveReportRef,
            depthEncoder !== null ? depthmapRef : null,
            depthEncoder,
            numericLimits.length > 0 ? (numericLimits[0] as number) : 0,
            numericLimits.length > 1 ? (numericLimits[1] as number) : 0,
            numericLimits.length > 2 ? (numericLimits[2] as number) : inoutViewportRef.getXSize(),
            numericLimits.length > 3 ? (numericLimits[3] as number) : inoutViewportRef.getYSize(),
        );
    }

    /**
    Macroalgoritmo de control para raytracing. Este m&eacute;todo recibe
    el modelo de una escena 3D previamente construida en memoria y una
    imagen, y modifica la imagen de tal forma que contiene una visualizacion
    de la escena, result de aplicar la t&eacute;cnica de raytracing.

    PARAMETERS
    - `inout_viewport`: imagen RGB en donde el algoritmo calcular&aacute; su
       result.
    - `sceneSnapshotRef`: los objetos visibles de la escena, las luces, el fondo
      (i.e. el color que se ve si no se ve ning&uacute;n objeto!) y la
      especificaci&oacute;n de la transformaci&oacute;n de proyecci&oacute;n
      3D a 2D que se lleva a cabo en el proceso de visualizaci&oacute;n.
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
    - La imagen `inout_viewport` esta creada, y es de el tama&ntilde;o que
      el usuario desea para su visualizaci&oacute;n.
    - In the case the ZBuffer `outDepthmapRef` is not null, the ZBuffer must be
      initialized to the same size of the image inoutViewport.

    POST:
    - `inout_viewport` contiene una representaci&oacute;n visual de la
       escena 3D, tal que corresponde a
       una proyecci&oacute;n 3D a 2D controlada por la c&aacute;mara
       virtual congelada en `sceneSnapshotRef`.

    NOTA: Este algoritmo se inici&oacute; como una modificaci&oacute;n del
          raytracer del curso 6.837 (computaci&oacute;n gr&aacute;fica) de MIT,
          original de Leonard McMillan y Tomas Lozano Perez, pero puede
          considerarse que es una re-escritura y re-estructuraci&oacute;n
          completa de Oscar Chavarro.
    */
    /// BORROW: `inoutViewportRef`, `inQualitySelectionRef`, `sceneSnapshotRef`, `liveReportRef`, `outDepthmapRef`,
    /// `depthEncoderRef`: valid during the call
    private executeInternal(
        inoutViewportRef: RGBImageUncompressed,
        inQualitySelectionRef: RendererConfiguration,
        sceneSnapshotRef: SimpleSceneSnapshot,
        liveReportRef: ProgressMonitor | null,
        outDepthmapRef: ZBuffer | null,
        depthEncoderRef: DepthBufferEncoder | null,
        limx1: number,
        limy1: number,
        limx2: number,
        limy2: number,
    ): void {
        let x: number, y: number;
        let rayo: Ray;
        let color: ColorRgb;
        /// OWN: released at the end of this function
        const outputPixel: RGBPixel = new RGBPixel();
        const bodies: List<SimpleBody> = sceneSnapshotRef.getSimpleBodies();
        SimpleRaytracer.prepareAccelerationStructures(bodies, inQualitySelectionRef);
        // The tables of the snapshot when it was prepared; otherwise, tables of this call
        const scene: PreparedSimpleScene = sceneSnapshotRef.getPreparedScene() ?? new PreparedSimpleScene(bodies);
        /// OWN: released at the end of this function
        const pass: _RenderPass = new _RenderPass(
            scene,
            sceneSnapshotRef.getLights(),
            sceneSnapshotRef.getBackground(),
            SimpleRaytracer.buildRenderContext(inQualitySelectionRef, sceneSnapshotRef.getLights()),
        );
        /// BORROW: result of `ThreadLocal.get`; valid in this function
        const workspaceRef: TraceWorkspace = this.traceWorkspace.get()!;
        const tileGenerator: RasterTileGenerator = new RasterTileGenerator(
            SimpleRaytracer.TILE_STRATEGY,
            inoutViewportRef,
            limx1,
            limy1,
            limx2 - limx1,
            limy2 - limy1,
            SimpleRaytracer.TILE_WORKERS_HINT,
        );
        /// OWN: released at the end of this function
        const pendingTiles: ConcurrentLinkedQueue<RasterTileArea> = new ConcurrentLinkedQueue<RasterTileArea>(
            tileGenerator.getTiles(),
        );
        let tile: RasterTileArea | undefined;
        const raySampler: CameraRaySampler = new CameraRaySampler(sceneSnapshotRef.getCameraSnapshot());

        if (liveReportRef !== null) {
            liveReportRef.begin();
        }
        while ((tile = pendingTiles.poll()) !== undefined) {
            /// BORROW: result of `RasterTileArea.getImage`; valid in this function
            const tileImageRef: Image = tile.getImage();
            const tileX0: number = tile.getStartX();
            const tileY0: number = tile.getStartY();
            const tileX1: number = tileX0 + tile.getWidth();
            const tileY1: number = tileY0 + tile.getHeight();

            for (y = tileY0; y < tileY1; y++) {
                SimpleRaytracer.assertSceneUnmodifiedDuringRender(scene, bodies);
                if (liveReportRef !== null) {
                    liveReportRef.update(0, inoutViewportRef.getYSize(), y);
                }
                for (x = tileX0; x < tileX1; x++) {
                    //- Trazado individual de un rayo --------------------------
                    workspaceRef.getRayQuery().getStatistics().recordPrimaryRay();
                    // Through the pixel center
                    rayo = raySampler.generateRayThroughPosition(x + 0.5, y + 0.5);
                    color = this.followRayPath(rayo, pass, workspaceRef);
                    if (outDepthmapRef !== null && depthEncoderRef !== null) {
                        outDepthmapRef.setZ(
                            x,
                            y,
                            depthEncoderRef.encode(
                                rayo.getOrigin(),
                                rayo.getDirection(),
                                workspaceRef.getNearestHit().getHitDistance(),
                            ),
                        );
                    }
                    //- Exporto el result de color del pixel ----------------
                    // `(byte)` narrowing of a double in Java: truncate towards
                    // zero, then keep the low 8 bits as a signed value.
                    outputPixel.setR((Math.trunc(255 * color.r()) << 24) >> 24);
                    outputPixel.setG((Math.trunc(255 * color.g()) << 24) >> 24);
                    outputPixel.setB((Math.trunc(255 * color.b()) << 24) >> 24);
                    tileImageRef.putPixelRgb(x, y, outputPixel);
                }
            }
        }
        //delete color;
        //delete ray;
        // The counts of this thread reach the totals once per call
        RaytraceStatistics.merge(workspaceRef.getRayQuery().getStatistics());

        if (liveReportRef !== null) {
            liveReportRef.end();
        }
    }
}
