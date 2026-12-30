import { describe, expect, it } from "vitest";
import { VITRAL_REPOSITORY_ROOT } from "../../../ReaderTestPaths.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import type { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Cone } from "vsdk/toolkit/environment/geometry/volume/Cone.js";
import { DirectionalLight } from "vsdk/toolkit/environment/light/DirectionalLight.js";
import { ElevationGridSurface } from "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.js";
import { ExtrusionSurface } from "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.js";
import { File } from "../../../../../../main/java/io/File.js";
import { FilePersistenceElement } from "../../../../../../main/vsdk/toolkit/io/FilePersistenceElement.js";
import { IOException } from "java/io/IOException.js";
import type { Image } from "vsdk/toolkit/media/image/Image.js";
import type { Light } from "vsdk/toolkit/environment/light/Light.js";
import { PointCloud } from "vsdk/toolkit/environment/geometry/point/PointCloud.js";
import { PointLight } from "vsdk/toolkit/environment/light/PointLight.js";
import { PolygonMesh } from "vsdk/toolkit/environment/geometry/surface/PolygonMesh.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolylineSet } from "vsdk/toolkit/environment/geometry/curve/PolylineSet.js";
import { QuadMesh } from "vsdk/toolkit/environment/geometry/surface/QuadMesh.js";
import type { RGBPixel } from "vsdk/toolkit/media/image/RGBPixel.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { ReaderWrl } from "vsdk/toolkit/io/geometry/vrml/ReaderWrl.js";
import { SimpleBackground } from "vsdk/toolkit/environment/background/SimpleBackground.js";
import type { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { SimpleScene } from "vsdk/toolkit/environment/scene/SimpleScene.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { SpotLight } from "vsdk/toolkit/environment/light/SpotLight.js";
import { TriangleMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleMesh.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { WrlDiagnostic } from "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.js";
import type { WrlDocument } from "vsdk/toolkit/io/geometry/vrml/WrlDocument.js";
import { WrlSceneImporter } from "vsdk/toolkit/io/geometry/vrml/WrlSceneImporter.js";

class WrlSceneImporterTest {
    private static diagnosticsText(diagnostics: ArrayList<WrlDiagnostic>): string {
        let text: string = "";
        for (let i: number = 0; i < diagnostics.size(); i++) {
            text += diagnostics.get(i).toString();
            text += "\n";
        }
        return text;
    }

    /**
    Reads etc/geometry/vrml/<name> into the scene; the diagnostics of the import
    */
    private static importScene(name: string, scene: SimpleScene): ArrayList<WrlDiagnostic> {
        let url: string = String(VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml/") + name;
        let source: FilePersistenceElement | null;
        try {
            source = FilePersistenceElement.open(new File(url), "read");
        } catch (caught) {
            if (caught instanceof IOException) {
                source = null;
            } else {
                throw caught;
            }
        }
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        expect(source, String(url)).not.toBeNull();
        if (source === null) {
            return diagnostics;
        }
        let document: WrlDocument | null = ReaderWrl.readDocument(source, diagnostics);
        expect(document, String(WrlSceneImporterTest.diagnosticsText(diagnostics))).not.toBeNull();
        if (document !== null) {
            WrlSceneImporter.importScene(document, url, null, scene, diagnostics);
        }
        return diagnostics;
    }

    /**
    Reads a VRML text into the scene, as if from etc/geometry/vrml; the diagnostics of the import
    */
    private static importText(text: string, scene: SimpleScene): ArrayList<WrlDiagnostic> {
        let url: string = String(VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml/inline.wrl");
        let source: FilePersistenceElement | null = FilePersistenceElement.ofBytes(new TextEncoder().encode(text));
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let document: WrlDocument | null = ReaderWrl.readDocument(source, diagnostics);
        expect(document, String(WrlSceneImporterTest.diagnosticsText(diagnostics))).not.toBeNull();
        if (document !== null) {
            WrlSceneImporter.importScene(document, url, null, scene, diagnostics);
        }
        return diagnostics;
    }

    /**
    Elements of an array of a mesh; an array the mesh does not have is empty.
    C++ port note: there the arrays are lists, never absent
    */
    private static lengthOf(values: Float64Array | Int32Array | null): number {
        return values === null ? 0 : values.length;
    }

    private static expectNear(a: Vector3Dd, b: Vector3Dd, tolerance: number = WrlSceneImporterTest.TOLERANCE): void {
        expect(JavaMath.abs(a.x() - b.x())).toBeLessThanOrEqual(tolerance);
        expect(JavaMath.abs(a.y() - b.y())).toBeLessThanOrEqual(tolerance);
        expect(JavaMath.abs(a.z() - b.z())).toBeLessThanOrEqual(tolerance);
    }

    private static expectColor(color: ColorRgb, r: number, g: number, b: number): void {
        expect(JavaMath.abs(color.r() - r)).toBeLessThanOrEqual(WrlSceneImporterTest.TOLERANCE);
        expect(JavaMath.abs(color.g() - g)).toBeLessThanOrEqual(WrlSceneImporterTest.TOLERANCE);
        expect(JavaMath.abs(color.b() - b)).toBeLessThanOrEqual(WrlSceneImporterTest.TOLERANCE);
    }

    /**
    A VRML point (Y up) in VITRAL coordinates (Z up)
    */
    private static zUp(x: number, y: number, z: number): Vector3Dd {
        return new Vector3Dd(x, -z, y);
    }

    /**
    Where the body places a point of its geometry
    */
    private static placed(body: SimpleBody, local: Vector3Dd): Vector3Dd {
        return body.getAffinePlacement().multiply(local);
    }

    private static readonly TOLERANCE: number = 1e-9;

    public ImportsPrimitivesAsPrimitives(): void {
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = WrlSceneImporterTest.importScene("primitives.wrl", scene);
        expect(diagnostics.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(0);
        let bodies: ArrayList<SimpleBody> = scene.getSimpleBodies();
        expect(bodies.size()).toEqual(5);

        let box: Box | null = bodies.get(0).getGeometry() instanceof Box ? (bodies.get(0).getGeometry() as Box) : null;
        expect(box).not.toBeNull();
        WrlSceneImporterTest.expectNear(
            WrlSceneImporterTest.placed(bodies.get(0), new Vector3Dd(1, 0.5, 1.5)),
            WrlSceneImporterTest.zUp(-3.5, 0.5, 1.5),
        );
        WrlSceneImporterTest.expectColor(bodies.get(0).getMaterial()!.getDiffuse(), 0.8, 0.2, 0.2);

        let sphere: Sphere | null =
            bodies.get(1).getGeometry() instanceof Sphere ? (bodies.get(1).getGeometry() as Sphere) : null;
        expect(sphere).not.toBeNull();
        expect(sphere!.getRadius()).toEqual(1.25);
        WrlSceneImporterTest.expectNear(
            WrlSceneImporterTest.placed(bodies.get(1), new Vector3Dd(0, 0, 0)),
            WrlSceneImporterTest.zUp(-1.5, 0, 0),
        );
        expect(JavaMath.abs(bodies.get(1).getMaterial()!.getPhongExponent() - 64.0)).toBeLessThanOrEqual(
            WrlSceneImporterTest.TOLERANCE,
        );
        WrlSceneImporterTest.expectColor(bodies.get(1).getMaterial()!.getSpecular(), 1, 1, 1);

        // VITRAL's Cone stands on z = 0: its base centre and apex land where VRML puts them
        let cone: Cone | null =
            bodies.get(2).getGeometry() instanceof Cone ? (bodies.get(2).getGeometry() as Cone) : null;
        expect(cone).not.toBeNull();
        expect(cone!.getBottomRadius()).toEqual(1.0);
        expect(cone!.getTopRadius()).toEqual(0.0);
        expect(cone!.getHeight()).toEqual(3.0);
        WrlSceneImporterTest.expectNear(
            WrlSceneImporterTest.placed(bodies.get(2), new Vector3Dd(0, 0, 0)),
            WrlSceneImporterTest.zUp(1.5, -1.5, 0),
        );
        WrlSceneImporterTest.expectNear(
            WrlSceneImporterTest.placed(bodies.get(2), new Vector3Dd(0, 0, 3)),
            WrlSceneImporterTest.zUp(1.5, 1.5, 0),
        );
        expect(JavaMath.abs(bodies.get(2).getMaterial()!.getOpacity() - 0.75)).toBeLessThanOrEqual(
            WrlSceneImporterTest.TOLERANCE,
        );

        let cylinder: Cone | null =
            bodies.get(3).getGeometry() instanceof Cone ? (bodies.get(3).getGeometry() as Cone) : null;
        expect(cylinder).not.toBeNull();
        expect(cylinder!.getTopRadius()).toEqual(0.75);
        WrlSceneImporterTest.expectNear(
            WrlSceneImporterTest.placed(bodies.get(3), new Vector3Dd(0, 0, 2.5)),
            WrlSceneImporterTest.zUp(4.5, 1.25, 0),
        );
        WrlSceneImporterTest.expectColor(bodies.get(3).getMaterial()!.getAmbient(), 0.4, 0.4, 0.1);
        WrlSceneImporterTest.expectColor(bodies.get(3).getMaterial()!.getEmission(), 0.1, 0.1, 0);

        // No Appearance: unlit white
        WrlSceneImporterTest.expectColor(bodies.get(4).getMaterial()!.getEmission(), 1, 1, 1);
        WrlSceneImporterTest.expectColor(bodies.get(4).getMaterial()!.getDiffuse(), 0, 0, 0);

        expect(scene.getCameras().size()).toEqual(1);
        WrlSceneImporterTest.expectNear(scene.getActiveCamera().getPosition(), WrlSceneImporterTest.zUp(0, 1, 12));
        WrlSceneImporterTest.expectNear(scene.getActiveCamera().getFront(), new Vector3Dd(0, 1, 0));
    }

    public ComposesTransformsAndSharesGeometry(): void {
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = WrlSceneImporterTest.importScene("transforms.wrl", scene);
        expect(diagnostics.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(0);
        let bodies: ArrayList<SimpleBody> = scene.getSimpleBodies();
        expect(bodies.size()).toEqual(4);
        expect(bodies.get(0).getGeometry()).toEqual(bodies.get(1).getGeometry());
        expect(bodies.get(0).getGeometry()).toEqual(bodies.get(2).getGeometry());
        expect(bodies.get(0).getName() === "ball").toBe(true);

        WrlSceneImporterTest.expectNear(
            WrlSceneImporterTest.placed(bodies.get(0), new Vector3Dd(0, 0, 0)),
            WrlSceneImporterTest.zUp(-5, 0, 0),
        );
        // 90 degrees about +Z around (1, 0, 0) takes the origin to (1, -1, 0)
        WrlSceneImporterTest.expectNear(
            WrlSceneImporterTest.placed(bodies.get(1), new Vector3Dd(0, 0, 0)),
            WrlSceneImporterTest.zUp(1, -1, 0),
        );
        // The scaled sphere keeps its orientation (no reflection)
        expect(bodies.get(2).getAffinePlacement().determinant()).toBeGreaterThan(0.0);
        // Four nested levels: centre (0, 5, 0), half the size
        WrlSceneImporterTest.expectNear(
            WrlSceneImporterTest.placed(bodies.get(3), new Vector3Dd(0, 0, 0)),
            WrlSceneImporterTest.zUp(0, 5, 0),
        );
        let edge: Vector3Dd = WrlSceneImporterTest.placed(bodies.get(3), new Vector3Dd(1, 0, 0)).subtract(
            WrlSceneImporterTest.placed(bodies.get(3), new Vector3Dd(0, 0, 0)),
        );
        expect(JavaMath.abs(edge.length() - 0.5)).toBeLessThanOrEqual(WrlSceneImporterTest.TOLERANCE);
    }

    /**
    The quarter colors of earthPixel.wrl, sampled where VRML puts them (6.43: u = 0 at -Z, counterclockwise from +Y)
    */
    public SphereTextureFollowsTheVrmlConvention(): void {
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = WrlSceneImporterTest.importScene("earthPixel.wrl", scene);
        expect(diagnostics.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(0);
        expect(scene.getSimpleBodies().size()).toEqual(1);
        let body: SimpleBody = scene.getSimpleBodies().get(0);
        let texture: Image | null = body.getTexture();
        expect(texture).not.toBeNull();
        expect(texture!.getXSize()).toEqual(8);
        expect(texture!.getYSize()).toEqual(4);

        let s: number = JavaMath.sqrt(0.5);
        // VRML direction, expected u, and the red, green and blue of its quarter
        let samples: Float64Array[] = [
            new Float64Array([-s, 0, -s, 0.125, 0xc0, 0x00]),
            new Float64Array([-s, 0, s, 0.375, 0x00, 0xc0]),
            new Float64Array([s, 0, s, 0.625, 0x00, 0x00]),
            new Float64Array([s, 0, -s, 0.875, 0xc0, 0xc0]),
        ];
        for (let i: number = 0; i < 4; i++) {
            let direction: Vector3Dd = WrlSceneImporterTest.zUp(samples[i]![0]!, samples[i]![1]!, samples[i]![2]!);
            let hit: RayHit = new RayHit(RayHit.DETAIL_UV, false);
            expect(
                body.doIntersectionFirstHit(Ray.fromAffine(direction.multiply(20.0), direction.multiply(-1.0)), hit),
            ).toBe(true);
            let u: number = hit.getU() - JavaMath.floor(hit.getU());
            expect(JavaMath.abs(u - samples[i]![3]!), String("sample " + i)).toBeLessThanOrEqual(1e-6);
            expect(JavaMath.abs(hit.getV() - 0.5)).toBeLessThanOrEqual(1e-6);
            // The row the shaders sample: row 0 at v = 1
            let pixel: RGBPixel = texture!.getPixelRgb(Math.trunc(u * 8.0), Math.trunc((1.0 - hit.getV()) * 4.0));
            expect(pixel.getR() & 0xff, String("sample " + i)).toEqual(samples[i]![4]);
            expect(pixel.getG() & 0xff, String("sample " + i)).toEqual(samples[i]![5]);
        }
        // The lighter top row is up (+Y in VRML)
        let up: Vector3Dd = WrlSceneImporterTest.zUp(0.1, 1, 0).normalized();
        let hit: RayHit = new RayHit(RayHit.DETAIL_UV, false);
        expect(body.doIntersectionFirstHit(Ray.fromAffine(up.multiply(20.0), up.multiply(-1.0)), hit)).toBe(true);
        expect(hit.getV()).toBeGreaterThan(0.75);
        let pixel: RGBPixel = texture!.getPixelRgb(0, Math.trunc((1.0 - hit.getV()) * 4.0));
        expect(pixel.getR() & 0xff).toEqual(0xff);
    }

    public ImportsLightsCamerasAndReportsLosses(): void {
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = WrlSceneImporterTest.importScene("lightsAndBackground.wrl", scene);
        let lights: ArrayList<Light> = scene.getLights();
        expect(lights.size()).toEqual(3);
        let point: PointLight | null = lights.get(0) instanceof PointLight ? (lights.get(0) as PointLight) : null;
        expect(point).not.toBeNull();
        WrlSceneImporterTest.expectNear(point!.getPosition(), WrlSceneImporterTest.zUp(0, 5, 0));
        WrlSceneImporterTest.expectColor(point!.getEmission(), 0.8, 0.72, 0.64);
        let spot: SpotLight | null = lights.get(1) instanceof SpotLight ? (lights.get(1) as SpotLight) : null;
        expect(spot).not.toBeNull();
        expect(JavaMath.abs(spot!.getRadius() - JavaMath.cos(0.5))).toBeLessThanOrEqual(WrlSceneImporterTest.TOLERANCE);
        expect(JavaMath.abs(spot!.getFalloff() - JavaMath.cos(0.7))).toBeLessThanOrEqual(
            WrlSceneImporterTest.TOLERANCE,
        );
        WrlSceneImporterTest.expectNear(
            spot!.getPointsAt().subtract(spot!.getPosition()),
            WrlSceneImporterTest.zUp(-0.5, -1, -0.5),
        );
        expect(lights.get(2) instanceof DirectionalLight ? (lights.get(2) as DirectionalLight) : null).not.toBeNull();

        expect(scene.getCameras().size()).toEqual(2);
        expect(scene.getActiveCamera()).toEqual(scene.getCameras().get(0));
        expect(scene.getCameras().get(1).getName()! === "Side").toBe(true);
        expect(scene.getSimpleBodies().size()).toEqual(2);
        expect(
            scene.getActiveBackground() instanceof SimpleBackground
                ? (scene.getActiveBackground() as SimpleBackground)
                : null,
        ).not.toBeNull();

        // Panorama URLs, Fog, the PointLight attenuation, the DirectionalLight ambientIntensity and scope
        let lines: Int32Array = new Int32Array([15, 36, 38, 50, 50]);
        expect(diagnostics.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(5);
        for (let i: number = 0; i < 5; i++) {
            expect(diagnostics.get(i).isError()).toBe(false);
            expect(diagnostics.get(i).getLine(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(
                lines[i],
            );
        }
    }

    public BehaviourHasNoEffectOnTheScene(): void {
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = WrlSceneImporterTest.importScene("behaviourKept.wrl", scene);
        expect(scene.getSimpleBodies().size()).toEqual(2);
        expect(scene.getLights().size()).toEqual(0);
        // Sound and MovieTexture
        expect(diagnostics.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(2);
    }

    public ImportsEveryCombinationOfCapsAsTheParts(): void {
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = WrlSceneImporterTest.importScene("capsCombinations.wrl", scene);
        expect(diagnostics.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(0);
        let bodies: ArrayList<SimpleBody> = scene.getSimpleBodies();
        expect(bodies.size()).toEqual(12);

        // Cylinders: side, top and bottom in binary order, TRUE first; then Cones: side and bottom
        for (let i: number = 0; i < 12; i++) {
            let cone: Cone | null =
                bodies.get(i).getGeometry() instanceof Cone ? (bodies.get(i).getGeometry() as Cone) : null;
            expect(cone, String(i)).not.toBeNull();
            let cylinder: boolean = i < 8;
            let k: number = cylinder ? i : i - 8;
            let side: boolean = cylinder ? k < 4 : k < 2;
            let top: boolean = cylinder && k % 4 < 2;
            let bottom: boolean = k % 2 === 0;
            expect(cone!.hasSide(), String(i)).toEqual(side);
            expect(cone!.hasTop(), String(i)).toEqual(top);
            expect(cone!.hasBottom(), String(i)).toEqual(bottom);
            expect(cone!.isClosed(), String(i)).toEqual(cylinder ? i === 0 : k === 0);
            // VRML's top, at y = h/2, is VITRAL's z = height
            let translation: Vector3Dd = cylinder
                ? WrlSceneImporterTest.zUp(2 * k, 3, 0)
                : WrlSceneImporterTest.zUp(2 * k, 0, 0);
            WrlSceneImporterTest.expectNear(
                WrlSceneImporterTest.placed(bodies.get(i), new Vector3Dd(0, 0, cone!.getHeight())),
                translation.add(WrlSceneImporterTest.zUp(0, 0.75, 0)),
            );
        }
    }

    public ImportsFaceSetsWithoutSplittingTheirFaces(): void {
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = WrlSceneImporterTest.importScene("indexedFaceSets.wrl", scene);
        let bodies: ArrayList<SimpleBody> = scene.getSimpleBodies();
        expect(bodies.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(8);

        // triangles: the last face has no -1
        let triangles: TriangleMesh | null =
            bodies.get(0).getGeometry() instanceof TriangleMesh ? (bodies.get(0).getGeometry() as TriangleMesh) : null;
        expect(triangles).not.toBeNull();
        expect(triangles!.getNumVertices()).toEqual(4);
        expect(triangles!.getNumTriangles()).toEqual(2);
        expect(WrlSceneImporterTest.lengthOf(triangles!.getVertexNormals()!)).toEqual(0);

        // quads: a cube with a color per vertex
        let quads: QuadMesh | null =
            bodies.get(1).getGeometry() instanceof QuadMesh ? (bodies.get(1).getGeometry() as QuadMesh) : null;
        expect(quads).not.toBeNull();
        expect(quads!.getNumVertices()).toEqual(8);
        expect(quads!.getNumQuads()).toEqual(6);
        expect(WrlSceneImporterTest.lengthOf(quads!.getVertexColors()!)).toEqual(24);
        expect(quads!.getVertexColors()![3 * 5]).toEqual(1.0);
        expect(quads!.getVertexColors()![3 * 5 + 1]).toEqual(0.0);
        expect(quads!.getVertexColors()![3 * 5 + 2]).toEqual(1.0);

        // mixed and concave: polygons kept
        let mixed: PolygonMesh | null =
            bodies.get(2).getGeometry() instanceof PolygonMesh ? (bodies.get(2).getGeometry() as PolygonMesh) : null;
        expect(mixed).not.toBeNull();
        expect(mixed!.getVertexCount()).toEqual(12);
        expect(mixed!.getFaceCount()).toEqual(3);
        expect(mixed!.getFace(0).size()).toEqual(5);
        expect(mixed!.getFace(1).size()).toEqual(4);
        expect(mixed!.getFace(2).size()).toEqual(3);
        expect(mixed!.isConvex()).toBe(true);
        expect(mixed!.isSolid()).toBe(false);
        let concave: PolygonMesh | null =
            bodies.get(3).getGeometry() instanceof PolygonMesh ? (bodies.get(3).getGeometry() as PolygonMesh) : null;
        expect(concave).not.toBeNull();
        expect(concave!.getVertexCount()).toEqual(6);
        expect(concave!.getFace(0).size()).toEqual(6);
        expect(concave!.isConvex()).toBe(false);

        // faceColors: points 1 and 2 are on faces of different colors, so they are split
        let faceColors: QuadMesh | null =
            bodies.get(4).getGeometry() instanceof QuadMesh ? (bodies.get(4).getGeometry() as QuadMesh) : null;
        expect(faceColors).not.toBeNull();
        expect(faceColors!.getNumVertices()).toEqual(8);
        expect(faceColors!.getNumQuads()).toEqual(2);
        // First face blue (colorIndex 1), second red
        expect(faceColors!.getVertexColors()![2]).toEqual(1.0);
        expect(faceColors!.getVertexColors()![3 * 4]).toEqual(1.0);
        expect(faceColors!.getQuadIndices()![4]).toEqual(6);
        expect(faceColors!.getQuadIndices()![7]).toEqual(7);

        // explicitNormals: normals kept; ccw FALSE reverses the faces
        let bent: QuadMesh | null =
            bodies.get(5).getGeometry() instanceof QuadMesh ? (bodies.get(5).getGeometry() as QuadMesh) : null;
        expect(bent).not.toBeNull();
        expect(WrlSceneImporterTest.lengthOf(bent!.getVertexNormals()!)).toEqual(12);
        expect(bent!.getVertexNormals()![0]).toEqual(-0.3);
        let clockwise: QuadMesh | null =
            bodies.get(6).getGeometry() instanceof QuadMesh ? (bodies.get(6).getGeometry() as QuadMesh) : null;
        expect(clockwise).not.toBeNull();
        expect(clockwise!.getQuadIndices()![0]).toEqual(3);
        expect(clockwise!.getQuadIndices()![3]).toEqual(0);

        // texturedQuad: texture coordinates through texCoordIndex
        let textured: QuadMesh | null =
            bodies.get(7).getGeometry() instanceof QuadMesh ? (bodies.get(7).getGeometry() as QuadMesh) : null;
        expect(textured).not.toBeNull();
        expect(WrlSceneImporterTest.lengthOf(textured!.getVertexUvs()!)).toEqual(8);
        expect(textured!.getVertexUvs()![4]).toEqual(1.0);
        expect(textured!.getVertexUvs()![5]).toEqual(1.0);

        // Only the crease angle without normals is a loss of the face sets
        let text: string = WrlSceneImporterTest.diagnosticsText(diagnostics);
        expect(JavaTestSupport.containsAll(text, "creaseAngle is not applied"), String(text)).toBe(true);
        expect(JavaTestSupport.containsAny(text, "faces with fewer than 3"), String(text)).toBe(false);
        expect(JavaTestSupport.containsAny(text, "IndexedFaceSet is not imported"), String(text)).toBe(false);
    }

    public ImportsElevationGridsAsSurfaces(): void {
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = WrlSceneImporterTest.importScene("elevationGrid.wrl", scene);
        let bodies: ArrayList<SimpleBody> = scene.getSimpleBodies();
        expect(bodies.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(2);

        let first: ElevationGridSurface | null =
            bodies.get(0).getGeometry() instanceof ElevationGridSurface
                ? (bodies.get(0).getGeometry() as ElevationGridSurface)
                : null;
        expect(first).not.toBeNull();
        expect(first!.getXDimension()).toEqual(5);
        expect(first!.getZDimension()).toEqual(4);
        expect(first!.getZSpacing()).toEqual(1.25);
        expect(first!.getHeight(2, 1)).toEqual(1.5);
        expect(first!.getColors().size()).toEqual(20);
        expect(first!.isColorPerVertex()).toBe(true);
        expect(first!.isSolid()).toBe(false);
        expect(first!.getPolygonCount()).toEqual(2 * 4 * 3);
        // Point (2, 1) of the grid, in VITRAL's Z up
        WrlSceneImporterTest.expectNear(
            WrlSceneImporterTest.placed(bodies.get(0), new Vector3Dd(2, 1.5, 1.25)),
            WrlSceneImporterTest.zUp(2, 1.5, 1.25),
        );

        let second: ElevationGridSurface | null =
            bodies.get(1).getGeometry() instanceof ElevationGridSurface
                ? (bodies.get(1).getGeometry() as ElevationGridSurface)
                : null;
        expect(second).not.toBeNull();
        expect(second!.isColorPerVertex()).toBe(false);
        expect(second!.getColors().size()).toEqual(4);

        expect(diagnostics.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(1);
        expect(JavaTestSupport.containsAll(String(diagnostics.get(0).getMessage()), "creaseAngle")).toBe(true);
    }

    public ImportsExtrusionsAsSurfaces(): void {
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = WrlSceneImporterTest.importScene("extrusion.wrl", scene);
        let bodies: ArrayList<SimpleBody> = scene.getSimpleBodies();
        expect(bodies.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(4);
        for (let i: number = 0; i < 4; i++) {
            expect(
                bodies.get(i).getGeometry() instanceof ExtrusionSurface
                    ? (bodies.get(i).getGeometry() as ExtrusionSurface)
                    : null,
            ).not.toBeNull();
        }
        let defaults: ExtrusionSurface | null =
            bodies.get(0).getGeometry() instanceof ExtrusionSurface
                ? (bodies.get(0).getGeometry() as ExtrusionSurface)
                : null;
        expect(defaults!.getCrossSection().size()).toEqual(5);
        expect(defaults!.getSpine().size()).toEqual(2);
        expect(defaults!.hasBeginCap()).toBe(true);
        let vase: ExtrusionSurface | null =
            bodies.get(1).getGeometry() instanceof ExtrusionSurface
                ? (bodies.get(1).getGeometry() as ExtrusionSurface)
                : null;
        expect(vase!.getScales().size()).toEqual(5);
        expect(vase!.hasEndCap()).toBe(false);
        let twisted: ExtrusionSurface | null =
            bodies.get(3).getGeometry() instanceof ExtrusionSurface
                ? (bodies.get(3).getGeometry() as ExtrusionSurface)
                : null;
        expect(twisted!.getOrientationAngles().size()).toEqual(4);
        expect(twisted!.getOrientationAngles().get(3)).toEqual(1.5);

        // The ring is closed: its boundary representation is a solid
        let ring: ExtrusionSurface | null =
            bodies.get(2).getGeometry() instanceof ExtrusionSurface
                ? (bodies.get(2).getGeometry() as ExtrusionSurface)
                : null;
        let solid: PolyhedralBoundedSolid | null = ring!.exportToPolyhedralBoundedSolid();
        expect(solid).not.toBeNull();

        expect(diagnostics.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(1);
        expect(JavaTestSupport.containsAll(String(diagnostics.get(0).getMessage()), "creaseAngle")).toBe(true);
    }

    public ImportsLinesAndPointsWithAPickRadius(): void {
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = WrlSceneImporterTest.importScene("linesAndPoints.wrl", scene);
        let bodies: ArrayList<SimpleBody> = scene.getSimpleBodies();
        expect(bodies.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(3);
        expect(diagnostics.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(0);

        let first: PolylineSet | null =
            bodies.get(0).getGeometry() instanceof PolylineSet ? (bodies.get(0).getGeometry() as PolylineSet) : null;
        expect(first).not.toBeNull();
        expect(first!.getPolylines().size()).toEqual(2);
        expect(first!.getPolylines().get(1).size()).toEqual(5);
        expect(first!.isColorPerVertex()).toBe(true);
        expect(first!.getColors().size()).toEqual(8);
        expect(first!.getColors().get(4).r()).toEqual(0.0);
        expect(first!.getColors().get(4).b()).toEqual(1.0);
        // A two hundredth of the diagonal of the points' box, 3 x 3
        expect(JavaMath.abs(first!.getPickRadius() - JavaMath.sqrt(18.0) / 200.0)).toBeLessThanOrEqual(1e-12);
        expect(first!.getSegmentCount()).toEqual(3 + 4);

        let second: PolylineSet | null =
            bodies.get(1).getGeometry() instanceof PolylineSet ? (bodies.get(1).getGeometry() as PolylineSet) : null;
        expect(second).not.toBeNull();
        expect(second!.isColorPerVertex()).toBe(false);
        expect(second!.getColors().size()).toEqual(2);
        expect(second!.getColors().get(1).b()).toEqual(1.0);

        let cloud: PointCloud | null =
            bodies.get(2).getGeometry() instanceof PointCloud ? (bodies.get(2).getGeometry() as PointCloud) : null;
        expect(cloud).not.toBeNull();
        expect(cloud!.getPoints().size()).toEqual(8);
        expect(cloud!.getColors().size()).toEqual(8);
        WrlSceneImporterTest.expectNear(
            WrlSceneImporterTest.placed(bodies.get(2), new Vector3Dd(1, 1, 1)),
            WrlSceneImporterTest.zUp(4, 0, 1),
        );

        // Lines and points without a Material are unlit white
        expect(bodies.get(0).getMaterial()!.getEmission().r()).toEqual(1.0);
        expect(bodies.get(0).getMaterial()!.getDiffuse().r()).toEqual(0.0);
    }

    public LineColorsSplitPointsAndMaterialsAreEmissiveOnly(): void {
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = WrlSceneImporterTest.importText(
            "#VRML V2.0 utf8\n" +
                "Shape {\n" +
                "  appearance Appearance { material Material { diffuseColor 1 0 0 emissiveColor 0 0.5 0 } }\n" +
                "  geometry IndexedLineSet {\n" +
                "    coord Coordinate { point [ 0 0 0, 1 0 0, 2 0 0 ] }\n" +
                "    coordIndex [ 0 1 -1, 1 2 -1, 0 -1, 2 7 -1 ]\n" +
                "    color Color { color [ 1 0 0, 0 1 0, 0 0 1 ] }\n" +
                "    colorIndex [ 0 1 -1, 2 0 -1 ]\n" +
                "  }\n" +
                "}\n",
            scene,
        );
        let bodies: ArrayList<SimpleBody> = scene.getSimpleBodies();
        expect(bodies.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(1);
        let lines: PolylineSet | null =
            bodies.get(0).getGeometry() instanceof PolylineSet ? (bodies.get(0).getGeometry() as PolylineSet) : null;
        expect(lines).not.toBeNull();
        // Point 1 is green in the first polyline and blue in the second: it is split
        expect(lines!.getPoints().size()).toEqual(4);
        expect(lines!.getPolylines().get(1).get(0)).toEqual(3);
        expect(lines!.getColors().get(1).g()).toEqual(1.0);
        expect(lines!.getColors().get(3).b()).toEqual(1.0);
        expect(lines!.getColors().get(2).r()).toEqual(1.0);
        expect(bodies.get(0).getMaterial()!.getDiffuse().r()).toEqual(0.0);
        expect(bodies.get(0).getMaterial()!.getEmission().g()).toEqual(0.5);
        // The single point and the index out of range
        expect(diagnostics.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(1);
        expect(JavaTestSupport.containsAll(String(diagnostics.get(0).getMessage()), "are dropped: 2")).toBe(true);
    }

    public ImportsNonUniformScales(): void {
        // As in NIST's TextureTransform tests: the inverse of this placement used to
        // end in a last row off [0 0 0 1] by a rounding, and the Shape was left out
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = WrlSceneImporterTest.importText(
            "#VRML V2.0 utf8\n" +
                "Transform {\n" +
                "  scale 0.615111 0.615111 0.615112\n" +
                "  translation -8 -3 2\n" +
                "  children Shape { geometry Box { } }\n" +
                "}\n",
            scene,
        );
        let bodies: ArrayList<SimpleBody> = scene.getSimpleBodies();
        expect(bodies.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(1);
        expect(diagnostics.size(), String(WrlSceneImporterTest.diagnosticsText(diagnostics))).toEqual(0);
        WrlSceneImporterTest.expectNear(
            WrlSceneImporterTest.placed(bodies.get(0), new Vector3Dd(1, 1, 1)),
            WrlSceneImporterTest.zUp(-8 + 0.615111, -3 + 0.615111, 2 + 0.615112),
        );
    }
}

/** AssertJ's size and contains checks over Java strings, arrays and collections */
class JavaTestSupport {
    private static elements(value: unknown): unknown[] {
        if (typeof value === "string") {
            return [value];
        }
        return Array.from(value as Iterable<unknown>);
    }

    private static has(container: unknown, element: unknown): boolean {
        if (typeof container === "string") {
            return container.includes(element as string);
        }
        return JavaTestSupport.elements(container).some(
            (candidate) =>
                candidate === element ||
                (candidate !== null &&
                    typeof candidate === "object" &&
                    typeof (candidate as { equals?: unknown }).equals === "function" &&
                    (candidate as { equals(other: unknown): boolean }).equals(element)),
        );
    }

    public static sizeOf(value: unknown): number {
        if (typeof value === "string") {
            return value.length;
        }
        const sized = value as { size?: unknown; length?: unknown };
        return typeof sized.size === "function" ? (sized.size as () => number).call(value) : (sized.length as number);
    }

    public static containsAll(container: unknown, ...elements: unknown[]): boolean {
        return elements.every((element) => JavaTestSupport.has(container, element));
    }

    public static containsAny(container: unknown, ...elements: unknown[]): boolean {
        return elements.some((element) => JavaTestSupport.has(container, element));
    }
}

describe("WrlSceneImporterTest", () => {
    it("ImportsPrimitivesAsPrimitives", () => {
        new WrlSceneImporterTest().ImportsPrimitivesAsPrimitives();
    });
    it("ComposesTransformsAndSharesGeometry", () => {
        new WrlSceneImporterTest().ComposesTransformsAndSharesGeometry();
    });
    it("SphereTextureFollowsTheVrmlConvention", () => {
        new WrlSceneImporterTest().SphereTextureFollowsTheVrmlConvention();
    });
    it("ImportsLightsCamerasAndReportsLosses", () => {
        new WrlSceneImporterTest().ImportsLightsCamerasAndReportsLosses();
    });
    it("BehaviourHasNoEffectOnTheScene", () => {
        new WrlSceneImporterTest().BehaviourHasNoEffectOnTheScene();
    });
    it("ImportsEveryCombinationOfCapsAsTheParts", () => {
        new WrlSceneImporterTest().ImportsEveryCombinationOfCapsAsTheParts();
    });
    it("ImportsFaceSetsWithoutSplittingTheirFaces", () => {
        new WrlSceneImporterTest().ImportsFaceSetsWithoutSplittingTheirFaces();
    });
    it("ImportsElevationGridsAsSurfaces", () => {
        new WrlSceneImporterTest().ImportsElevationGridsAsSurfaces();
    });
    it("ImportsExtrusionsAsSurfaces", () => {
        new WrlSceneImporterTest().ImportsExtrusionsAsSurfaces();
    });
    it("ImportsLinesAndPointsWithAPickRadius", () => {
        new WrlSceneImporterTest().ImportsLinesAndPointsWithAPickRadius();
    });
    it("LineColorsSplitPointsAndMaterialsAreEmissiveOnly", () => {
        new WrlSceneImporterTest().LineColorsSplitPointsAndMaterialsAreEmissiveOnly();
    });
    it("ImportsNonUniformScales", () => {
        new WrlSceneImporterTest().ImportsNonUniformScales();
    });
});
