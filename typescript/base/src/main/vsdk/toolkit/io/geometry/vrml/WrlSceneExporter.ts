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
import { Matrix4x4d } from "../../../common/linealAlgebra/Matrix4x4d.js";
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
import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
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

    private diagnostics: ArrayList<WrlDiagnostic>;

    private nodes: ArrayList<WrlNode>;

    private statements: ArrayList<WrlStatement>;

    private geometryExporter: _WrlGeometryNodeExporter;

    private geometryNodes: Map<Geometry, WrlNode | null>;

    private geometryLocals: Map<Geometry, Matrix4x4d>;

    private materialNodes: Map<SimpleMaterial, WrlNode | null>;

    private textureNodes: Map<Image, WrlNode>;

    private constructor(inConfiguration: WrlExportConfiguration, inDiagnostics: ArrayList<WrlDiagnostic>) {
        this.configuration = inConfiguration;
        this.diagnostics = inDiagnostics;
        this.nodes = new ArrayList<WrlNode>();
        this.statements = new ArrayList<WrlStatement>();
        this.geometryExporter = new _WrlGeometryNodeExporter(inConfiguration.isOmittingDefaults(), this.nodes);
        this.geometryNodes = new Map<Geometry, WrlNode | null>();
        this.geometryLocals = new Map<Geometry, Matrix4x4d>();
        this.materialNodes = new Map<SimpleMaterial, WrlNode | null>();
        this.textureNodes = new Map<Image, WrlNode>();
    }

    private report(message: string): void {
        if (this.diagnostics !== null) {
            this.diagnostics.add(new WrlDiagnostic(WrlDiagnosticSeverity.WRL_WARNING, 0, message));
        }
    }

    private addRoot(node: WrlNode): void {
        if (node !== null) {
            this.statements.add(WrlStatement.ofNode(node));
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

    private exportBackground(background: Background): void {
        if (background === null) {
            return;
        }
        let simple: SimpleBackground | null =
            background instanceof SimpleBackground ? (background as SimpleBackground) : null;
        if (simple === null) {
            this.report(String("only a SimpleBackground is written: the active background is left out"));
            return;
        }
        let color: ColorRgb = simple.colorInDireccion(new Vector3Dd(0, 0, 1));
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Background", this.configuration.isOmittingDefaults());
        builder.addVector("skyColor", new Vector3Dd(color.r(), color.g(), color.b()));
        this.addRoot(builder.build(this.nodes));
    }

    private exportViewpoint(camera: Camera): void {
        if (camera.getProjectionMode() === Camera.PROJECTION_MODE_ORTHOGONAL) {
            this.report(
                String("VRML 97 has no orthographic Viewpoint: camera ") +
                    camera.getName() +
                    " is written as a perspective one",
            );
        }
        let position: Vector3Dd[] = [new Vector3Dd()];
        let axis: Vector3Dd[] = [new Vector3Dd()];
        let angle: Float64Array = new Float64Array([0]);
        let fieldOfView: Float64Array = new Float64Array([0]);
        WrlCameraMapping.computeViewpoint(camera, this.getToFile(), position, axis, angle, fieldOfView);
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Viewpoint", this.configuration.isOmittingDefaults());
        builder.addString("description", camera.getName()!);
        builder.addNumber("fieldOfView", fieldOfView[0]!);
        builder.addRotation("orientation", axis[0]!, angle[0]!);
        builder.addVector("position", position[0]!);
        this.addRoot(builder.build(this.nodes));
    }

    private exportLight(light: Light): void {
        let directional: DirectionalLight | null =
            light instanceof DirectionalLight ? (light as DirectionalLight) : null;
        let point: PointLight | null = light instanceof PointLight ? (light as PointLight) : null;
        let spot: SpotLight | null = light instanceof SpotLight ? (light as SpotLight) : null;
        if (directional === null && point === null && spot === null) {
            this.report(String("light ") + light.getName() + " has no VRML node and is left out");
            return;
        }
        let colorOut: ColorRgb[] = [new ColorRgb()];
        let intensityOut: Float64Array = new Float64Array([0]);
        WrlSceneExporter.splitEmission(light.getEmission(), colorOut, intensityOut);
        let color: ColorRgb = colorOut[0]!;
        let intensity: number = intensityOut[0]!;
        if (intensity > 1.0) {
            this.report(String("light ") + light.getName() + " has an intensity above 1, outside the VRML range");
        }
        let toFile: Matrix4x4d = this.getToFile();
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder(
            directional !== null ? "DirectionalLight" : point !== null ? "PointLight" : "SpotLight",
            this.configuration.isOmittingDefaults(),
        );
        builder.setDefName(WrlSceneExporter.identifierOf(light.getName()!));
        builder.addVector("color", new Vector3Dd(color.r(), color.g(), color.b()));
        builder.addNumber("intensity", intensity);
        if (directional !== null) {
            // A DirectionalLight keeps its direction as its position
            builder.addVector("direction", toFile.withoutTranslation().multiply(light.getPosition()));
        } else {
            builder.addVector("location", toFile.multiply(light.getPosition()));
        }
        if (spot !== null) {
            // As WrlSceneImporter: the radius is the cosine of the beam width, the falloff the one of the cut off angle
            if (spot.getCoefficient() !== 0.0) {
                this.report(String("the exponent of SpotLight ") + light.getName() + " is left out");
            }
            let radius: number = JavaMath.max(-1.0, JavaMath.min(1.0, spot.getRadius()));
            let falloff: number = JavaMath.max(-1.0, JavaMath.min(1.0, spot.getFalloff()));
            builder.addNumber("beamWidth", JavaMath.acos(radius));
            builder.addNumber("cutOffAngle", JavaMath.acos(falloff));
            builder.addVector(
                "direction",
                toFile.withoutTranslation().multiply(spot.getPointsAt().subtract(spot.getPosition())),
            );
        }
        this.addRoot(builder.build(this.nodes));
    }

    private exportBody(body: SimpleBody): void {
        let geometry: Geometry | null = body.getGeometry();
        let name: string = body.getName();
        if (geometry === null) {
            this.report(String("body ") + name + " has no geometry and is left out");
            return;
        }
        let forward: Matrix4x4d[] = [new Matrix4x4d()];
        let inverse: Matrix4x4d[] = [new Matrix4x4d()];
        if (body.queryAffinePlacement(forward, inverse) !== AffinePlacementStatus.Valid) {
            this.report(String("body ") + name + " has no valid placement and is left out");
            return;
        }
        let placement: Matrix4x4d = this.getToFile().multiply(forward[0]!);

        let known: boolean = this.geometryNodes.has(geometry);
        let geometryNode: WrlNode | null = this.geometryNodes.get(geometry) ?? null;
        let local: Matrix4x4d = new Matrix4x4d();
        if (!known) {
            let losses: ArrayList<string> = new ArrayList<string>();
            let localOut: Matrix4x4d[] = [local];
            geometryNode = this.geometryExporter.exportGeometry(geometry, localOut, losses);
            local = localOut[0]!;
            for (let i: number = 0; i < losses.size(); i++) {
                this.report(String("body ") + name + ": " + losses.get(i));
            }
            this.geometryNodes.set(geometry, geometryNode!);
            this.geometryLocals.set(geometry, local);
        } else {
            local = this.geometryLocals.get(geometry)!;
        }
        if (geometryNode === null) {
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
            geometryNode = this.geometryExporter.exportPlaced(geometry, placement);
            if (geometryNode === null) {
                return;
            }
        }

        let linesOrPoints: boolean =
            (geometry instanceof PolylineSet ? (geometry as PolylineSet) : null) !== null ||
            (geometry instanceof PointCloud ? (geometry as PointCloud) : null) !== null;
        let shape: _WrlNodeBuilder = new _WrlNodeBuilder("Shape", this.configuration.isOmittingDefaults());
        shape.setDefName(WrlSceneExporter.identifierOf(name));
        shape.addNode("appearance", this.appearanceOf(body, linesOrPoints)!);
        shape.addNode("geometry", geometryNode);
        let shapeNode: WrlNode = shape.build(this.nodes);
        if (!transform.isWritable()) {
            this.addRoot(shapeNode);
            return;
        }
        let children: ArrayList<WrlNode> = new ArrayList<WrlNode>();
        children.add(shapeNode);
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

    private appearanceOf(body: SimpleBody, linesOrPoints: boolean): WrlNode | null {
        let material: WrlNode | null = this.materialOf(body.getMaterial()!, linesOrPoints);
        let texture: WrlNode | null = body.getTexture() === null ? null : this.textureOf(body.getTexture()!);
        if (material === null && texture === null) {
            return null;
        }
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Appearance", this.configuration.isOmittingDefaults());
        builder.addNode("material", material!);
        builder.addNode("texture", texture!);
        return builder.build(this.nodes);
    }

    /**
    The inverse of `WrlSceneImporter.importMaterial`. The material that a
    Shape without Material gives (unlit white: black but for its emission)
    is written as no Material. Lines and points take only the emission.
    */
    private materialOf(material: SimpleMaterial, linesOrPoints: boolean): WrlNode | null {
        if (material === null) {
            return null;
        }
        if (this.materialNodes.has(material)) {
            return this.materialNodes.get(material) ?? null;
        }
        let ambient: ColorRgb = material.getAmbient();
        let diffuse: ColorRgb = material.getDiffuse();
        let specular: ColorRgb = material.getSpecular();
        let emission: ColorRgb = material.getEmission();
        let name: string = material.getName();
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
            material.getOpacity() === 1.0
        ) {
            this.materialNodes.set(material, null);
            return null;
        }

        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Material", this.configuration.isOmittingDefaults());
        builder.setDefName(WrlSceneExporter.identifierOf(name));
        builder.addVector("emissiveColor", new Vector3Dd(emission.r(), emission.g(), emission.b()));
        builder.addNumber("transparency", 1.0 - material.getOpacity());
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
            let shininess: number = material.getPhongExponent() / 128.0;
            if (shininess > 1.0) {
                this.report(String("material ") + name + ": a Phong exponent above 128 is written as 128");
                shininess = 1.0;
            }
            builder.addNumber("ambientIntensity", ratio);
            builder.addVector("diffuseColor", new Vector3Dd(diffuse.r(), diffuse.g(), diffuse.b()));
            builder.addNumber("shininess", shininess);
            builder.addVector("specularColor", new Vector3Dd(specular.r(), specular.g(), specular.b()));
            let transmittance: ColorRgb = material.getTransmittance();
            if (
                material.getReflectionCoefficient() !== 0.0 ||
                material.getRefractionCoefficient() !== 0.0 ||
                transmittance.r() !== 0.0 ||
                transmittance.g() !== 0.0 ||
                transmittance.b() !== 0.0
            ) {
                this.report(String("material ") + name + ": reflection, refraction and transmittance are left out");
            }
        }
        let node: WrlNode = builder.build(this.nodes);
        this.materialNodes.set(material, node);
        return node;
    }

    /**
    A PixelTexture (6.33, 5.5): its rows from the bottom one (the last row of a VITRAL image), as `WrlSceneImporter::importTexture` reads them
    */
    private textureOf(image: Image): WrlNode {
        if (this.textureNodes.has(image)) {
            return this.textureNodes.get(image)!;
        }
        let rgba: RGBAImageUncompressed | null =
            image instanceof RGBAImageUncompressed ? (image as RGBAImageUncompressed) : null;
        let width: number = image.getXSize();
        let height: number = image.getYSize();
        let values: ArrayList<number> = new ArrayList<number>();
        values.add(width);
        values.add(height);
        values.add(rgba !== null ? 4.0 : 3.0);
        for (let y: number = height - 1; y >= 0; y--) {
            for (let x: number = 0; x < width; x++) {
                let r: number,
                    g: number,
                    b: number,
                    a: number = 0;
                if (rgba !== null) {
                    let pixel: RGBAPixel = new RGBAPixel();
                    rgba.getPixelRgba(x, y, pixel);
                    r = pixel.r & 0xff;
                    g = pixel.g & 0xff;
                    b = pixel.b & 0xff;
                    a = pixel.a & 0xff;
                    values.add(((r * 256.0 + g) * 256.0 + b) * 256.0 + a);
                } else {
                    let pixel: RGBPixel = new RGBPixel();
                    image.getPixelRgb(x, y, pixel);
                    r = pixel.r & 0xff;
                    g = pixel.g & 0xff;
                    b = pixel.b & 0xff;
                    values.add((r * 256.0 + g) * 256.0 + b);
                }
            }
        }
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("PixelTexture", this.configuration.isOmittingDefaults());
        builder.addValue("image", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_SFIMAGE, values));
        let node: WrlNode = builder.build(this.nodes);
        this.textureNodes.set(image, node);
        return node;
    }

    /**
    A VRML light has a color and an intensity (6.33): the intensity is the largest component of the emission
    */
    private static splitEmission(emission: ColorRgb, color: ColorRgb[], intensity: Float64Array): void {
        let largest: number = JavaMath.max(emission.r(), JavaMath.max(emission.g(), emission.b()));
        if (largest > 0.0) {
            color[0] = new ColorRgb(emission.r() / largest, emission.g() / largest, emission.b() / largest);
            intensity[0] = largest;
        } else {
            color[0] = new ColorRgb(1, 1, 1);
            intensity[0] = 0.0;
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
    @param diagnostics where losses are added; may be nullptr
    @return a new document, owned by the caller
    */
    public static exportScene(
        scene: SimpleScene,
        configuration: WrlExportConfiguration,
        diagnostics: ArrayList<WrlDiagnostic>,
    ): WrlDocument | null {
        let exporter: WrlSceneExporter = new WrlSceneExporter(configuration, diagnostics);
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
        let active: Camera | null = camera >= 0 && camera < cameras.size() ? cameras.get(camera) : null;
        if (active !== null) {
            exporter.exportViewpoint(active);
        }
        for (let i: number = 0; i < cameras.size(); i++) {
            if (cameras.get(i) !== active) {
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
