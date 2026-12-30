import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { AffinePlacementStatus } from "../../../environment/scene/AffinePlacementStatus.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { Background } from "../../../environment/background/Background.js";
import { Box } from "../../../environment/geometry/volume/Box.js";
import { Camera } from "../../../environment/camera/Camera.js";
import { ColorRgb } from "../../../common/color/ColorRgb.js";
import { Cone } from "../../../environment/geometry/volume/Cone.js";
import { CubeMapBackground } from "../../../environment/background/CubeMapBackground.js";
import { DirectionalLight } from "../../../environment/light/DirectionalLight.js";
import type { Geometry } from "../../../environment/geometry/Geometry.js";
import { IOException } from "../../../../../java/io/IOException.js";
import type { Image } from "../../../media/image/Image.js";
import type { Light } from "../../../environment/light/Light.js";
import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { PointLight } from "../../../environment/light/PointLight.js";
import { RGBAImageUncompressed } from "../../../media/image/RGBAImageUncompressed.js";
import { RGBImageUncompressed } from "../../../media/image/RGBImageUncompressed.js";
import { RGBPixel } from "../../../media/image/RGBPixel.js";
import { ReaderWrl } from "./ReaderWrl.js";
import { SimpleBackground } from "../../../environment/background/SimpleBackground.js";
import { SimpleBody } from "../../../environment/scene/SimpleBody.js";
import { SimpleMaterial } from "../../../environment/material/SimpleMaterial.js";
import type { SimpleScene } from "../../../environment/scene/SimpleScene.js";
import { Sphere } from "../../../environment/geometry/volume/Sphere.js";
import { SpotLight } from "../../../environment/light/SpotLight.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { WrlCameraMapping } from "./WrlCameraMapping.js";
import { WrlDiagnostic } from "./WrlDiagnostic.js";
import { WrlDiagnosticSeverity } from "./WrlDiagnostic.js";
import type { WrlDocument } from "./WrlDocument.js";
import type { WrlFieldValue } from "./WrlFieldValue.js";
import type { WrlNode } from "./WrlNode.js";
import { WrlPrototypeExpander } from "./WrlPrototypeExpander.js";
import { WrlResourceProvider } from "./WrlResourceProvider.js";
import { _WrlGeometryNodeImporter } from "./_WrlGeometryNodeImporter.js";

//= Field values ==============================================================
//= Scene graph ===============================================================
//= Shapes ====================================================================
//= Lights, viewpoints, background ============================================

/**
Import of a VRML 97 document into a `SimpleScene`, keeping the primitives
as VITRAL primitives: a `Sphere` node gives a `Sphere`, never a mesh. The
document is expanded first (`WrlPrototypeExpander`).

- Axes: VRML is Y up and VITRAL Z up; the whole scene is turned +90
degrees about X.
- Grouping nodes give the placement of their children, which goes to each
body as its affine placement. A geometry node used by several shapes
gives one geometry, owned by the scene (`SimpleScene.addGeometry`).
- Materials and lights map as the plan of the package says (6.4, 6.5);
each Viewpoint gives a camera, the first one active, and the first
Background the background: a `CubeMapBackground` when its six panorama
images can be had, else a `SimpleBackground`.
- `Inline` files, `ImageTexture` images and the panorama come from the
`WrlResourceProvider`, by URLs resolved against the file that names
them. An Inline document is read, expanded and imported in place, with
its URLs resolved against its own URL; one that includes itself is
reported and left out.
- Behaviour (sensors, interpolators, scripts, sound) has no effect.

What can not be represented, or only approximately, is reported as a
warning on the line of its node.
*/
export class WrlSceneImporter {
    private static readonly MAXIMUM_INLINE_DEPTH: number = 32;

    /// BORROW: scene of the caller, which owns what is imported; must outlive this importer
    private sceneRef: SimpleScene;

    /// BORROW: list of the caller, where the problems are added; may be null
    private diagnosticsRef: ArrayList<WrlDiagnostic>;

    /// BORROW: provider of the caller, or null; must outlive this importer
    private providerRef: WrlResourceProvider | null;

    /**
    The URL of the document whose nodes are being imported
    */
    private baseUrl: string;

    /**
    The URLs of the documents being imported: the given one, then the Inline documents inside it
    */
    private inlineUrls: ArrayList<string>;

    /**
    The expanded Inline documents, kept until the end: their nodes are keys of `geometries` and `images`
    */
    /// OWN: elements are part of this object; released with it
    private inlineDocuments: ArrayList<WrlDocument>;

    /**
    The line of the outermost Inline being imported, where what happens inside it is reported
    */
    private inlineLine: number;

    /// BORROW: elements owned by the scene (`SimpleScene.addGeometry`); null for a geometry not imported
    private geometries: Map<WrlNode, Geometry | null>;

    /// BORROW: elements owned by the scene; null for an image that is not imported
    private images: Map<WrlNode, Image | null>;

    private backgroundFound: boolean;

    /// BORROW: `inSceneRef`: scene of the caller, which owns what is imported; must outlive this importer
    /// BORROW: `inDiagnosticsRef`: list of the caller, where the problems are added; may be null
    /// BORROW: `inProviderRef`: provider of the caller, or null; must outlive this importer
    private constructor(
        inSceneRef: SimpleScene,
        inDiagnosticsRef: ArrayList<WrlDiagnostic>,
        inProviderRef: WrlResourceProvider | null,
        inBaseUrl: string,
    ) {
        this.sceneRef = inSceneRef;
        this.diagnosticsRef = inDiagnosticsRef;
        this.providerRef = inProviderRef;
        this.baseUrl = inBaseUrl;
        this.inlineUrls = new ArrayList<string>();
        this.inlineDocuments = new ArrayList<WrlDocument>();
        this.inlineLine = 0;
        this.geometries = new Map<WrlNode, Geometry | null>();
        this.images = new Map<WrlNode, Image | null>();
        this.backgroundFound = false;
        this.inlineUrls.add(inBaseUrl);
    }

    /**
    Inside an Inline, on the line of the outermost Inline, with the file and line of the node
    */
    /// BORROW: `nodeRef`: valid during the call
    private report(nodeRef: WrlNode, message: string): void {
        if (this.diagnosticsRef === null) {
            return;
        }
        if (this.inlineUrls.size() > 1) {
            this.diagnosticsRef.add(
                new WrlDiagnostic(
                    WrlDiagnosticSeverity.WRL_WARNING,
                    this.inlineLine,
                    String('in "') + this.baseUrl + '", line ' + String(nodeRef.getLine()) + ": " + message,
                ),
            );
        } else {
            this.diagnosticsRef.add(new WrlDiagnostic(WrlDiagnosticSeverity.WRL_WARNING, nodeRef.getLine(), message));
        }
    }

    /// BORROW: `nodeRef`: valid during the call
    private importNode(nodeRef: WrlNode, placement: Matrix4x4d, topLevel: boolean): void {
        let type: string = nodeRef.getTypeName();
        if (type === "Transform") {
            this.importChildren(nodeRef, "children", placement.multiply(WrlSceneImporter.transformOf(nodeRef)));
        } else if (type === "Group" || type === "Anchor" || type === "Collision") {
            this.importChildren(nodeRef, "children", placement);
        } else if (type === "Billboard") {
            this.report(nodeRef, String("Billboard keeps its children in their initial orientation"));
            this.importChildren(nodeRef, "children", placement);
        } else if (type === "Switch") {
            let choices: WrlFieldValue = nodeRef.getValue("choice");
            let which: number = Math.trunc(WrlSceneImporter.numberOf(nodeRef, "whichChoice"));
            if (which >= 0 && which < choices.getNodeCount()) {
                this.importNode(choices.getNode(which), placement, false);
            }
        } else if (type === "LOD") {
            let levels: WrlFieldValue = nodeRef.getValue("level");
            if (levels.getNodeCount() > 0) {
                this.importNode(levels.getNode(0), placement, false);
            }
            if (levels.getNodeCount() > 1) {
                this.report(nodeRef, String("LOD gives only its most detailed level"));
            }
        } else if (type === "Shape") {
            this.importShape(nodeRef, placement);
        } else if (type === "PointLight" || type === "SpotLight" || type === "DirectionalLight") {
            this.importLight(nodeRef, placement, topLevel);
        } else if (type === "Viewpoint") {
            this.importViewpoint(nodeRef, placement);
        } else if (type === "Background") {
            this.importBackground(nodeRef);
        } else if (type === "Inline") {
            this.importInline(nodeRef, placement);
        } else if (type === "Fog") {
            this.report(nodeRef, String("Fog has no VITRAL equivalent and is left out"));
        } else if (type === "Sound") {
            this.report(nodeRef, String("Sound is left out"));
        }
        // Sensors, interpolators, scripts, WorldInfo and NavigationInfo have no effect on the scene
    }

    /// BORROW: `nodeRef`: valid during the call
    private importChildren(nodeRef: WrlNode, field: string, placement: Matrix4x4d): void {
        let children: WrlFieldValue = nodeRef.getValue(field);
        for (let i: number = 0; i < children.getNodeCount(); i++) {
            this.importNode(children.getNode(i), placement, false);
        }
    }

    /**
    The first of the URLs that the provider opens is read, expanded and
    imported in place of the Inline (6.25). Its problems are reported on the
    line of the Inline, with their own line in the inlined file
    */
    /// BORROW: `nodeRef`: valid during the call
    private importInline(nodeRef: WrlNode, placement: Matrix4x4d): void {
        let urls: WrlFieldValue = nodeRef.getValue("url");
        if (this.providerRef === null) {
            this.report(nodeRef, String("Inline is left out: there is no resource provider"));
            return;
        }
        let unreadable: boolean = false;
        for (let i: number = 0; i < urls.getStringCount(); i++) {
            let url: string = WrlResourceProvider.resolve(urls.getString(i), this.baseUrl);
            if (this.isBeingInlined(url)) {
                this.report(nodeRef, String('Inline "') + url + '" includes itself and is left out');
                return;
            }
            if (this.inlineUrls.size() > WrlSceneImporter.MAXIMUM_INLINE_DEPTH) {
                this.report(nodeRef, String('Inline "') + url + '" is nested too deep and is left out');
                return;
            }
            /// OWN: closed and released at the end of this function after the read
            let source: PersistenceElement | null = this.providerRef.open(url);
            if (source === null) {
                continue;
            }
            let found: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
            /// OWN: released at the end of this function
            let document: WrlDocument | null = ReaderWrl.readDocument(source, found);
            try {
                source.close();
            } catch (caught) {
                if (caught instanceof IOException) {
                    // The document is read already
                } else {
                    throw caught;
                }
            }
            /// OWN: handed to list `inlineDocuments`
            let expanded: WrlDocument | null = null;
            if (document !== null && !ReaderWrl.hasErrors(found)) {
                expanded = WrlPrototypeExpander.expand(document, url, this.providerRef, found);
            }
            if (expanded === null) {
                // As a missing file: the next URL is tried (4.5.2)
                let reason: string = "";
                for (let j: number = 0; j < found.size() && reason.length === 0; j++) {
                    if (found.get(j).isError()) {
                        reason = found.get(j).toString();
                    }
                }
                this.report(nodeRef, String('Inline "') + url + '" is not read as VRML 97 (' + reason + ")");
                unreadable = true;
                continue;
            }
            for (let j: number = 0; j < found.size(); j++) {
                this.report(nodeRef, String('in Inline "') + url + '", ' + found.get(j).toString());
            }
            this.inlineDocuments.add(expanded);
            if (this.inlineUrls.size() === 1) {
                this.inlineLine = nodeRef.getLine();
            }
            let outerUrl: string = this.baseUrl;
            this.baseUrl = url;
            this.inlineUrls.add(url);
            let roots: ArrayList<WrlNode> = expanded.getRootNodes();
            for (let j: number = 0; j < roots.size(); j++) {
                this.importNode(roots.get(j), placement, false);
            }
            this.inlineUrls.remove(this.inlineUrls.size() - 1);
            this.baseUrl = outerUrl;
            return;
        }
        this.report(
            nodeRef,
            String(
                unreadable
                    ? "Inline is left out: none of its URLs can be read"
                    : "Inline is left out: none of its URLs can be opened",
            ),
        );
    }

    private isBeingInlined(url: string): boolean {
        for (let i: number = 0; i < this.inlineUrls.size(); i++) {
            if (this.inlineUrls.get(i) === url) {
                return true;
            }
        }
        return false;
    }

    /// BORROW: `shapeRef`: valid during the call
    private importShape(shapeRef: WrlNode, placement: Matrix4x4d): void {
        /// BORROW: result of `WrlSceneImporter.nodeOf`; valid in this function
        let geometryNodeRef: WrlNode | null = WrlSceneImporter.nodeOf(shapeRef, "geometry");
        if (geometryNodeRef === null) {
            return;
        }
        let localOut: Matrix4x4d[] = [new Matrix4x4d()];
        /// BORROW: result of `WrlSceneImporter.importGeometry`; valid in this function
        let geometryRef: Geometry | null = this.importGeometry(geometryNodeRef, localOut);
        let local: Matrix4x4d = localOut[0]!;
        if (geometryRef === null) {
            return;
        }
        /// BORROW: image owned by the scene, or null
        let textureRef: Image | null = this.importTexture(shapeRef);
        let faceSet: boolean = geometryNodeRef.getTypeName() === "IndexedFaceSet";
        if (textureRef !== null && faceSet && WrlSceneImporter.nodeOf(geometryNodeRef, "texCoord") === null) {
            this.report(
                geometryNodeRef,
                String(
                    "IndexedFaceSet without texCoord has no texture coordinates: " +
                        "VRML's default mapping is not generated yet",
                ),
            );
        } else if (
            textureRef !== null &&
            (geometryNodeRef.getTypeName() === "Box" ||
                geometryNodeRef.getTypeName() === "Cone" ||
                geometryNodeRef.getTypeName() === "Cylinder")
        ) {
            this.report(
                geometryNodeRef,
                geometryNodeRef.getTypeName() +
                    " takes its texture with VITRAL's texture coordinates, which differ from VRML's",
            );
        }

        /// OWN: handed to `SimpleScene.addBody`
        let body: SimpleBody = new SimpleBody();
        body.setGeometryReference(geometryRef);
        let forward: Matrix4x4d = placement.multiply(local);
        // A zero scale in VRML is legal, and makes the shape vanish
        if (
            !forward.isInvertible() ||
            body.setAffinePlacement(forward, WrlSceneImporter.affineInverse(forward)) !== AffinePlacementStatus.Valid
        ) {
            this.report(shapeRef, String("the Shape has a singular placement and is left out"));
            return;
        }
        body.setName(shapeRef.hasDefName() ? shapeRef.getDefName() : geometryNodeRef.getDefName());
        let unlit: boolean =
            geometryNodeRef.getTypeName() === "IndexedLineSet" || geometryNodeRef.getTypeName() === "PointSet";
        body.setMaterial(new SimpleMaterial(this.importMaterial(shapeRef, textureRef !== null, unlit)));
        if (textureRef !== null) {
            body.setTextureReference(textureRef);
        }
        this.sceneRef.addBody(body);
    }

    /**
    The geometry of a geometry node, once per node; `localRef` takes it from the
    VITRAL primitive to the VRML one (axis and texture conventions)
    */
    /// ARENA: `nodeRef`: node of the expanded document; also a key of the geometry map during the import
    /// BORROW: `localRef`: valid during the call
    /// BORROW (return): geometry of the scene, the same for every call with a node; may be null
    private importGeometry(nodeRef: WrlNode, localRef: Matrix4x4d[]): Geometry | null {
        let type: string = nodeRef.getTypeName();
        // Java port note: a node whose geometry is not imported maps to null,
        // so the key, not the value, tells it was already seen
        let known: boolean = this.geometries.has(nodeRef);
        /// OWN: new geometry handed to the scene; or a known one, which the scene already owns
        let geometry: Geometry | null = this.geometries.get(nodeRef) ?? null;
        if (type === "Sphere") {
            // VITRAL's poles are on Z and VRML's on Y; VITRAL's meridians start at +X and VRML's at -Z,
            // which is a quarter turn about the poles
            localRef[0] = new Matrix4x4d()
                .axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().axisRotation(Math.PI / 2.0, new Vector3Dd(0, 0, 1)));
            if (geometry === null) {
                geometry = new Sphere(WrlSceneImporter.numberOf(nodeRef, "radius"));
            }
        } else if (type === "Box") {
            localRef[0] = new Matrix4x4d();
            if (geometry === null) {
                geometry = new Box(WrlSceneImporter.vectorOf(nodeRef, "size"));
            }
        } else if (type === "Cylinder" || type === "Cone") {
            let cylinder: boolean = type === "Cylinder";
            let height: number = WrlSceneImporter.numberOf(nodeRef, "height");
            // VITRAL's Cone stands on z = 0 along +Z; VRML's is centred on the origin along +Y
            localRef[0] = new Matrix4x4d()
                .axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().translation(0, 0, -height / 2.0));
            if (geometry === null) {
                let bottom: number = WrlSceneImporter.numberOf(nodeRef, cylinder ? "radius" : "bottomRadius");
                // VRML's bottom is at -h/2, which the placement takes to VITRAL's z = 0; a cone has no top
                geometry = new Cone(
                    bottom,
                    cylinder ? bottom : 0.0,
                    height,
                    nodeRef.getValue("side").getBoolean(),
                    nodeRef.getValue("bottom").getBoolean(),
                    cylinder && nodeRef.getValue("top").getBoolean(),
                );
            }
        } else if (
            type === "IndexedFaceSet" ||
            type === "ElevationGrid" ||
            type === "Extrusion" ||
            type === "IndexedLineSet" ||
            type === "PointSet"
        ) {
            localRef[0] = new Matrix4x4d();
            if (!known) {
                let losses: ArrayList<string> = new ArrayList<string>();
                if (type === "IndexedFaceSet") {
                    geometry = _WrlGeometryNodeImporter.importFaceSet(nodeRef, losses);
                } else if (type === "ElevationGrid") {
                    geometry = _WrlGeometryNodeImporter.importElevationGrid(nodeRef, losses);
                } else if (type === "IndexedLineSet") {
                    geometry = _WrlGeometryNodeImporter.importLineSet(nodeRef, losses);
                } else if (type === "PointSet") {
                    geometry = _WrlGeometryNodeImporter.importPointSet(nodeRef, losses);
                } else {
                    geometry = _WrlGeometryNodeImporter.importExtrusion(nodeRef, losses);
                }
                for (let i: number = 0; i < losses.size(); i++) {
                    this.report(nodeRef, losses.get(i));
                }
                if (geometry === null) {
                    this.geometries.set(nodeRef, null);
                    return null;
                }
            }
        } else {
            if (!known) {
                this.report(nodeRef, type + " is not imported yet");
                this.geometries.set(nodeRef, null);
            }
            return null;
        }
        if (!known && geometry !== null) {
            this.sceneRef.addGeometry(geometry);
        }
        this.geometries.set(nodeRef, geometry);
        return geometry;
    }

    /**
    The inverse of an affine matrix, also affine: `Matrix4x4d.inverse` may
    leave the last row a rounding off [0 0 0 1] (as with a non-uniform
    scale), which an affine placement does not accept
    */
    private static affineInverse(forward: Matrix4x4d): Matrix4x4d {
        let inverse: Matrix4x4d = forward.inverse();
        let values: Float64Array[] = Array.from({ length: 4 }, () => new Float64Array(4));
        for (let row: number = 0; row < 4; row++) {
            for (let column: number = 0; column < 4; column++) {
                values[row]![column] = row < 3 ? inverse.get(row, column) : column < 3 ? 0.0 : 1.0;
            }
        }
        return new Matrix4x4d(values.map((row) => Array.from(row)));
    }

    /**
    Material of a Shape (6.27, 4.14): lit when it has a Material, else unlit white or textured. Lines and points
    (`unlit`) are never lit: they take only the emissiveColor of their Material (4.14.2)
    */
    /// BORROW: `shapeRef`: valid during the call
    private importMaterial(shapeRef: WrlNode, textured: boolean, unlit: boolean): SimpleMaterial {
        /// BORROW: result of `WrlSceneImporter.nodeOf`; valid in this function
        let appearanceRef: WrlNode | null = WrlSceneImporter.nodeOf(shapeRef, "appearance");
        /// BORROW: result of `WrlSceneImporter.nodeOf`; valid in this function
        let materialRef: WrlNode | null =
            appearanceRef === null ? null : WrlSceneImporter.nodeOf(appearanceRef, "material");
        if (materialRef === null) {
            if (textured) {
                this.report(shapeRef, String("an unlit texture is imported as a lit diffuse one"));
                return new SimpleMaterial();
            }
            let black: ColorRgb = new ColorRgb(0, 0, 0);
            return new SimpleMaterial()
                .withAmbient(black)
                .withDiffuse(black)
                .withSpecular(black)
                .withEmission(new ColorRgb(1, 1, 1));
        }
        let transparency: number = WrlSceneImporter.numberOf(materialRef, "transparency");
        if (unlit) {
            let black: ColorRgb = new ColorRgb(0, 0, 0);
            return new SimpleMaterial()
                .withName(materialRef.getDefName())
                .withAmbient(black)
                .withDiffuse(black)
                .withSpecular(black)
                .withEmission(WrlSceneImporter.colorOf(materialRef, "emissiveColor", 1.0))
                .withOpacity(1.0 - transparency);
        }
        return new SimpleMaterial()
            .withName(materialRef.getDefName())
            .withAmbient(
                WrlSceneImporter.colorOf(
                    materialRef,
                    "diffuseColor",
                    WrlSceneImporter.numberOf(materialRef, "ambientIntensity"),
                ),
            )
            .withDiffuse(WrlSceneImporter.colorOf(materialRef, "diffuseColor", 1.0))
            .withSpecular(WrlSceneImporter.colorOf(materialRef, "specularColor", 1.0))
            .withEmission(WrlSceneImporter.colorOf(materialRef, "emissiveColor", 1.0))
            .withPhongExponent(WrlSceneImporter.numberOf(materialRef, "shininess") * 128.0)
            .withOpacity(1.0 - transparency);
    }

    /**
    The texture of a Shape, once per texture node and owned by the scene;
    nullptr if none can be had. `images` also marks the TextureTransforms
    already reported
    */
    /// BORROW: `shapeRef`: valid during the call
    /// BORROW (return): image owned by the scene, or null
    private importTexture(shapeRef: WrlNode): Image | null {
        /// BORROW: result of `WrlSceneImporter.nodeOf`; valid in this function
        let appearanceRef: WrlNode | null = WrlSceneImporter.nodeOf(shapeRef, "appearance");
        if (appearanceRef === null) {
            return null;
        }
        /// BORROW: result of `WrlSceneImporter.nodeOf`; valid in this function
        let textureRef: WrlNode | null = WrlSceneImporter.nodeOf(appearanceRef, "texture");
        /// BORROW: result of `WrlSceneImporter.nodeOf`; valid in this function
        let transformRef: WrlNode | null = WrlSceneImporter.nodeOf(appearanceRef, "textureTransform");
        if (transformRef !== null && !this.images.has(transformRef)) {
            this.images.set(transformRef, null);
            this.report(transformRef, String("TextureTransform is not applied"));
        }
        if (textureRef === null) {
            return null;
        }
        if (this.images.has(textureRef)) {
            return this.images.get(textureRef) ?? null;
        }
        this.images.set(textureRef, null);
        if (!textureRef.getValue("repeatS").getBoolean() || !textureRef.getValue("repeatT").getBoolean()) {
            this.report(textureRef, String("texture clamping (repeatS or repeatT FALSE) is not applied"));
        }
        if (textureRef.getTypeName() === "ImageTexture") {
            /// OWN: handed to `SimpleScene.addImage`, handed to list `images`, returned to the caller
            let image: Image | null = this.readImage(textureRef.getValue("url"));
            if (image === null) {
                this.report(
                    textureRef,
                    String("the image of ImageTexture can not be read") +
                        (this.providerRef === null ? String(": there is no resource provider") : ""),
                );
                return null;
            }
            // As decoded: VITRAL images have their top row first, and the
            // shaders sample row 0 at v = 1, the top of a VRML texture
            this.sceneRef.addImage(image);
            this.images.set(textureRef, image);
            return image;
        }
        if (!(textureRef.getTypeName() === "PixelTexture")) {
            this.report(textureRef, textureRef.getTypeName() + " is not decoded");
            return null;
        }

        // SFImage (5.5): width, height, components, then pixels from the lower
        // left corner, row by row; VITRAL images have their top row first
        let value: WrlFieldValue = textureRef.getValue("image");
        let width: number = Math.trunc(value.getNumber(0));
        let height: number = Math.trunc(value.getNumber(1));
        let components: number = Math.trunc(value.getNumber(2));
        if (width <= 0 || height <= 0 || components <= 0) {
            return null;
        }
        let alpha: boolean = components === 2 || components === 4;
        /// OWN: released at the end of this function
        let rgb: RGBImageUncompressed | null = alpha ? null : new RGBImageUncompressed();
        /// OWN: released at the end of this function
        let rgba: RGBAImageUncompressed | null = alpha ? new RGBAImageUncompressed() : null;
        /// OWN: handed to `SimpleScene.addImage`, handed to list `images`, returned to the caller
        let image: Image = alpha ? (rgba as Image) : (rgb as Image);
        image.init(width, height);
        for (let y: number = 0; y < height; y++) {
            for (let x: number = 0; x < width; x++) {
                let pixel: number = Math.trunc(value.getNumber(3 + y * width + x));
                let r: number,
                    g: number,
                    b: number,
                    a: number = 255;
                if (components <= 2) {
                    r = g = b = Math.trunc((components === 1 ? pixel : pixel >> 8) & 0xff);
                    if (components === 2) {
                        a = Math.trunc(pixel & 0xff);
                    }
                } else {
                    let shift: number = components === 4 ? 8 : 0;
                    r = Math.trunc((pixel >> (16 + shift)) & 0xff);
                    g = Math.trunc((pixel >> (8 + shift)) & 0xff);
                    b = Math.trunc((pixel >> shift) & 0xff);
                    if (components === 4) {
                        a = Math.trunc(pixel & 0xff);
                    }
                }
                let row: number = height - 1 - y;
                if (alpha) {
                    rgba!.putPixel(x, row, (r << 24) >> 24, (g << 24) >> 24, (b << 24) >> 24, (a << 24) >> 24);
                } else {
                    rgb!.putPixel(x, row, (r << 24) >> 24, (g << 24) >> 24, (b << 24) >> 24);
                }
            }
        }
        this.sceneRef.addImage(image);
        this.images.set(textureRef, image);
        return image;
    }

    /**
    The first image that the provider gives for the URLs, as decoded; nullptr when none
    */
    /// OWN (return): new image, or null when none can be read; the caller owns it
    private readImage(urls: WrlFieldValue): Image | null {
        if (this.providerRef === null) {
            return null;
        }
        for (let i: number = 0; i < urls.getStringCount(); i++) {
            /// OWN: returned to the caller
            let image: Image | null = this.providerRef.readImage(
                WrlResourceProvider.resolve(urls.getString(i), this.baseUrl),
            );
            if (image !== null && image.getXSize() > 0 && image.getYSize() > 0) {
                return image;
            }
        }
        return null;
    }

    /**
    The six panorama images of a Background (6.5) as a cube map, or nullptr
    (reported) when it has none or not all of them can be had. With VRML's Y up
    turned to VITRAL's Z up, the VRML faces fall on the VITRAL faces of the same
    name: front (-Z) on front (+Y), top (+Y) on up (+Z), and so on
    */
    /// BORROW: `nodeRef`: valid during the call
    /// OWN (return): new background, or null; the caller gives it to the scene; its images belong to the scene
    private importPanorama(nodeRef: WrlNode): Background | null {
        // In the order of the CubeMapBackground constructor: front, right, back, left, down, up
        let urls: string[] = ["frontUrl", "rightUrl", "backUrl", "leftUrl", "bottomUrl", "topUrl"];
        let given: number = 0;
        for (let i: number = 0; i < 6; i++) {
            given += nodeRef.getValue(urls[i]!).getStringCount() > 0 ? 1 : 0;
        }
        if (given === 0) {
            return null;
        }
        if (given < 6) {
            this.report(nodeRef, String("a Background panorama with fewer than six images is left out"));
            return null;
        }
        /// OWN: ownership of the images passes to the scene with `addImage`; released here if one can not be read
        let faces: (RGBAImageUncompressed | null)[] = new Array<RGBAImageUncompressed | null>(6).fill(null);
        for (let i: number = 0; i < 6; i++) {
            /// OWN: handed to `WrlSceneImporter.withAlpha`
            let image: Image | null = this.readImage(nodeRef.getValue(urls[i]!));
            if (image === null) {
                this.report(
                    nodeRef,
                    String("the Background panorama is left out: its ") +
                        urls[i] +
                        " image can not be read" +
                        (this.providerRef === null ? String(" (there is no resource provider)") : ""),
                );
                return null;
            }
            faces[i] = WrlSceneImporter.withAlpha(image);
        }
        for (let i: number = 0; i < 6; i++) {
            this.sceneRef.addImage(faces[i]!);
        }
        // The camera is only kept by the cube map; getActiveCamera does not check for an empty list
        /// BORROW: result of `SimpleScene.getActiveCamera`; valid in this function
        let cameraRef: Camera | null = this.sceneRef.getCameras().isEmpty() ? null : this.sceneRef.getActiveCamera();
        return new CubeMapBackground(cameraRef!, faces[0]!, faces[1]!, faces[2]!, faces[3]!, faces[4]!, faces[5]!);
    }

    /**
    The image with an alpha channel: itself, or an opaque copy that replaces it (deleted)
    */
    /// OWN: `image`: ownership passes to this function, which returns it or owns it after the copy
    /// OWN (return): the image given or its new copy; the caller owns it
    private static withAlpha(image: Image): RGBAImageUncompressed {
        /// OWN: the same image or its new copy; returned to the caller
        let rgba: RGBAImageUncompressed | null =
            image instanceof RGBAImageUncompressed ? (image as RGBAImageUncompressed) : null;
        if (rgba !== null) {
            return rgba;
        }
        rgba = new RGBAImageUncompressed();
        rgba.init(image.getXSize(), image.getYSize());
        let pixel: RGBPixel = new RGBPixel();
        for (let y: number = 0; y < image.getYSize(); y++) {
            for (let x: number = 0; x < image.getXSize(); x++) {
                image.getPixelRgb(x, y, pixel);
                rgba.putPixel(x, y, pixel.getR(), pixel.getG(), pixel.getB(), (255 << 24) >> 24);
            }
        }
        return rgba;
    }

    /// BORROW: `nodeRef`: valid during the call
    private importLight(nodeRef: WrlNode, placement: Matrix4x4d, topLevel: boolean): void {
        if (!nodeRef.getValue("on").getBoolean()) {
            return;
        }
        let emission: ColorRgb = WrlSceneImporter.colorOf(
            nodeRef,
            "color",
            WrlSceneImporter.numberOf(nodeRef, "intensity"),
        );
        if (WrlSceneImporter.numberOf(nodeRef, "ambientIntensity") > 0.0) {
            this.report(nodeRef, String("the ambientIntensity of a light is left out"));
        }
        /// OWN: handed to `SimpleScene.addLight`
        let light: Light | null = null;
        let type: string = nodeRef.getTypeName();
        if (type === "DirectionalLight") {
            if (!topLevel) {
                this.report(nodeRef, String("DirectionalLight lights the whole scene, not only its siblings"));
            }
            let direction: Vector3Dd = placement
                .withoutTranslation()
                .multiply(WrlSceneImporter.vectorOf(nodeRef, "direction"))
                .normalized();
            light = new DirectionalLight(direction, emission);
        } else {
            let attenuation: Vector3Dd = WrlSceneImporter.vectorOf(nodeRef, "attenuation");
            if (attenuation.x() !== 1.0 || attenuation.y() !== 0.0 || attenuation.z() !== 0.0) {
                this.report(nodeRef, String("the attenuation of a light is left out"));
            }
            let position: Vector3Dd = placement.multiply(WrlSceneImporter.vectorOf(nodeRef, "location"));
            if (type === "PointLight") {
                light = new PointLight(position, emission);
            } else {
                // Full light inside beamWidth, none outside cutOffAngle; VITRAL blends the two with a smooth step
                let direction: Vector3Dd = placement
                    .withoutTranslation()
                    .multiply(WrlSceneImporter.vectorOf(nodeRef, "direction"));
                let cutOff: number = WrlSceneImporter.numberOf(nodeRef, "cutOffAngle");
                let beam: number = WrlSceneImporter.numberOf(nodeRef, "beamWidth");
                light = new SpotLight(
                    position,
                    position.add(direction),
                    emission,
                    0.0,
                    JavaMath.cos(beam < cutOff ? beam : cutOff),
                    JavaMath.cos(cutOff),
                );
            }
        }
        light.setName(nodeRef.getDefName());
        light.setId(Math.trunc(this.sceneRef.getLights().size()));
        this.sceneRef.addLight(light);
    }

    /// BORROW: `nodeRef`: valid during the call
    private importViewpoint(nodeRef: WrlNode, placement: Matrix4x4d): void {
        let orientation: WrlFieldValue = nodeRef.getValue("orientation");
        /// OWN: handed to `SimpleScene.addCamera`
        let camera: Camera = new Camera();
        WrlCameraMapping.applyViewpoint(
            WrlSceneImporter.vectorOf(nodeRef, "position"),
            new Vector3Dd(orientation.getNumber(0), orientation.getNumber(1), orientation.getNumber(2)),
            orientation.getNumber(3),
            WrlSceneImporter.numberOf(nodeRef, "fieldOfView"),
            placement,
            camera,
        );
        let description: WrlFieldValue = nodeRef.getValue("description");
        camera.setName(
            nodeRef.hasDefName()
                ? nodeRef.getDefName()
                : description.getStringCount() > 0
                  ? description.getString(0)
                  : "",
        );
        this.sceneRef.addCamera(camera);
    }

    /**
    The first Background is bound (4.6.10); VITRAL takes only one color
    */
    /// BORROW: `nodeRef`: valid during the call
    private importBackground(nodeRef: WrlNode): void {
        if (this.backgroundFound) {
            return;
        }
        this.backgroundFound = true;
        let sky: WrlFieldValue = nodeRef.getValue("skyColor");
        if (sky.getNumberCount() > 3 || nodeRef.getValue("groundColor").getNumberCount() > 0) {
            this.report(nodeRef, String("the sky and ground gradients of Background give only the first sky color"));
        }
        /// OWN: handed to `SimpleScene.addBackground`
        let background: Background | null = this.importPanorama(nodeRef);
        if (background === null) {
            /// OWN: released at the end of this function
            let color: SimpleBackground = new SimpleBackground();
            color.setColor(sky.getNumber(0), sky.getNumber(1), sky.getNumber(2));
            background = color;
        }
        this.sceneRef.addBackground(background);
        this.sceneRef.setActiveBackgroundIndex(Math.trunc(this.sceneRef.getBackgrounds().size()) - 1);
    }

    /**
    The matrix of a Transform (6.52): T x C x R x SR x S x -SR x -C
    */
    /// BORROW: `transformRef`: valid during the call
    private static transformOf(transformRef: WrlNode): Matrix4x4d {
        let rotation: WrlFieldValue = transformRef.getValue("rotation");
        let scaleOrientation: WrlFieldValue = transformRef.getValue("scaleOrientation");
        let center: Vector3Dd = WrlSceneImporter.vectorOf(transformRef, "center");
        let r: Matrix4x4d = new Matrix4x4d().axisRotation(
            rotation.getNumber(3),
            rotation.getNumber(0),
            rotation.getNumber(1),
            rotation.getNumber(2),
        );
        let sr: Matrix4x4d = new Matrix4x4d().axisRotation(
            scaleOrientation.getNumber(3),
            scaleOrientation.getNumber(0),
            scaleOrientation.getNumber(1),
            scaleOrientation.getNumber(2),
        );
        return new Matrix4x4d()
            .translation(WrlSceneImporter.vectorOf(transformRef, "translation"))
            .multiply(new Matrix4x4d().translation(center))
            .multiply(r)
            .multiply(sr)
            .multiply(new Matrix4x4d().scale(WrlSceneImporter.vectorOf(transformRef, "scale")))
            .multiply(sr.transpose())
            .multiply(new Matrix4x4d().translation(center.multiply(-1.0)));
    }

    /// BORROW: `nodeRef`: valid during the call
    private static vectorOf(nodeRef: WrlNode, field: string): Vector3Dd {
        let value: WrlFieldValue = nodeRef.getValue(field);
        if (value.getNumberCount() < 3) {
            return new Vector3Dd(0, 0, 0);
        }
        return new Vector3Dd(value.getNumber(0), value.getNumber(1), value.getNumber(2));
    }

    /// BORROW: `nodeRef`: valid during the call
    private static colorOf(nodeRef: WrlNode, field: string, factor: number): ColorRgb {
        let color: Vector3Dd = WrlSceneImporter.vectorOf(nodeRef, field);
        return new ColorRgb(color.x() * factor, color.y() * factor, color.z() * factor);
    }

    /// BORROW: `nodeRef`: valid during the call
    private static numberOf(nodeRef: WrlNode, field: string): number {
        let value: WrlFieldValue = nodeRef.getValue(field);
        return value.getNumberCount() > 0 ? value.getNumber(0) : 0.0;
    }

    /// BORROW: `nodeRef`: valid during the call
    /// ARENA (return): node of the document tables; released with its `WrlDocument`; may be null
    private static nodeOf(nodeRef: WrlNode, field: string): WrlNode | null {
        let value: WrlFieldValue = nodeRef.getValue(field);
        return value.getNodeCount() > 0 ? value.getNode(0) : null;
    }

    /**
    Adds the bodies, lights, cameras, background and images of the
    document to the scene, which owns them.
    @param baseUrl the URL of the document, for the URLs it names
    @param providerRef gives the files and images the document names; may be
    nullptr: then they are reported and left out
    @param diagnosticsRef where losses and problems are added; may be nullptr
    */
    /// BORROW: `providerRef`: provider of the caller, or null; valid during the import
    /// BORROW: `sceneRef`: scene of the caller, which receives the imported elements; valid during the import
    /// BORROW: `diagnosticsRef`: list of the caller, where the problems are added; may be null
    public static importScene(
        document: WrlDocument,
        baseUrl: string,
        providerRef: WrlResourceProvider | null,
        sceneRef: SimpleScene,
        diagnosticsRef: ArrayList<WrlDiagnostic>,
    ): void {
        /// OWN: released at the end of this function
        let expanded: WrlDocument | null = WrlPrototypeExpander.expand(document, baseUrl, providerRef, diagnosticsRef);
        let importer: WrlSceneImporter = new WrlSceneImporter(sceneRef, diagnosticsRef, providerRef, baseUrl);
        let roots: ArrayList<WrlNode> = expanded.getRootNodes();
        for (let i: number = 0; i < roots.size(); i++) {
            importer.importNode(roots.get(i), WrlSceneImporter.getYUpToZUp(), true);
        }
    }

    /**
    From VRML coordinates (Y up) to VITRAL ones (Z up): +90 degrees about X
    */
    public static getYUpToZUp(): Matrix4x4d {
        return new Matrix4x4d().axisRotation(Math.PI / 2.0, new Vector3Dd(1, 0, 0));
    }
}
