import { describe, expect, it } from "vitest";
import { VITRAL_REPOSITORY_ROOT } from "../../../ReaderTestPaths.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Cone } from "vsdk/toolkit/environment/geometry/volume/Cone.js";
import { DirectionalLight } from "vsdk/toolkit/environment/light/DirectionalLight.js";
import { ElevationGridSurface } from "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.js";
import { ExtrusionSurface } from "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.js";
import { File } from "../../../../../../main/java/io/File.js";
import { FilePersistenceElement } from "../../../../../../main/vsdk/toolkit/io/FilePersistenceElement.js";
import type { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { IOException } from "java/io/IOException.js";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { PointCloud } from "vsdk/toolkit/environment/geometry/point/PointCloud.js";
import { PointLight } from "vsdk/toolkit/environment/light/PointLight.js";
import { PolygonMesh } from "vsdk/toolkit/environment/geometry/surface/PolygonMesh.js";
import { PolylineSet } from "vsdk/toolkit/environment/geometry/curve/PolylineSet.js";
import { QuadMesh } from "vsdk/toolkit/environment/geometry/surface/QuadMesh.js";
import { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";
import { RGBPixel } from "vsdk/toolkit/media/image/RGBPixel.js";
import { ReaderWrl } from "vsdk/toolkit/io/geometry/vrml/ReaderWrl.js";
import { SimpleBackground } from "vsdk/toolkit/environment/background/SimpleBackground.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { SimpleScene } from "vsdk/toolkit/environment/scene/SimpleScene.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { SpotLight } from "vsdk/toolkit/environment/light/SpotLight.js";
import { TriangleMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleMesh.js";
import { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { WriterWrl } from "vsdk/toolkit/io/geometry/vrml/WriterWrl.js";
import type { WrlDiagnostic } from "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.js";
import type { WrlDocument } from "vsdk/toolkit/io/geometry/vrml/WrlDocument.js";
import { WrlExportConfiguration } from "vsdk/toolkit/io/geometry/vrml/WrlExportConfiguration.js";
import { WrlSceneExporter } from "vsdk/toolkit/io/geometry/vrml/WrlSceneExporter.js";
import { WrlSceneImporter } from "vsdk/toolkit/io/geometry/vrml/WrlSceneImporter.js";

class WrlSceneExporterTest {
    private static diagnosticsText(diagnostics: ArrayList<WrlDiagnostic>): string {
        let text: string = "";
        for (let i: number = 0; i < diagnostics.size(); i++) {
            text += diagnostics.get(i).toString();
            text += "\n";
        }
        return text;
    }

    private static write(document: WrlDocument, significantDigits: number): string {
        let output: ByteArrayOutputStream = new ByteArrayOutputStream();
        let target: FilePersistenceElement;
        try {
            target = new FilePersistenceElement(output);
        } catch (caught) {
            if (caught instanceof IOException) {
                const e = caught;
                throw new IllegalStateException(String(e));
            } else {
                throw caught;
            }
        }
        expect(WriterWrl.writeDocument(document, target, significantDigits)).toBe(true);
        return new TextDecoder().decode(output.toByteArray());
    }

    /**
    The scene as VRML text; the losses go to the diagnostics
    */

    private static exportText(
        scene: SimpleScene,
        diagnostics: ArrayList<WrlDiagnostic>,
        configuration: WrlExportConfiguration = new WrlExportConfiguration(),
    ): string {
        let document: WrlDocument | null = WrlSceneExporter.exportScene(scene, configuration, diagnostics);
        let text: string = WrlSceneExporterTest.write(document!, configuration.getSignificantDigits());
        return text;
    }

    private static read(text: string, diagnostics: ArrayList<WrlDiagnostic>): WrlDocument | null {
        let source: FilePersistenceElement | null = FilePersistenceElement.ofBytes(new TextEncoder().encode(text));
        let document: WrlDocument | null = ReaderWrl.readDocument(source, diagnostics);
        expect(document, WrlSceneExporterTest.diagnosticsText(diagnostics)).not.toBeNull();
        return document;
    }

    private static importText(text: string, scene: SimpleScene): ArrayList<WrlDiagnostic> {
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let document: WrlDocument | null = WrlSceneExporterTest.read(text, diagnostics);
        if (document !== null) {
            WrlSceneImporter.importScene(document, "", null, scene, diagnostics);
        }
        return diagnostics;
    }

    private static importFile(name: string, scene: SimpleScene): ArrayList<WrlDiagnostic> {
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
        if (document !== null) {
            WrlSceneImporter.importScene(document, url, null, scene, diagnostics);
        }
        return diagnostics;
    }

    private static contains(text: string, part: string): boolean {
        return text.includes(part);
    }

    private static occurrences(text: string, part: string): number {
        let count: number = 0;
        for (let at: number = text.indexOf(part); at !== -1; at = text.indexOf(part, at + 1)) {
            count++;
        }
        return count;
    }

    private static reported(diagnostics: ArrayList<WrlDiagnostic>, part: string): boolean {
        for (let i: number = 0; i < diagnostics.size(); i++) {
            if (WrlSceneExporterTest.contains(diagnostics.get(i).getMessage(), part)) {
                return true;
            }
        }
        return false;
    }

    private static expectNear(a: Vector3Dd, b: Vector3Dd, tolerance: number = WrlSceneExporterTest.TOLERANCE): void {
        expect(JavaMath.abs(a.x() - b.x())).toBeLessThanOrEqual(tolerance);
        expect(JavaMath.abs(a.y() - b.y())).toBeLessThanOrEqual(tolerance);
        expect(JavaMath.abs(a.z() - b.z())).toBeLessThanOrEqual(tolerance);
    }

    private static expectColorNear(a: ColorRgb, b: ColorRgb): void {
        expect(JavaMath.abs(a.r() - b.r())).toBeLessThanOrEqual(WrlSceneExporterTest.TOLERANCE);
        expect(JavaMath.abs(a.g() - b.g())).toBeLessThanOrEqual(WrlSceneExporterTest.TOLERANCE);
        expect(JavaMath.abs(a.b() - b.b())).toBeLessThanOrEqual(WrlSceneExporterTest.TOLERANCE);
    }

    private static expectMatrixNear(
        a: Matrix4x4d,
        b: Matrix4x4d,
        tolerance: number = WrlSceneExporterTest.TOLERANCE,
    ): void {
        for (let row: number = 0; row < 4; row++) {
            for (let column: number = 0; column < 4; column++) {
                expect(
                    JavaMath.abs(a.get(row, column) - b.get(row, column)),
                    String(row + ", " + column),
                ).toBeLessThanOrEqual(tolerance);
            }
        }
    }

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
    A different placement for each body, with rotations and a non-uniform scale along rotated axes
    */
    private static placementOf(index: number): Matrix4x4d {
        return new Matrix4x4d()
            .translation(index, 2.0 - index, 0.5 * index)
            .multiply(new Matrix4x4d().axisRotation(0.3 + 0.2 * index, new Vector3Dd(1, 2, 3).normalized()))
            .multiply(new Matrix4x4d().scale(1.0 + 0.1 * index, 2.0, 0.5))
            .multiply(new Matrix4x4d().axisRotation(0.4, new Vector3Dd(0, 1, 1).normalized()));
    }

    private static materialOf(index: number): SimpleMaterial {
        let diffuse: ColorRgb = new ColorRgb(0.8, 0.1 * index, 0.3);
        return new SimpleMaterial(
            new SimpleMaterial()
                .withName(String("paint") + String(index))
                .withAmbient(new ColorRgb(0.25 * diffuse.r(), 0.25 * diffuse.g(), 0.25 * diffuse.b()))
                .withDiffuse(diffuse)
                .withSpecular(new ColorRgb(0.5, 0.5, 0.5))
                .withEmission(new ColorRgb(0.0, 0.05, 0.0))
                .withPhongExponent(32.0)
                .withOpacity(0.75),
        );
    }

    private static addBody(scene: SimpleScene, geometry: Geometry, placement: Matrix4x4d, name: string): SimpleBody {
        let body: SimpleBody = new SimpleBody();
        body.setGeometry(geometry);
        expect(body.setAffinePlacement(placement, WrlSceneExporterTest.affineInverse(placement))).toEqual(
            AffinePlacementStatus.Valid,
        );
        body.setName(name);
        scene.addBody(body);
        return body;
    }

    private static vectors(values: Float64Array, count: number): ArrayList<Vector3Dd> {
        let list: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        for (let i: number = 0; i < count; i++) {
            list.add(new Vector3Dd(values[3 * i]!, values[3 * i + 1]!, values[3 * i + 2]!));
        }
        return list;
    }

    private static indexes(...values: number[]): ArrayList<number> {
        let list: ArrayList<number> = new ArrayList<number>();
        for (const value of values) {
            list.add(value);
        }
        return list;
    }

    private static tetrahedron(): TriangleMesh {
        let points: Float64Array = new Float64Array([0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1]);
        let triangles: Int32Array = new Int32Array([0, 2, 1, 0, 1, 3, 0, 3, 2, 1, 2, 3]);
        let mesh: TriangleMesh = new TriangleMesh();
        mesh.initVertexPositionsArray(4);
        for (let i: number = 0; i < 12; i++) {
            mesh.getVertexPositions()![i] = points[i]!;
        }
        mesh.initTriangleArrays(4);
        for (let i: number = 0; i < 12; i++) {
            mesh.getTriangleIndexes()![i] = triangles[i]!;
        }
        mesh.calculateNormals();
        return mesh;
    }

    private static cube(): QuadMesh {
        let points: Float64Array = new Float64Array([
            0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1,
        ]);
        let mesh: QuadMesh = new QuadMesh();
        mesh.initVertexPositionsArray(8);
        for (let i: number = 0; i < 24; i++) {
            mesh.getVertexPositions()![i] = points[i]!;
        }
        mesh.initQuadArrays(6);
        mesh.setQuadAt(0, 0, 3, 2, 1);
        mesh.setQuadAt(1, 4, 5, 6, 7);
        mesh.setQuadAt(2, 0, 1, 5, 4);
        mesh.setQuadAt(3, 1, 2, 6, 5);
        mesh.setQuadAt(4, 2, 3, 7, 6);
        mesh.setQuadAt(5, 3, 0, 4, 7);
        return mesh;
    }

    /**
    A pentagon and a triangle with a color per vertex
    */
    private static polygons(): PolygonMesh {
        let points: Float64Array = new Float64Array([0, 0, 0, 2, 0, 0, 3, 1, 0, 1, 2, 0, -1, 1, 0, 1, 1, 1]);
        let faces: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        faces.add(WrlSceneExporterTest.indexes(0, 1, 2, 3, 4));
        faces.add(WrlSceneExporterTest.indexes(1, 5, 2));
        let colors: ArrayList<ColorRgb> = new ArrayList<ColorRgb>();
        for (let i: number = 0; i < 6; i++) {
            colors.add(new ColorRgb(0.1 * i, 0.5, 1.0 - 0.1 * i));
        }
        return new PolygonMesh(
            WrlSceneExporterTest.vectors(points, 6),
            faces,
            new ArrayList<Vector3Dd>(),
            colors,
            new ArrayList<Vector2Dd>(),
            false,
            false,
            0.0,
        );
    }

    private static grid(): ElevationGridSurface {
        let heights: ArrayList<number> = new ArrayList<number>();
        let values: Float64Array = new Float64Array([0, 0.5, 1, 0.25, 0.75, 0]);
        for (const value of values) {
            heights.add(value);
        }
        return new ElevationGridSurface(3, 2, 0.5, 0.25, heights);
    }

    private static extrusion(): ExtrusionSurface {
        let section: ArrayList<Vector2Dd> = new ArrayList<Vector2Dd>();
        section.add(new Vector2Dd(1, 1));
        section.add(new Vector2Dd(1, -1));
        section.add(new Vector2Dd(-1, -1));
        section.add(new Vector2Dd(-1, 1));
        section.add(new Vector2Dd(1, 1));
        let spine: Float64Array = new Float64Array([0, 0, 0, 0, 1, 0, 1, 2, 0]);
        let scales: ArrayList<Vector2Dd> = new ArrayList<Vector2Dd>();
        scales.add(new Vector2Dd(1, 1));
        scales.add(new Vector2Dd(0.5, 0.5));
        scales.add(new Vector2Dd(0.25, 0.5));
        let axes: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        axes.add(new Vector3Dd(0, 1, 0));
        let angles: ArrayList<number> = new ArrayList<number>();
        angles.add(0.3);
        return new ExtrusionSurface(
            section,
            WrlSceneExporterTest.vectors(spine, 3),
            scales,
            axes,
            angles,
            true,
            false,
            true,
            true,
            false,
            0.0,
        );
    }

    private static lines(): PolylineSet {
        let points: Float64Array = new Float64Array([0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 1]);
        let polylines: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        polylines.add(WrlSceneExporterTest.indexes(0, 1, 2));
        polylines.add(WrlSceneExporterTest.indexes(2, 3));
        let colors: ArrayList<ColorRgb> = new ArrayList<ColorRgb>();
        colors.add(new ColorRgb(1, 0, 0));
        colors.add(new ColorRgb(0, 0, 1));
        return new PolylineSet(WrlSceneExporterTest.vectors(points, 4), polylines, colors, false, 0.01);
    }

    private static cloud(): PointCloud {
        let points: Float64Array = new Float64Array([0, 0, 0, 1, 2, 3, -1, 0.5, 2]);
        let colors: ArrayList<ColorRgb> = new ArrayList<ColorRgb>();
        colors.add(new ColorRgb(1, 0, 0));
        colors.add(new ColorRgb(0, 1, 0));
        colors.add(new ColorRgb(0, 0, 1));
        return new PointCloud(WrlSceneExporterTest.vectors(points, 3), colors, 0.02);
    }

    private static expectSameMesh(a: Float64Array, b: Float64Array): void {
        expect(a.length).toEqual(b.length);
        for (let i: number = 0; i < a.length; i++) {
            expect(JavaMath.abs(a[i]! - b[i]!), String(i)).toBeLessThanOrEqual(WrlSceneExporterTest.TOLERANCE);
        }
    }

    /**
    The bounds of a geometry; those of a QuadMesh, which does not give them, from its points
    */
    private static boundsOf(geometry: Geometry): GeometryBounds {
        let bounds: GeometryBounds = new GeometryBounds();
        geometry.getBounds(bounds);
        let quads: QuadMesh | null = geometry instanceof QuadMesh ? (geometry as QuadMesh) : null;
        if (bounds.getKind() === GeometryBounds.Kind.Unsupported && quads !== null) {
            let p: Float64Array = quads.getVertexPositions()!;
            let minimum: Vector3Dd = new Vector3Dd(p[0]!, p[1]!, p[2]!);
            let maximum: Vector3Dd = minimum;
            for (let i: number = 3; i + 2 < p.length; i += 3) {
                minimum = new Vector3Dd(
                    JavaMath.min(minimum.x(), p[i]!),
                    JavaMath.min(minimum.y(), p[i + 1]!),
                    JavaMath.min(minimum.z(), p[i + 2]!),
                );
                maximum = new Vector3Dd(
                    JavaMath.max(maximum.x(), p[i]!),
                    JavaMath.max(maximum.y(), p[i + 1]!),
                    JavaMath.max(maximum.z(), p[i + 2]!),
                );
            }
            bounds.setFinite(minimum, maximum);
        }
        expect(bounds.getKind()).toEqual(GeometryBounds.Kind.Finite);
        return bounds;
    }

    private static expectBounds(
        geometry: Geometry,
        minimum: Vector3Dd,
        maximum: Vector3Dd,
        tolerance: number = WrlSceneExporterTest.TOLERANCE,
    ): void {
        let bounds: GeometryBounds = WrlSceneExporterTest.boundsOf(geometry);
        WrlSceneExporterTest.expectNear(bounds.getMinimum(), minimum, tolerance);
        WrlSceneExporterTest.expectNear(bounds.getMaximum(), maximum, tolerance);
    }

    /**
    Six times the volume that the quads enclose: positive when they face outside
    */
    private static signedVolume(mesh: QuadMesh): number {
        let p: Float64Array = mesh.getVertexPositions()!;
        let q: Int32Array = mesh.getQuadIndices()!;
        let volume: number = 0;
        for (let i: number = 0; i < q.length; i += 4) {
            for (let k: number = 1; k < 3; k++) {
                let a: Vector3Dd = new Vector3Dd(p[3 * q[i]!]!, p[3 * q[i]! + 1]!, p[3 * q[i]! + 2]!);
                let b: Vector3Dd = new Vector3Dd(p[3 * q[i + k]!]!, p[3 * q[i + k]! + 1]!, p[3 * q[i + k]! + 2]!);
                let c: Vector3Dd = new Vector3Dd(
                    p[3 * q[i + k + 1]!]!,
                    p[3 * q[i + k + 1]! + 1]!,
                    p[3 * q[i + k + 1]! + 2]!,
                );
                volume += a.dotProduct(b.crossProduct(c));
            }
        }
        return volume;
    }

    private static readonly TOLERANCE: number = 1e-9;

    public EveryGeometryClassSurvivesARoundTrip(): void {
        let scene: SimpleScene = new SimpleScene();
        let geometries: Geometry[] = [
            new Sphere(1.5),
            new Box(new Vector3Dd(-1, 0, 2), new Vector3Dd(1, 3, 5)),
            new Cone(1, 1, 2, true, false, true),
            new Cone(1.5, 0, 3, true, true, false),
            WrlSceneExporterTest.tetrahedron(),
            WrlSceneExporterTest.cube(),
            WrlSceneExporterTest.polygons(),
            WrlSceneExporterTest.grid(),
            WrlSceneExporterTest.extrusion(),
            WrlSceneExporterTest.lines(),
            WrlSceneExporterTest.cloud(),
        ];
        let count: number = geometries.length;
        for (let i: number = 0; i < count; i++) {
            let body: SimpleBody = WrlSceneExporterTest.addBody(
                scene,
                geometries[i]!,
                WrlSceneExporterTest.placementOf(i),
                "body" + String(i),
            );
            body.setMaterial(WrlSceneExporterTest.materialOf(i));
        }
        let exportDiagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let text: string = WrlSceneExporterTest.exportText(scene, exportDiagnostics);
        expect(exportDiagnostics.size(), String(WrlSceneExporterTest.diagnosticsText(exportDiagnostics))).toEqual(0);

        let imported: SimpleScene = new SimpleScene();
        let importDiagnostics: ArrayList<WrlDiagnostic> = WrlSceneExporterTest.importText(text, imported);
        expect(
            importDiagnostics.size(),
            String(WrlSceneExporterTest.diagnosticsText(importDiagnostics) + text),
        ).toEqual(0);
        let bodies: ArrayList<SimpleBody> = imported.getSimpleBodies();
        expect(bodies.size(), String(text)).toEqual(count);

        for (let i: number = 0; i < count; i++) {
            let body: SimpleBody = bodies.get(i);
            expect(body.getName() === scene.getSimpleBodies().get(i).getName()).toBe(true);
            if (i !== 1) {
                // The Box is centred again, so its placement changes (checked below)
                WrlSceneExporterTest.expectMatrixNear(body.getAffinePlacement(), WrlSceneExporterTest.placementOf(i));
            }
            let original: SimpleMaterial | null = scene.getSimpleBodies().get(i).getMaterial();
            let material: SimpleMaterial | null = body.getMaterial();
            expect(material).not.toBeNull();
            expect(material!.getName() === original!.getName()).toBe(true);
            WrlSceneExporterTest.expectColorNear(material!.getEmission(), original!.getEmission());
            expect(JavaMath.abs(material!.getOpacity() - original!.getOpacity())).toBeLessThanOrEqual(
                WrlSceneExporterTest.TOLERANCE,
            );
            if (i < 9) {
                WrlSceneExporterTest.expectColorNear(material!.getAmbient(), original!.getAmbient());
                WrlSceneExporterTest.expectColorNear(material!.getDiffuse(), original!.getDiffuse());
                WrlSceneExporterTest.expectColorNear(material!.getSpecular(), original!.getSpecular());
                expect(JavaMath.abs(material!.getPhongExponent() - original!.getPhongExponent())).toBeLessThanOrEqual(
                    WrlSceneExporterTest.TOLERANCE,
                );
            }
        }

        let sphere: Sphere | null =
            bodies.get(0).getGeometry() instanceof Sphere ? (bodies.get(0).getGeometry() as Sphere) : null;
        expect(sphere).not.toBeNull();
        expect(JavaMath.abs(sphere!.getRadius() - 1.5)).toBeLessThanOrEqual(WrlSceneExporterTest.TOLERANCE);

        let box: Box | null = bodies.get(1).getGeometry() instanceof Box ? (bodies.get(1).getGeometry() as Box) : null;
        expect(box).not.toBeNull();
        WrlSceneExporterTest.expectNear(box!.getSize(), new Vector3Dd(2, 3, 3));
        WrlSceneExporterTest.expectNear(
            bodies.get(1).getAffinePlacement().multiply(box!.getCenter()),
            WrlSceneExporterTest.placementOf(1).multiply(new Vector3Dd(0, 1.5, 3.5)),
        );

        let cylinder: Cone | null =
            bodies.get(2).getGeometry() instanceof Cone ? (bodies.get(2).getGeometry() as Cone) : null;
        expect(cylinder).not.toBeNull();
        expect(JavaMath.abs(cylinder!.getTopRadius() - 1.0)).toBeLessThanOrEqual(WrlSceneExporterTest.TOLERANCE);
        expect(JavaMath.abs(cylinder!.getHeight() - 2.0)).toBeLessThanOrEqual(WrlSceneExporterTest.TOLERANCE);
        expect(cylinder!.hasSide()).toBe(true);
        expect(cylinder!.hasBottom()).toBe(false);
        expect(cylinder!.hasTop()).toBe(true);

        let cone: Cone | null =
            bodies.get(3).getGeometry() instanceof Cone ? (bodies.get(3).getGeometry() as Cone) : null;
        expect(cone).not.toBeNull();
        expect(JavaMath.abs(cone!.getBottomRadius() - 1.5)).toBeLessThanOrEqual(WrlSceneExporterTest.TOLERANCE);
        expect(cone!.getTopRadius()).toEqual(0.0);
        expect(cone!.hasBottom()).toBe(true);

        let triangles: TriangleMesh | null =
            bodies.get(4).getGeometry() instanceof TriangleMesh ? (bodies.get(4).getGeometry() as TriangleMesh) : null;
        expect(triangles).not.toBeNull();
        let reference: TriangleMesh = WrlSceneExporterTest.tetrahedron();
        WrlSceneExporterTest.expectSameMesh(triangles!.getVertexPositions()!, reference.getVertexPositions()!);
        expect(triangles!.getNumTriangles()).toEqual(4);
        expect(triangles!.getVertexNormals()!.length).toEqual(12);

        let quads: QuadMesh | null =
            bodies.get(5).getGeometry() instanceof QuadMesh ? (bodies.get(5).getGeometry() as QuadMesh) : null;
        expect(quads).not.toBeNull();
        expect(quads!.getNumQuads()).toEqual(6);
        expect(WrlSceneExporterTest.signedVolume(quads!)).toBeGreaterThan(0.0);

        let mesh: PolygonMesh | null =
            bodies.get(6).getGeometry() instanceof PolygonMesh ? (bodies.get(6).getGeometry() as PolygonMesh) : null;
        expect(mesh).not.toBeNull();
        expect(mesh!.getFaceCount()).toEqual(2);
        expect(mesh!.getFace(0).size()).toEqual(5);
        expect(mesh!.isConvex()).toBe(false);
        expect(mesh!.isSolid()).toBe(false);
        expect(mesh!.hasColors()).toBe(true);
        WrlSceneExporterTest.expectColorNear(mesh!.getColor(5), new ColorRgb(0.5, 0.5, 0.5));

        let elevation: ElevationGridSurface | null =
            bodies.get(7).getGeometry() instanceof ElevationGridSurface
                ? (bodies.get(7).getGeometry() as ElevationGridSurface)
                : null;
        expect(elevation).not.toBeNull();
        expect(elevation!.getXDimension()).toEqual(3);
        expect(elevation!.getZDimension()).toEqual(2);
        expect(elevation!.getZSpacing()).toEqual(0.25);
        expect(elevation!.getHeight(1, 1)).toEqual(0.75);

        let swept: ExtrusionSurface | null =
            bodies.get(8).getGeometry() instanceof ExtrusionSurface
                ? (bodies.get(8).getGeometry() as ExtrusionSurface)
                : null;
        expect(swept).not.toBeNull();
        expect(swept!.getSpine().size()).toEqual(3);
        expect(swept!.getScales().size()).toEqual(3);
        expect(swept!.getOrientationAngles().get(0)).toEqual(0.3);
        expect(swept!.hasBeginCap()).toBe(true);
        expect(swept!.hasEndCap()).toBe(false);
        expect(swept!.isSolid()).toBe(false);

        let polylines: PolylineSet | null =
            bodies.get(9).getGeometry() instanceof PolylineSet ? (bodies.get(9).getGeometry() as PolylineSet) : null;
        expect(polylines).not.toBeNull();
        expect(polylines!.getPoints().size()).toEqual(4);
        expect(polylines!.getPolylines().size()).toEqual(2);
        expect(polylines!.isColorPerVertex()).toBe(false);
        WrlSceneExporterTest.expectColorNear(polylines!.getColors().get(1), new ColorRgb(0, 0, 1));

        let points: PointCloud | null =
            bodies.get(10).getGeometry() instanceof PointCloud ? (bodies.get(10).getGeometry() as PointCloud) : null;
        expect(points).not.toBeNull();
        expect(points!.getPoints().size()).toEqual(3);
        WrlSceneExporterTest.expectNear(points!.getPoints().get(1), new Vector3Dd(1, 2, 3));
        WrlSceneExporterTest.expectColorNear(points!.getColors().get(2), new ColorRgb(0, 0, 1));
    }

    public SharedGeometryMaterialAndTextureAreWrittenOnce(): void {
        let scene: SimpleScene = new SimpleScene();
        let sphere: Sphere = new Sphere(1.0);
        let material: SimpleMaterial = WrlSceneExporterTest.materialOf(1);
        let image: RGBImageUncompressed = new RGBImageUncompressed();
        image.init(2, 2);
        image.putPixel(0, 0, (255 << 24) >> 24, (0 << 24) >> 24, (0 << 24) >> 24);
        image.putPixel(1, 0, (0 << 24) >> 24, (200 << 24) >> 24, (0 << 24) >> 24);
        image.putPixel(0, 1, (0 << 24) >> 24, (0 << 24) >> 24, (100 << 24) >> 24);
        image.putPixel(1, 1, (10 << 24) >> 24, (20 << 24) >> 24, (30 << 24) >> 24);
        scene.addImage(image);
        let first: SimpleBody = WrlSceneExporterTest.addBody(
            scene,
            sphere,
            WrlSceneExporterTest.placementOf(0),
            "first",
        );
        first.setMaterial(material);
        first.setTextureReference(image);
        let second: SimpleBody = new SimpleBody();
        second.setGeometryReference(sphere);
        second.setAffinePlacement(
            WrlSceneExporterTest.placementOf(2),
            WrlSceneExporterTest.affineInverse(WrlSceneExporterTest.placementOf(2)),
        );
        second.setMaterialReference(material);
        second.setTextureReference(image);
        scene.addBody(second);

        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let text: string = WrlSceneExporterTest.exportText(scene, diagnostics);
        expect(WrlSceneExporterTest.occurrences(text, "USE"), String(text)).toEqual(3);
        expect(WrlSceneExporterTest.occurrences(text, "PixelTexture"), String(text)).toEqual(1);
        // SFImage starts at the lower left: the last row of the VITRAL image
        expect(JavaTestSupport.containsAll(text, "0x000064"), String(text)).toBe(true);
        expect(text.indexOf("0x000064"), String(text)).toBeLessThan(text.indexOf("0xFF0000"));

        let imported: SimpleScene = new SimpleScene();
        WrlSceneExporterTest.importText(text, imported);
        expect(imported.getSimpleBodies().size()).toEqual(2);
        let a: SimpleBody = imported.getSimpleBodies().get(0);
        let b: SimpleBody = imported.getSimpleBodies().get(1);
        expect(a.getGeometry()).toEqual(b.getGeometry());
        expect(a.getTexture()).toEqual(b.getTexture());
        expect(a.getTexture()).not.toBeNull();
        let pixel: RGBPixel = new RGBPixel();
        a.getTexture()!.getPixelRgb(1, 0, pixel);
        expect(pixel.getG() & 0xff).toEqual(200);
        a.getTexture()!.getPixelRgb(1, 1, pixel);
        expect(pixel.getB() & 0xff).toEqual(30);
        WrlSceneExporterTest.expectMatrixNear(b.getAffinePlacement(), WrlSceneExporterTest.placementOf(2));
    }

    public LightsCamerasAndBackgroundSurviveARoundTrip(): void {
        let scene: SimpleScene = new SimpleScene();
        let point: PointLight = new PointLight(new Vector3Dd(1, 2, 3), new ColorRgb(0.5, 0.25, 1.0));
        point.setName("lamp");
        scene.addLight(point);
        let spot: SpotLight = new SpotLight(
            new Vector3Dd(0, 0, 5),
            new Vector3Dd(1, 0, 4),
            new ColorRgb(0.2, 0.2, 0.2),
            0.0,
            JavaMath.cos(0.3),
            JavaMath.cos(0.5),
        );
        scene.addLight(spot);
        scene.addLight(new DirectionalLight(new Vector3Dd(0, -1, -1), new ColorRgb(2.0, 1.0, 1.0)));

        let overview: Camera = new Camera();
        overview.setName("overview");
        scene.addCamera(overview);
        let close: Camera = new Camera();
        close.setPosition(new Vector3Dd(3, -4, 2));
        close.setFocusedPositionDirect(new Vector3Dd(0, 0, 1));
        close.setName("close");
        scene.addCamera(close);
        scene.setActiveCameraIndex(1);

        let background: SimpleBackground = new SimpleBackground();
        background.setColor(0.1, 0.2, 0.3);
        scene.addBackground(background);
        scene.setActiveBackgroundIndex(0);

        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let text: string = WrlSceneExporterTest.exportText(scene, diagnostics);
        expect(
            WrlSceneExporterTest.reported(diagnostics, "intensity above 1"),
            String(WrlSceneExporterTest.diagnosticsText(diagnostics)),
        ).toBe(true);

        let imported: SimpleScene = new SimpleScene();
        let importDiagnostics: ArrayList<WrlDiagnostic> = WrlSceneExporterTest.importText(text, imported);
        expect(importDiagnostics.size(), String(WrlSceneExporterTest.diagnosticsText(importDiagnostics))).toEqual(0);
        expect(imported.getLights().size()).toEqual(3);

        let lamp: PointLight | null =
            imported.getLights().get(0) instanceof PointLight ? (imported.getLights().get(0) as PointLight) : null;
        expect(lamp).not.toBeNull();
        expect(lamp!.getName()! === "lamp").toBe(true);
        WrlSceneExporterTest.expectNear(lamp!.getPosition(), new Vector3Dd(1, 2, 3));
        WrlSceneExporterTest.expectColorNear(lamp!.getEmission(), new ColorRgb(0.5, 0.25, 1.0));

        let beam: SpotLight | null =
            imported.getLights().get(1) instanceof SpotLight ? (imported.getLights().get(1) as SpotLight) : null;
        expect(beam).not.toBeNull();
        WrlSceneExporterTest.expectNear(beam!.getPosition(), new Vector3Dd(0, 0, 5));
        WrlSceneExporterTest.expectNear(
            beam!.getPointsAt().subtract(beam!.getPosition()).normalized(),
            new Vector3Dd(1, 0, -1).normalized(),
        );
        expect(JavaMath.abs(beam!.getRadius() - JavaMath.cos(0.3))).toBeLessThanOrEqual(WrlSceneExporterTest.TOLERANCE);
        expect(JavaMath.abs(beam!.getFalloff() - JavaMath.cos(0.5))).toBeLessThanOrEqual(
            WrlSceneExporterTest.TOLERANCE,
        );

        let sun: DirectionalLight | null =
            imported.getLights().get(2) instanceof DirectionalLight
                ? (imported.getLights().get(2) as DirectionalLight)
                : null;
        expect(sun).not.toBeNull();
        WrlSceneExporterTest.expectNear(sun!.getPosition(), new Vector3Dd(0, -1, -1).normalized());
        WrlSceneExporterTest.expectColorNear(sun!.getEmission(), new ColorRgb(2.0, 1.0, 1.0));

        // The active camera is written first, as the bound Viewpoint
        expect(imported.getCameras().size()).toEqual(2);
        let first: Camera = imported.getCameras().get(0);
        expect(first.getName()! === "close").toBe(true);
        WrlSceneExporterTest.expectNear(first.getPosition(), close.getPosition());
        WrlSceneExporterTest.expectNear(first.getFront(), close.getFront());
        // The importer gives an up direction orthogonal to the front one
        let front: Vector3Dd = close.getFront().normalized();
        WrlSceneExporterTest.expectNear(
            first.getUp(),
            close
                .getUp()
                .subtract(front.multiply(close.getUp().dotProduct(front)))
                .normalized(),
        );
        expect(JavaMath.abs(first.getFov() - close.getFov())).toBeLessThanOrEqual(WrlSceneExporterTest.TOLERANCE);
        WrlSceneExporterTest.expectNear(imported.getCameras().get(1).getFront(), overview.getFront());

        expect(imported.getActiveBackground()).not.toBeNull();
        let sky: ColorRgb | null = imported.getActiveBackground().colorInDireccion(new Vector3Dd(0, 0, 1));
        WrlSceneExporterTest.expectColorNear(sky!, new ColorRgb(0.1, 0.2, 0.3));
    }

    public PlacementWithAReflectionIsWrittenAlreadyPlaced(): void {
        let scene: SimpleScene = new SimpleScene();
        let mirror: Matrix4x4d = new Matrix4x4d().translation(1, 2, 3).multiply(new Matrix4x4d().scale(1, -1, 2));
        WrlSceneExporterTest.addBody(
            scene,
            new Box(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 1, 1)),
            mirror,
            "mirrored",
        );
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let text: string = WrlSceneExporterTest.exportText(scene, diagnostics);
        expect(
            WrlSceneExporterTest.reported(diagnostics, "reflection"),
            String(WrlSceneExporterTest.diagnosticsText(diagnostics)),
        ).toBe(true);

        let imported: SimpleScene = new SimpleScene();
        WrlSceneExporterTest.importText(text, imported);
        expect(imported.getSimpleBodies().size()).toEqual(1);
        let body: SimpleBody = imported.getSimpleBodies().get(0);
        let quads: QuadMesh | null = body.getGeometry() instanceof QuadMesh ? (body.getGeometry() as QuadMesh) : null;
        expect(quads, String(text)).not.toBeNull();
        expect(quads!.getNumQuads()).toEqual(6);
        // The points are written in the Y up coordinates of the file, which the importer turns back to Z up
        WrlSceneExporterTest.expectMatrixNear(body.getAffinePlacement(), WrlSceneImporter.getYUpToZUp());
        // Reversed with the reflection, the faces still look outside
        expect(WrlSceneExporterTest.signedVolume(quads!)).toBeGreaterThan(0.0);
        // World x in [1, 2], y in [1, 2], z in [3, 5]; in the file (x, z, -y)
        WrlSceneExporterTest.expectBounds(quads!, new Vector3Dd(1, 3, -2), new Vector3Dd(2, 5, -1));
    }

    public GeometryWithoutANodeIsWrittenAsPolygons(): void {
        let scene: SimpleScene = new SimpleScene();
        WrlSceneExporterTest.addBody(scene, new Cone(1.0, 0.5, 2.0), new Matrix4x4d(), "frustum");
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let text: string = WrlSceneExporterTest.exportText(scene, diagnostics);
        expect(
            WrlSceneExporterTest.reported(diagnostics, "truncated Cone"),
            String(WrlSceneExporterTest.diagnosticsText(diagnostics)),
        ).toBe(true);
        expect(WrlSceneExporterTest.contains(text, "IndexedFaceSet")).toBe(true);

        let imported: SimpleScene = new SimpleScene();
        WrlSceneExporterTest.importText(text, imported);
        expect(imported.getSimpleBodies().size()).toEqual(1);
        let geometry: Geometry = imported.getSimpleBodies().get(0).getGeometry()!;
        expect(geometry).not.toBeNull();
        let bounds: GeometryBounds = WrlSceneExporterTest.boundsOf(geometry);
        expect(JavaMath.abs(bounds.getMinimum().z() - 0.0)).toBeLessThanOrEqual(WrlSceneExporterTest.TOLERANCE);
        expect(JavaMath.abs(bounds.getMaximum().z() - 2.0)).toBeLessThanOrEqual(WrlSceneExporterTest.TOLERANCE);
        expect(bounds.getMaximum().x()).toBeLessThanOrEqual(1.0 + WrlSceneExporterTest.TOLERANCE);
        expect(bounds.getMaximum().x()).toBeGreaterThanOrEqual(0.9);
    }

    public NamesBecomeIdentifiers(): void {
        expect(WrlSceneExporter.identifierOf("my body.1") === "my_body_1").toBe(true);
        expect(WrlSceneExporter.identifierOf("3d") === "_3d").toBe(true);
        expect(WrlSceneExporter.identifierOf("-x") === "_-x").toBe(true);
        expect(WrlSceneExporter.identifierOf("TRUE") === "TRUE_").toBe(true);
        expect(WrlSceneExporter.identifierOf("a{b}") === "a_b_").toBe(true);
        expect(WrlSceneExporter.identifierOf("").length === 0).toBe(true);
    }

    public ConfigurationWritesWorldInfoNavigationAndAxes(): void {
        let scene: SimpleScene = new SimpleScene();
        WrlSceneExporterTest.addBody(scene, new Sphere(1.0), new Matrix4x4d().translation(0, 0, 4), "ball");
        let configuration: WrlExportConfiguration = new WrlExportConfiguration();
        configuration.setTitle("Test world");
        let types: ArrayList<string> = new ArrayList<string>();
        types.add("EXAMINE");
        types.add("ANY");
        configuration.setNavigationTypes(types);
        configuration.setHeadlight(false);
        configuration.setZUpToYUp(false);
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let text: string = WrlSceneExporterTest.exportText(scene, diagnostics, configuration);
        expect(WrlSceneExporterTest.contains(text, 'title "Test world"'), String(text)).toBe(true);
        expect(WrlSceneExporterTest.contains(text, "headlight FALSE"), String(text)).toBe(true);
        expect(WrlSceneExporterTest.contains(text, '"EXAMINE"'), String(text)).toBe(true);
        // Without the axis change, the translation stays along Z
        expect(WrlSceneExporterTest.contains(text, "translation 0 0 4"), String(text)).toBe(true);

        configuration.setOmittingDefaults(false);
        text = WrlSceneExporterTest.exportText(scene, diagnostics, configuration);
        expect(WrlSceneExporterTest.contains(text, "scale 1 1 1"), String(text)).toBe(true);
    }

    public WrittenSceneReadsBackToTheSameText(): void {
        let scene: SimpleScene = new SimpleScene();
        WrlSceneExporterTest.importFile("transforms.wrl", scene);
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let text: string = WrlSceneExporterTest.exportText(scene, diagnostics);
        let document: WrlDocument | null = WrlSceneExporterTest.read(text, diagnostics);
        expect(document).not.toBeNull();
        expect(WrlSceneExporterTest.write(document!, 0)).toEqual(text);
    }

    public TestScenesSurviveARoundTrip(): void {
        let names: (string | null)[] = [
            "primitives.wrl",
            "transforms.wrl",
            "capsCombinations.wrl",
            "indexedFaceSets.wrl",
            "elevationGrid.wrl",
            "extrusion.wrl",
            "linesAndPoints.wrl",
            "earthPixel.wrl",
            null,
        ];
        for (let n: number = 0; names[n] !== null; n++) {
            let original: SimpleScene = new SimpleScene();
            WrlSceneExporterTest.importFile(names[n]!, original);
            let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
            let text: string = WrlSceneExporterTest.exportText(original, diagnostics);
            let imported: SimpleScene = new SimpleScene();
            WrlSceneExporterTest.importText(text, imported);
            let a: ArrayList<SimpleBody> = original.getSimpleBodies();
            let b: ArrayList<SimpleBody> = imported.getSimpleBodies();
            expect(
                a.size(),
                String(names[n] + "\n" + WrlSceneExporterTest.diagnosticsText(diagnostics) + text),
            ).toEqual(b.size());
            for (let i: number = 0; i < a.size(); i++) {
                let before: Geometry = a.get(i).getGeometry()!;
                let after: Geometry = b.get(i).getGeometry()!;
                expect(after.constructor, String(names[n] + " body " + i)).toBe(before.constructor);
                WrlSceneExporterTest.expectMatrixNear(b.get(i).getAffinePlacement(), a.get(i).getAffinePlacement());
                let boundsBefore: GeometryBounds = WrlSceneExporterTest.boundsOf(before);
                let boundsAfter: GeometryBounds = WrlSceneExporterTest.boundsOf(after);
                WrlSceneExporterTest.expectNear(boundsAfter.getMinimum(), boundsBefore.getMinimum());
                WrlSceneExporterTest.expectNear(boundsAfter.getMaximum(), boundsBefore.getMaximum());
            }
            expect(original.getLights().size(), String(names[n])).toEqual(imported.getLights().size());
            expect(original.getCameras().size(), String(names[n])).toEqual(imported.getCameras().size());
        }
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

describe("WrlSceneExporterTest", () => {
    it("EveryGeometryClassSurvivesARoundTrip", () => {
        new WrlSceneExporterTest().EveryGeometryClassSurvivesARoundTrip();
    });
    it("SharedGeometryMaterialAndTextureAreWrittenOnce", () => {
        new WrlSceneExporterTest().SharedGeometryMaterialAndTextureAreWrittenOnce();
    });
    it("LightsCamerasAndBackgroundSurviveARoundTrip", () => {
        new WrlSceneExporterTest().LightsCamerasAndBackgroundSurviveARoundTrip();
    });
    it("PlacementWithAReflectionIsWrittenAlreadyPlaced", () => {
        new WrlSceneExporterTest().PlacementWithAReflectionIsWrittenAlreadyPlaced();
    });
    it("GeometryWithoutANodeIsWrittenAsPolygons", () => {
        new WrlSceneExporterTest().GeometryWithoutANodeIsWrittenAsPolygons();
    });
    it("NamesBecomeIdentifiers", () => {
        new WrlSceneExporterTest().NamesBecomeIdentifiers();
    });
    it("ConfigurationWritesWorldInfoNavigationAndAxes", () => {
        new WrlSceneExporterTest().ConfigurationWritesWorldInfoNavigationAndAxes();
    });
    it("WrittenSceneReadsBackToTheSameText", () => {
        new WrlSceneExporterTest().WrittenSceneReadsBackToTheSameText();
    });
    it("TestScenesSurviveARoundTrip", () => {
        new WrlSceneExporterTest().TestScenesSurviveARoundTrip();
    });
});
