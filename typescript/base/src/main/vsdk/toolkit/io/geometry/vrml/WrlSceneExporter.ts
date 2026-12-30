import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { AffinePlacementStatus } from "../../../environment/scene/AffinePlacementStatus.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { Background } from "../../../environment/background/Background.js";
import { Camera } from "../../../environment/camera/Camera.js";
import { ColorRgb } from "../../../common/color/ColorRgb.js";
import { DirectionalLight } from "../../../environment/light/DirectionalLight.js";
import type { Geometry } from "../../../environment/geometry/Geometry.js";
import type { Image } from "../../../media/image/Image.js";
import type { Light } from "../../../environment/light/Light.js";
import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { PointCloud } from "../../../environment/geometry/point/PointCloud.js";
import { PointLight } from "../../../environment/light/PointLight.js";
import { PolylineSet } from "../../../environment/geometry/curve/PolylineSet.js";
import { RGBAImageUncompressed } from "../../../media/image/RGBAImageUncompressed.js";
import { RGBAPixel } from "../../../media/image/RGBAPixel.js";
import { RGBPixel } from "../../../media/image/RGBPixel.js";
import { SimpleBackground } from "../../../environment/background/SimpleBackground.js";
import type { SimpleBody } from "../../../environment/scene/SimpleBody.js";
import type { SimpleMaterial } from "../../../environment/material/SimpleMaterial.js";
import type { SimpleScene } from "../../../environment/scene/SimpleScene.js";
import { SpotLight } from "../../../environment/light/SpotLight.js";
import { StringBuilder } from "../../../../../java/lang/StringBuilder.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { WrlCameraMapping } from "./WrlCameraMapping.js";
import { WrlDiagnostic } from "./WrlDiagnostic.js";
import { WrlDiagnosticSeverity } from "./WrlDiagnostic.js";
import { WrlDocument } from "./WrlDocument.js";
import type { WrlExportConfiguration } from "./WrlExportConfiguration.js";
import { WrlFieldTypeId } from "./WrlFieldTypeId.js";
import { WrlFieldValue } from "./WrlFieldValue.js";
import type { WrlNode } from "./WrlNode.js";
import type { WrlPrototype } from "./WrlPrototype.js";
import type { WrlRoute } from "./WrlRoute.js";
import { WrlStatement } from "./WrlStatement.js";
import { WrlTransformDecomposition } from "./WrlTransformDecomposition.js";
import { _WrlGeometryNodeExporter } from "./_WrlGeometryNodeExporter.js";
import { _WrlNodeBuilder } from "./_WrlNodeBuilder.js";

//= Names =====================================================================
//= Bindable nodes ============================================================
//= Lights ====================================================================
//= Bodies ====================================================================

/**
`SimpleScene` to `WrlDocument`, the inverse of `WrlSceneImporter`
(VRML 97 clause 6; plan section 7):

- a `WorldInfo` and a `NavigationInfo` when the configuration has them;
- the active background as a `Background`;
- the cameras as `Viewpoint`s, the active one first (it is the bound one);
- the lights as `PointLight`, `SpotLight` and `DirectionalLight`;
- one `Transform` per body, with a `Shape` of its geometry
(`_WrlGeometryNodeExporter`), its material and its texture. A geometry,
material or texture of several bodies is written once and then used
again (`USE`).

The placement of a body becomes the fields of its Transform
(`WrlTransformDecomposition`). A placement with a reflection cannot be
written that way: the geometry is written already placed.

What the document cannot keep is reported as warnings, without a line.
*/
export class WrlSceneExporter {
    private static readonly PROPORTION_TOLERANCE: number = 1e-12;

    private static readonly KEYWORDS: (string | null)[] = [
        "DEF",
        "EXTERNPROTO",
        "FALSE",
        "IS",
        "NULL",
        "PROTO",
        "ROUTE",
        "TO",
        "TRUE",
        "USE",
        "eventIn",
        "eventOut",
        "exposedField",
        "field",
        null,
    ];

    private configuration: WrlExportConfiguration;

    /// BORROW: list of the caller, where the problems are added; may be null
    private diagnosticsRef: ArrayList<WrlDiagnostic>;

    /// OWN: elements handed by `exportScene` to the new `WrlDocument`, which owns them
    private nodes: ArrayList<WrlNode>;

    private statements: ArrayList<WrlStatement>;

    private geometryExporter: _WrlGeometryNodeExporter;

    /// ARENA: node of the `nodes` list; released with the exported document; may be null
    private geometryNodes: Map<Geometry, WrlNode | null>;

    private geometryLocals: Map<Geometry, Matrix4x4d>;

    /// ARENA: node of the `nodes` list; released with the exported document; may be null
    private materialNodes: Map<SimpleMaterial, WrlNode | null>;

    /// ARENA: node of the `nodes` list; released with the exported document
    private textureNodes: Map<Image, WrlNode>;

    /// BORROW: `inDiagnosticsRef`: list of the caller, where the problems are added; may be null
    private constructor(inConfiguration: WrlExportConfiguration, inDiagnosticsRef: ArrayList<WrlDiagnostic>) {
        this.configuration = inConfiguration;
        this.diagnosticsRef = inDiagnosticsRef;
        this.nodes = new ArrayList<WrlNode>();
        this.statements = new ArrayList<WrlStatement>();
        this.geometryExporter = new _WrlGeometryNodeExporter(inConfiguration.isOmittingDefaults(), this.nodes);
        this.geometryNodes = new Map<Geometry, WrlNode | null>();
        this.geometryLocals = new Map<Geometry, Matrix4x4d>();
        this.materialNodes = new Map<SimpleMaterial, WrlNode | null>();
        this.textureNodes = new Map<Image, WrlNode>();
    }

    private report(message: string): void {
        if (this.diagnosticsRef !== null) {
            this.diagnosticsRef.add(new WrlDiagnostic(WrlDiagnosticSeverity.WRL_WARNING, 0, message));
        }
    }

    /// ARENA: `nodeRef`: node of the `nodes` list; released with the exported document; may be null
    private addRoot(nodeRef: WrlNode): void {
        if (nodeRef !== null) {
            this.statements.add(WrlStatement.ofNode(nodeRef));
        }
    }

    private getToFile(): Matrix4x4d {
        return this.configuration.isZUpToYUp() ? WrlSceneExporter.getZUpToYUp() : new Matrix4x4d();
    }

    private exportWorldInfo(): void {
        if (this.configuration.getTitle().length === 0 && this.configuration.getInfo().size() === 0) {
            return;
        }
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("WorldInfo", this.configuration.isOmittingDefaults());
        builder.addStrings("info", this.configuration.getInfo());
        builder.addString("title", this.configuration.getTitle());
        this.addRoot(builder.build(this.nodes));
    }

    private exportNavigationInfo(): void {
        if (this.configuration.getNavigationTypes().size() === 0) {
            return;
        }
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("NavigationInfo", this.configuration.isOmittingDefaults());
        builder.addBoolean("headlight", this.configuration.isHeadlight());
        builder.addStrings("type", this.configuration.getNavigationTypes());
        this.addRoot(builder.build(this.nodes));
    }

    /// BORROW: `backgroundRef`: valid during the call
    private exportBackground(backgroundRef: Background): void {
        if (backgroundRef === null) {
            return;
        }
        /// BORROW: parameter `backgroundRef`; valid in this function
        let simpleRef: SimpleBackground | null =
            backgroundRef instanceof SimpleBackground ? (backgroundRef as SimpleBackground) : null;
        if (simpleRef === null) {
            this.report(String("only a SimpleBackground is written: the active background is left out"));
            return;
        }
        let color: ColorRgb = simpleRef.colorInDireccion(new Vector3Dd(0, 0, 1));
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Background", this.configuration.isOmittingDefaults());
        builder.addVector("skyColor", new Vector3Dd(color.r(), color.g(), color.b()));
        this.addRoot(builder.build(this.nodes));
    }

    /// BORROW: `cameraRef`: valid during the call
    private exportViewpoint(cameraRef: Camera): void {
        if (cameraRef.getProjectionMode() === Camera.PROJECTION_MODE_ORTHOGONAL) {
            this.report(
                String("VRML 97 has no orthographic Viewpoint: camera ") +
                    cameraRef.getName() +
                    " is written as a perspective one",
            );
        }
        let position: Vector3Dd[] = [new Vector3Dd()];
        let axis: Vector3Dd[] = [new Vector3Dd()];
        let angle: Float64Array = new Float64Array([0]);
        let fieldOfView: Float64Array = new Float64Array([0]);
        WrlCameraMapping.computeViewpoint(cameraRef, this.getToFile(), position, axis, angle, fieldOfView);
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Viewpoint", this.configuration.isOmittingDefaults());
        builder.addString("description", cameraRef.getName()!);
        builder.addNumber("fieldOfView", fieldOfView[0]!);
        builder.addRotation("orientation", axis[0]!, angle[0]!);
        builder.addVector("position", position[0]!);
        this.addRoot(builder.build(this.nodes));
    }

    /// BORROW: `lightRef`: valid during the call
    private exportLight(lightRef: Light): void {
        /// BORROW: parameter `lightRef`; valid in this function
        let directionalRef: DirectionalLight | null =
            lightRef instanceof DirectionalLight ? (lightRef as DirectionalLight) : null;
        /// BORROW: parameter `lightRef`; valid in this function
        let pointRef: PointLight | null = lightRef instanceof PointLight ? (lightRef as PointLight) : null;
        /// BORROW: parameter `lightRef`; valid in this function
        let spotRef: SpotLight | null = lightRef instanceof SpotLight ? (lightRef as SpotLight) : null;
        if (directionalRef === null && pointRef === null && spotRef === null) {
            this.report(String("light ") + lightRef.getName() + " has no VRML node and is left out");
            return;
        }
        let colorOut: ColorRgb[] = [new ColorRgb()];
        let intensityOut: Float64Array = new Float64Array([0]);
        WrlSceneExporter.splitEmission(lightRef.getEmission(), colorOut, intensityOut);
        let color: ColorRgb = colorOut[0]!;
        let intensity: number = intensityOut[0]!;
        if (intensity > 1.0) {
            this.report(String("light ") + lightRef.getName() + " has an intensity above 1, outside the VRML range");
        }
        let toFile: Matrix4x4d = this.getToFile();
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder(
            directionalRef !== null ? "DirectionalLight" : pointRef !== null ? "PointLight" : "SpotLight",
            this.configuration.isOmittingDefaults(),
        );
        builder.setDefName(WrlSceneExporter.identifierOf(lightRef.getName()!));
        builder.addVector("color", new Vector3Dd(color.r(), color.g(), color.b()));
        builder.addNumber("intensity", intensity);
        if (directionalRef !== null) {
            // A DirectionalLight keeps its direction as its position
            builder.addVector("direction", toFile.withoutTranslation().multiply(lightRef.getPosition()));
        } else {
            builder.addVector("location", toFile.multiply(lightRef.getPosition()));
        }
        if (spotRef !== null) {
            // As WrlSceneImporter: the radius is the cosine of the beam width, the falloff the one of the cut off angle
            if (spotRef.getCoefficient() !== 0.0) {
                this.report(String("the exponent of SpotLight ") + lightRef.getName() + " is left out");
            }
            let radius: number = JavaMath.max(-1.0, JavaMath.min(1.0, spotRef.getRadius()));
            let falloff: number = JavaMath.max(-1.0, JavaMath.min(1.0, spotRef.getFalloff()));
            builder.addNumber("beamWidth", JavaMath.acos(radius));
            builder.addNumber("cutOffAngle", JavaMath.acos(falloff));
            builder.addVector(
                "direction",
                toFile.withoutTranslation().multiply(spotRef.getPointsAt().subtract(spotRef.getPosition())),
            );
        }
        this.addRoot(builder.build(this.nodes));
    }

    /// BORROW: `bodyRef`: valid during the call
    private exportBody(bodyRef: SimpleBody): void {
        /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
        let geometryRef: Geometry | null = bodyRef.getGeometry();
        let name: string = bodyRef.getName();
        if (geometryRef === null) {
            this.report(String("body ") + name + " has no geometry and is left out");
            return;
        }
        let forward: Matrix4x4d[] = [new Matrix4x4d()];
        let inverse: Matrix4x4d[] = [new Matrix4x4d()];
        if (bodyRef.queryAffinePlacement(forward, inverse) !== AffinePlacementStatus.Valid) {
            this.report(String("body ") + name + " has no valid placement and is left out");
            return;
        }
        let placement: Matrix4x4d = this.getToFile().multiply(forward[0]!);

        let known: boolean = this.geometryNodes.has(geometryRef);
        /// ARENA: node of the `nodes` list; released with the exported document; may be null
        let geometryNodeRef: WrlNode | null = this.geometryNodes.get(geometryRef) ?? null;
        let local: Matrix4x4d = new Matrix4x4d();
        if (!known) {
            let losses: ArrayList<string> = new ArrayList<string>();
            let localOut: Matrix4x4d[] = [local];
            geometryNodeRef = this.geometryExporter.exportGeometry(geometryRef, localOut, losses);
            local = localOut[0]!;
            for (let i: number = 0; i < losses.size(); i++) {
                this.report(String("body ") + name + ": " + losses.get(i));
            }
            this.geometryNodes.set(geometryRef, geometryNodeRef!);
            this.geometryLocals.set(geometryRef, local);
        } else {
            local = this.geometryLocals.get(geometryRef)!;
        }
        if (geometryNodeRef === null) {
            return;
        }

        // The Shape is placed by the body placement after the inverse of the convention map of its node
        let transform: WrlTransformDecomposition = new WrlTransformDecomposition(placement.multiply(local.inverse()));
        if (!transform.isWritable()) {
            this.report(
                String("body ") +
                    name +
                    " has a placement with a reflection, which a Transform cannot " +
                    "give: its geometry is written already placed",
            );
            geometryNodeRef = this.geometryExporter.exportPlaced(geometryRef, placement);
            if (geometryNodeRef === null) {
                return;
            }
        }

        let linesOrPoints: boolean =
            (geometryRef instanceof PolylineSet ? (geometryRef as PolylineSet) : null) !== null ||
            (geometryRef instanceof PointCloud ? (geometryRef as PointCloud) : null) !== null;
        let shape: _WrlNodeBuilder = new _WrlNodeBuilder("Shape", this.configuration.isOmittingDefaults());
        shape.setDefName(WrlSceneExporter.identifierOf(name));
        shape.addNode("appearance", this.appearanceOf(bodyRef, linesOrPoints)!);
        shape.addNode("geometry", geometryNodeRef);
        /// ARENA: node of the `nodes` list; released with the exported document
        let shapeNodeRef: WrlNode = shape.build(this.nodes);
        if (!transform.isWritable()) {
            this.addRoot(shapeNodeRef);
            return;
        }
        let children: ArrayList<WrlNode> = new ArrayList<WrlNode>();
        children.add(shapeNodeRef);
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Transform", this.configuration.isOmittingDefaults());
        builder.addNodes("children", children);
        builder.addRotation("rotation", transform.getRotationAxis(), transform.getRotationAngle());
        builder.addVector("scale", transform.getScale());
        builder.addRotation(
            "scaleOrientation",
            transform.getScaleOrientationAxis(),
            transform.getScaleOrientationAngle(),
        );
        builder.addVector("translation", transform.getTranslation());
        this.addRoot(builder.build(this.nodes));
    }

    /// BORROW: `bodyRef`: valid during the call
    /// ARENA (return): node of the `nodes` list; released with the exported document; may be null
    private appearanceOf(bodyRef: SimpleBody, linesOrPoints: boolean): WrlNode | null {
        /// ARENA: node of the `nodes` list; released with the exported document; may be null
        let materialRef: WrlNode | null = this.materialOf(bodyRef.getMaterial()!, linesOrPoints);
        /// ARENA: node of the `nodes` list; released with the exported document; may be null
        let textureRef: WrlNode | null = bodyRef.getTexture() === null ? null : this.textureOf(bodyRef.getTexture()!);
        if (materialRef === null && textureRef === null) {
            return null;
        }
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Appearance", this.configuration.isOmittingDefaults());
        builder.addNode("material", materialRef!);
        builder.addNode("texture", textureRef!);
        return builder.build(this.nodes);
    }

    /**
    The inverse of `WrlSceneImporter.importMaterial`. The material that a
    Shape without Material gives (unlit white: black but for its emission)
    is written as no Material. Lines and points take only the emission.
    */
    /// BORROW: `materialRef`: material of a body of the scene, or null; also a key of `materialNodes` during the export
    /// ARENA (return): node of the `nodes` list; released with the exported document; null for no Material
    private materialOf(materialRef: SimpleMaterial, linesOrPoints: boolean): WrlNode | null {
        if (materialRef === null) {
            return null;
        }
        if (this.materialNodes.has(materialRef)) {
            return this.materialNodes.get(materialRef) ?? null;
        }
        let ambient: ColorRgb = materialRef.getAmbient();
        let diffuse: ColorRgb = materialRef.getDiffuse();
        let specular: ColorRgb = materialRef.getSpecular();
        let emission: ColorRgb = materialRef.getEmission();
        let name: string = materialRef.getName();
        let black: boolean =
            ambient.r() === 0.0 &&
            ambient.g() === 0.0 &&
            ambient.b() === 0.0 &&
            diffuse.r() === 0.0 &&
            diffuse.g() === 0.0 &&
            diffuse.b() === 0.0 &&
            specular.r() === 0.0 &&
            specular.g() === 0.0 &&
            specular.b() === 0.0;
        if (
            black &&
            emission.r() === 1.0 &&
            emission.g() === 1.0 &&
            emission.b() === 1.0 &&
            materialRef.getOpacity() === 1.0
        ) {
            this.materialNodes.set(materialRef, null);
            return null;
        }

        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Material", this.configuration.isOmittingDefaults());
        builder.setDefName(WrlSceneExporter.identifierOf(name));
        builder.addVector("emissiveColor", new Vector3Dd(emission.r(), emission.g(), emission.b()));
        builder.addNumber("transparency", 1.0 - materialRef.getOpacity());
        if (!linesOrPoints) {
            // ambient = ambientIntensity x diffuseColor (4.14.4)
            let diffuseSum: number = diffuse.r() + diffuse.g() + diffuse.b();
            let ratio: number = diffuseSum > 0.0 ? (ambient.r() + ambient.g() + ambient.b()) / diffuseSum : 0.0;
            let tolerance: number = WrlSceneExporter.PROPORTION_TOLERANCE * JavaMath.max(1.0, diffuseSum);
            if (
                JavaMath.abs(ambient.r() - ratio * diffuse.r()) > tolerance ||
                JavaMath.abs(ambient.g() - ratio * diffuse.g()) > tolerance ||
                JavaMath.abs(ambient.b() - ratio * diffuse.b()) > tolerance
            ) {
                this.report(
                    String("material ") +
                        name +
                        ": the ambient color is not a multiple of the diffuse " +
                        "color, so ambientIntensity is their mean ratio",
                );
            }
            if (ratio > 1.0) {
                this.report(String("material ") + name + ": ambientIntensity above 1 is written as 1");
                ratio = 1.0;
            }
            let shininess: number = materialRef.getPhongExponent() / 128.0;
            if (shininess > 1.0) {
                this.report(String("material ") + name + ": a Phong exponent above 128 is written as 128");
                shininess = 1.0;
            }
            builder.addNumber("ambientIntensity", ratio);
            builder.addVector("diffuseColor", new Vector3Dd(diffuse.r(), diffuse.g(), diffuse.b()));
            builder.addNumber("shininess", shininess);
            builder.addVector("specularColor", new Vector3Dd(specular.r(), specular.g(), specular.b()));
            let transmittance: ColorRgb = materialRef.getTransmittance();
            if (
                materialRef.getReflectionCoefficient() !== 0.0 ||
                materialRef.getRefractionCoefficient() !== 0.0 ||
                transmittance.r() !== 0.0 ||
                transmittance.g() !== 0.0 ||
                transmittance.b() !== 0.0
            ) {
                this.report(String("material ") + name + ": reflection, refraction and transmittance are left out");
            }
        }
        /// ARENA: node of the `nodes` list; released with the exported document
        let nodeRef: WrlNode = builder.build(this.nodes);
        this.materialNodes.set(materialRef, nodeRef);
        return nodeRef;
    }

    /**
    A PixelTexture (6.33, 5.5): its rows from the bottom one (the last row of a VITRAL image), as `WrlSceneImporter::importTexture` reads them
    */
    /// BORROW: `imageRef`: texture of a body of the scene; also a key of `textureNodes` during the export
    /// ARENA (return): node of the `nodes` list; released with the exported document
    private textureOf(imageRef: Image): WrlNode {
        if (this.textureNodes.has(imageRef)) {
            return this.textureNodes.get(imageRef)!;
        }
        /// BORROW: parameter `imageRef`; valid in this function
        let rgbaRef: RGBAImageUncompressed | null =
            imageRef instanceof RGBAImageUncompressed ? (imageRef as RGBAImageUncompressed) : null;
        let width: number = imageRef.getXSize();
        let height: number = imageRef.getYSize();
        let values: ArrayList<number> = new ArrayList<number>();
        values.add(width);
        values.add(height);
        values.add(rgbaRef !== null ? 4.0 : 3.0);
        for (let y: number = height - 1; y >= 0; y--) {
            for (let x: number = 0; x < width; x++) {
                let r: number,
                    g: number,
                    b: number,
                    a: number = 0;
                if (rgbaRef !== null) {
                    let pixel: RGBAPixel = new RGBAPixel();
                    rgbaRef.getPixelRgba(x, y, pixel);
                    r = pixel.getR() & 0xff;
                    g = pixel.getG() & 0xff;
                    b = pixel.getB() & 0xff;
                    a = pixel.getA() & 0xff;
                    values.add(((r * 256.0 + g) * 256.0 + b) * 256.0 + a);
                } else {
                    let pixel: RGBPixel = new RGBPixel();
                    imageRef.getPixelRgb(x, y, pixel);
                    r = pixel.getR() & 0xff;
                    g = pixel.getG() & 0xff;
                    b = pixel.getB() & 0xff;
                    values.add((r * 256.0 + g) * 256.0 + b);
                }
            }
        }
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("PixelTexture", this.configuration.isOmittingDefaults());
        builder.addValue("image", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_SFIMAGE, values));
        /// ARENA: node of the `nodes` list; released with the exported document
        let nodeRef: WrlNode = builder.build(this.nodes);
        this.textureNodes.set(imageRef, nodeRef);
        return nodeRef;
    }

    /**
    A VRML light has a color and an intensity (6.33): the intensity is the largest component of the emission
    */
    /// BORROW: `colorRef`, `intensityRef`: valid during the call
    private static splitEmission(emission: ColorRgb, colorRef: ColorRgb[], intensityRef: Float64Array): void {
        let largest: number = JavaMath.max(emission.r(), JavaMath.max(emission.g(), emission.b()));
        if (largest > 0.0) {
            colorRef[0] = new ColorRgb(emission.r() / largest, emission.g() / largest, emission.b() / largest);
            intensityRef[0] = largest;
        } else {
            colorRef[0] = new ColorRgb(1, 1, 1);
            intensityRef[0] = 0.0;
        }
    }

    /**
    IdRestChars of Annex A.3: any character but 0x00-0x20 " # ' , . [ \ ] { } and 0x7f
    */
    private static isIdCharacter(c: string): boolean {
        // A Java char is never negative: the C++ port reads its UTF-8 bytes
        // as unsigned
        let code: number = c.charCodeAt(0);
        if (code <= 0x20 || code === 0x7f) {
            return false;
        }
        switch (c) {
            case '"':
            case "#":
            case "'":
            case ",":
            case ".":
            case "[":
            case "\\":
            case "]":
            case "{":
            case "}":
                return false;
            default:
                return true;
        }
    }

    /**
    @param diagnosticsRef where losses are added; may be nullptr
    @return a new document, owned by the caller
    */
    /// BORROW: `diagnosticsRef`: list of the caller, where the problems are added; may be null
    /// OWN (return): new object; the caller owns it
    public static exportScene(
        scene: SimpleScene,
        configuration: WrlExportConfiguration,
        diagnosticsRef: ArrayList<WrlDiagnostic>,
    ): WrlDocument | null {
        let exporter: WrlSceneExporter = new WrlSceneExporter(configuration, diagnosticsRef);
        exporter.exportWorldInfo();
        exporter.exportNavigationInfo();
        // The active elements of the scene, if their indexes are in range
        let backgrounds: ArrayList<Background> = scene.getBackgrounds();
        let background: number = scene.getActiveBackgroundIndex();
        if (background >= 0 && background < backgrounds.size()) {
            exporter.exportBackground(backgrounds.get(background));
        }

        // The first Viewpoint is the bound one (4.6.10)
        let cameras: ArrayList<Camera> = scene.getCameras();
        let camera: number = scene.getActiveCameraIndex();
        /// BORROW: element of `cameras`; valid in this function
        let activeRef: Camera | null = camera >= 0 && camera < cameras.size() ? cameras.get(camera) : null;
        if (activeRef !== null) {
            exporter.exportViewpoint(activeRef);
        }
        for (let i: number = 0; i < cameras.size(); i++) {
            if (cameras.get(i) !== activeRef) {
                exporter.exportViewpoint(cameras.get(i));
            }
        }
        for (let i: number = 0; i < scene.getLights().size(); i++) {
            exporter.exportLight(scene.getLights().get(i));
        }
        for (let i: number = 0; i < scene.getSimpleBodies().size(); i++) {
            exporter.exportBody(scene.getSimpleBodies().get(i));
        }
        return new WrlDocument(
            "",
            exporter.statements,
            exporter.nodes,
            new ArrayList<WrlPrototype>(),
            new ArrayList<WrlRoute>(),
        );
    }

    /**
    From VITRAL coordinates (Z up) to VRML ones (Y up): -90 degrees about X, exactly
    */
    public static getZUpToYUp(): Matrix4x4d {
        let values: Float64Array[] = [
            new Float64Array([1, 0, 0, 0]),
            new Float64Array([0, 0, 1, 0]),
            new Float64Array([0, -1, 0, 0]),
            new Float64Array([0, 0, 0, 1]),
        ];
        return new Matrix4x4d(values.map((row) => Array.from(row)));
    }

    /**
    A name as a VRML identifier (Annex A.3): characters that cannot be in
    one become '_', a leading digit, '+' or '-' gets a '_' before it, and
    a keyword one after it.
    */
    public static identifierOf(name: string): string {
        if (name.length === 0) {
            return name;
        }
        let text: StringBuilder = new StringBuilder();
        let first: string = name.charAt(0);
        if ((first >= "0" && first <= "9") || first === "+" || first === "-") {
            text.append("_");
        }
        for (let i: number = 0; i < name.length; i++) {
            let c: string = name.charAt(i);
            text.append(WrlSceneExporter.isIdCharacter(c) ? c : "_");
        }
        let identifier: string = text.toString();
        for (let i: number = 0; WrlSceneExporter.KEYWORDS[i] !== null; i++) {
            if (identifier === WrlSceneExporter.KEYWORDS[i]) {
                return identifier + "_";
            }
        }
        return identifier;
    }
}
