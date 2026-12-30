import { describe, expect, it } from "vitest";
import { WrlResourceProvider } from "vsdk/toolkit/io/geometry/vrml/WrlResourceProvider.js";
import { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";
import type { PersistenceElement } from "vsdk/toolkit/io/PersistenceElement.js";
import { HashMap } from "java/util/HashMap.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import type { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { CubeMapBackground } from "vsdk/toolkit/environment/background/CubeMapBackground.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import type { Image } from "vsdk/toolkit/media/image/Image.js";
import { PersistenceWrl } from "vsdk/toolkit/io/geometry/vrml/PersistenceWrl.js";
import { RGBPixel } from "vsdk/toolkit/media/image/RGBPixel.js";
import { SimpleBackground } from "vsdk/toolkit/environment/background/SimpleBackground.js";
import { SimpleScene } from "vsdk/toolkit/environment/scene/SimpleScene.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { WrlDiagnostic } from "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.js";
import { WrlExportConfiguration } from "vsdk/toolkit/io/geometry/vrml/WrlExportConfiguration.js";

class PersistenceWrlTest {
    private static readonly TOLERANCE: number = 1e-9;

    private static readonly MAIN_URL: string = "scenes/main.wrl";

    private static diagnosticsText(diagnostics: ArrayList<WrlDiagnostic>): string {
        let text: string = "";
        for (let i: number = 0; i < diagnostics.size(); i++) {
            text += diagnostics.get(i).toString();
            text += "\n";
        }
        return text;
    }

    /**
    Imports the text as the file MAIN_URL
    */
    private static importText(
        text: string,
        provider: MemoryProvider,
        scene: SimpleScene,
        diagnostics: ArrayList<WrlDiagnostic>,
    ): boolean {
        let source: FilePersistenceElement = FilePersistenceElement.ofBytes(new TextEncoder().encode(text));
        let imported: boolean = PersistenceWrl.importEnvironment(
            source,
            PersistenceWrlTest.MAIN_URL,
            provider,
            scene,
            diagnostics,
        );
        return imported;
    }

    /**
    A VRML point (Y up) in VITRAL coordinates (Z up)
    */
    private static zUp(x: number, y: number, z: number): Vector3Dd {
        return new Vector3Dd(x, -z, y);
    }

    private static expectNear(a: Vector3Dd, b: Vector3Dd): void {
        expect(JavaMath.abs(a.x() - b.x())).toBeLessThanOrEqual(PersistenceWrlTest.TOLERANCE);
        expect(JavaMath.abs(a.y() - b.y())).toBeLessThanOrEqual(PersistenceWrlTest.TOLERANCE);
        expect(JavaMath.abs(a.z() - b.z())).toBeLessThanOrEqual(PersistenceWrlTest.TOLERANCE);
    }

    private static colorAt(image: Image, x: number, y: number): number {
        let pixel: RGBPixel = new RGBPixel();
        image.getPixelRgb(x, y, pixel);
        return ((pixel.getR() & 0xff) << 16) | ((pixel.getG() & 0xff) << 8) | (pixel.getB() & 0xff);
    }

    private static contains(urls: ArrayList<string>, url: string): boolean {
        for (let i: number = 0; i < urls.size(); i++) {
            if (urls.get(i) === url) {
                return true;
            }
        }
        return false;
    }

    public ImportsInlinesInPlaceWithTheirOwnBaseUrls(): void {
        let provider: MemoryProvider = new MemoryProvider();
        provider.put(
            "scenes/parts/child.wrl",
            "#VRML V2.0 utf8\n" +
                "Transform { translation 0 2 0 children [\n" +
                "  Shape { geometry Box { } }\n" +
                '  Inline { url "grandChild.wrl" }\n' +
                "] }\n",
        );
        provider.put("scenes/parts/grandChild.wrl", "#VRML V2.0 utf8\nShape { geometry Sphere { } }\n");
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        expect(
            PersistenceWrlTest.importText(
                "#VRML V2.0 utf8\n" + 'Transform { translation 1 0 0 children Inline { url "parts/child.wrl" } }\n',
                provider,
                scene,
                diagnostics,
            ),
        ).toBe(true);
        expect(diagnostics.size(), String(PersistenceWrlTest.diagnosticsText(diagnostics))).toEqual(0);
        expect(scene.getSimpleBodies().size()).toEqual(2);
        expect(
            scene.getSimpleBodies().get(0).getGeometry() instanceof Box
                ? (scene.getSimpleBodies().get(0).getGeometry() as Box)
                : null,
        ).not.toBeNull();
        expect(
            scene.getSimpleBodies().get(1).getGeometry() instanceof Sphere
                ? (scene.getSimpleBodies().get(1).getGeometry() as Sphere)
                : null,
        ).not.toBeNull();
        for (let i: number = 0; i < 2; i++) {
            PersistenceWrlTest.expectNear(
                scene
                    .getSimpleBodies()
                    .get(i)
                    .getAffinePlacement()
                    .multiply(new Vector3Dd(0, 0, 0)),
                PersistenceWrlTest.zUp(1, 2, 0),
            );
        }
        expect(PersistenceWrlTest.contains(provider.opened, "scenes/parts/grandChild.wrl")).toBe(true);
    }

    public InlineTriesItsUrlsInOrderAndReportsWhenNoneOpens(): void {
        let provider: MemoryProvider = new MemoryProvider();
        provider.put("scenes/second.wrl", "#VRML V2.0 utf8\nShape { geometry Box { } }\n");
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        expect(
            PersistenceWrlTest.importText(
                "#VRML V2.0 utf8\n" +
                    'Inline { url [ "first.wrl" "second.wrl" ] }\n' +
                    'Inline { url "missing.wrl" }\n',
                provider,
                scene,
                diagnostics,
            ),
        ).toBe(true);
        expect(scene.getSimpleBodies().size()).toEqual(1);
        expect(diagnostics.size(), String(PersistenceWrlTest.diagnosticsText(diagnostics))).toEqual(1);
        expect(diagnostics.get(0).getLine()).toEqual(3);
        expect(diagnostics.get(0).isError()).toBe(false);
    }

    public InlineThatIncludesItselfIsReportedOnce(): void {
        let provider: MemoryProvider = new MemoryProvider();
        provider.put(
            "scenes/loop.wrl",
            "#VRML V2.0 utf8\n" + "Shape { geometry Box { } }\n" + 'Inline { url "main.wrl" }\n',
        );
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        expect(
            PersistenceWrlTest.importText(
                '#VRML V2.0 utf8\n\nInline { url "loop.wrl" }\n',
                provider,
                scene,
                diagnostics,
            ),
        ).toBe(true);
        expect(scene.getSimpleBodies().size()).toEqual(1);
        expect(diagnostics.size(), String(PersistenceWrlTest.diagnosticsText(diagnostics))).toEqual(1);
        // On the line of the outer Inline, with the file and line of the inner one
        expect(diagnostics.get(0).getLine()).toEqual(3);
        let message: string = diagnostics.get(0).getMessage();
        expect(JavaTestSupport.containsAll(message, 'scenes/loop.wrl", line 3'), String(message)).toBe(true);
        expect(JavaTestSupport.containsAll(message, "includes itself"), String(message)).toBe(true);
    }

    public InlineWithAnErrorGivesWayToItsNextUrl(): void {
        let provider: MemoryProvider = new MemoryProvider();
        provider.put("scenes/broken.wrl", "#VRML V2.0 utf8\nShape {\n  geometry Box { size 1 1 }\n}\n");
        provider.put("scenes/notVrml.x3d", '<?xml version="1.0"?>\n<X3D/>\n');
        provider.put("scenes/good.wrl", "#VRML V2.0 utf8\nShape { geometry Box { } }\n");
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        expect(
            PersistenceWrlTest.importText(
                "#VRML V2.0 utf8\n" +
                    "Shape { geometry Sphere { } }\n" +
                    'Inline { url [ "broken.wrl" "notVrml.x3d" ] }\n' +
                    'Inline { url [ "notVrml.x3d" "good.wrl" ] }\n',
                provider,
                scene,
                diagnostics,
            ),
        ).toBe(true);
        expect(scene.getSimpleBodies().size()).toEqual(2);
        let text: string = PersistenceWrlTest.diagnosticsText(diagnostics);
        expect(diagnostics.size(), String(text)).toEqual(4);
        let lines: Int32Array = new Int32Array([3, 3, 3, 4]);
        for (let i: number = 0; i < diagnostics.size(); i++) {
            expect(diagnostics.get(i).getLine(), String(text)).toEqual(lines[i]);
            expect(diagnostics.get(i).isError()).toBe(false);
        }
        expect(text.indexOf('"scenes/broken.wrl" is not read as VRML 97 (line 3: error')).not.toEqual(-1);
        expect(JavaTestSupport.containsAll(text, "none of its URLs can be read"), String(text)).toBe(true);
    }

    public ExternProtoComesFromTheProvider(): void {
        let provider: MemoryProvider = new MemoryProvider();
        provider.put(
            "scenes/library.wrl",
            "#VRML V2.0 utf8\n" +
                "PROTO Ball [ field SFFloat size 1 ] { Shape { geometry Sphere { radius IS size } } }\n",
        );
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        expect(
            PersistenceWrlTest.importText(
                "#VRML V2.0 utf8\n" +
                    'EXTERNPROTO Ball [ field SFFloat size ] "library.wrl#Ball"\n' +
                    "Ball { size 3 }\n",
                provider,
                scene,
                diagnostics,
            ),
        ).toBe(true);
        expect(diagnostics.size(), String(PersistenceWrlTest.diagnosticsText(diagnostics))).toEqual(0);
        expect(scene.getSimpleBodies().size()).toEqual(1);
        let sphere: Sphere | null =
            scene.getSimpleBodies().get(0).getGeometry() instanceof Sphere
                ? (scene.getSimpleBodies().get(0).getGeometry() as Sphere)
                : null;
        expect(sphere).not.toBeNull();
        expect(JavaMath.abs(sphere!.getRadius() - 3.0)).toBeLessThanOrEqual(PersistenceWrlTest.TOLERANCE);
    }

    public ImageTextureComesFromTheProviderWithItsTopRowUp(): void {
        let provider: MemoryProvider = new MemoryProvider();
        // Row 0, the top of the picture, is red; row 1 is blue
        provider.putImage("scenes/textures/two.png", new Int32Array([0xff0000, 0x0000ff]));
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        expect(
            PersistenceWrlTest.importText(
                "#VRML V2.0 utf8\n" +
                    "Shape {\n" +
                    "  appearance Appearance {\n" +
                    "    material Material { }\n" +
                    '    texture ImageTexture { url [ "none.png" "textures/two.png" ] }\n' +
                    "  }\n" +
                    "  geometry Sphere { }\n" +
                    "}\n" +
                    "Shape {\n" +
                    '  appearance Appearance { material Material { } texture ImageTexture { url "missing.png" } }\n' +
                    "  geometry Sphere { }\n" +
                    "}\n",
                provider,
                scene,
                diagnostics,
            ),
        ).toBe(true);
        expect(scene.getSimpleBodies().size()).toEqual(2);
        let texture: Image | null = scene.getSimpleBodies().get(0).getTexture();
        expect(texture).not.toBeNull();
        expect(scene.getImages().size()).toEqual(1);
        // As decoded: VITRAL images keep the top row of the picture first (the
        // shaders sample row 0 at v = 1, the top of a VRML texture)
        expect(PersistenceWrlTest.colorAt(texture!, 0, 0)).toEqual(0xff0000);
        expect(PersistenceWrlTest.colorAt(texture!, 0, 1)).toEqual(0x0000ff);
        expect(scene.getSimpleBodies().get(1).getTexture()).toBeNull();
        expect(diagnostics.size(), String(PersistenceWrlTest.diagnosticsText(diagnostics))).toEqual(1);
        expect(diagnostics.get(0).getLine()).toEqual(10);
        expect(PersistenceWrlTest.contains(provider.imagesRead, "scenes/none.png")).toBe(true);
        expect(PersistenceWrlTest.contains(provider.imagesRead, "scenes/textures/two.png")).toBe(true);
    }

    public PanoramaBecomesACubemapWithTheFacesOfTheSameName(): void {
        let provider: MemoryProvider = new MemoryProvider();
        let names: string[] = ["front", "right", "back", "left", "bottom", "top"];
        for (let i: number = 0; i < 6; i++) {
            provider.putImage("scenes/" + names[i] + ".png", new Int32Array([0x101010 * (i + 1)]));
        }
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        expect(
            PersistenceWrlTest.importText(
                "#VRML V2.0 utf8\n" +
                    "Background {\n" +
                    '  frontUrl "front.png" backUrl "back.png" leftUrl "left.png"\n' +
                    '  rightUrl "right.png" topUrl "top.png" bottomUrl "bottom.png"\n' +
                    "}\n",
                provider,
                scene,
                diagnostics,
            ),
        ).toBe(true);
        expect(diagnostics.size(), String(PersistenceWrlTest.diagnosticsText(diagnostics))).toEqual(0);
        let cubemap: CubeMapBackground | null =
            scene.getActiveBackground() instanceof CubeMapBackground
                ? (scene.getActiveBackground() as CubeMapBackground)
                : null;
        expect(cubemap).not.toBeNull();
        expect(scene.getImages().size()).toEqual(6);
        for (let i: number = 0; i < 6; i++) {
            expect(PersistenceWrlTest.colorAt(cubemap!.getImages()[i]!, 0, 0)).toEqual(0x101010 * (i + 1));
        }
        // VRML directions see the faces of their names
        let directions: Float64Array[] = [
            new Float64Array([0, 0, -1]),
            new Float64Array([1, 0, 0]),
            new Float64Array([0, 0, 1]),
            new Float64Array([-1, 0, 0]),
            new Float64Array([0, -1, 0]),
            new Float64Array([0, 1, 0]),
        ];
        for (let i: number = 0; i < 6; i++) {
            let color: ColorRgb = cubemap!.colorInDireccion(
                PersistenceWrlTest.zUp(directions[i]![0]!, directions[i]![1]!, directions[i]![2]!),
            );
            expect(JavaMath.abs(color.r() - (0x10 * (i + 1)) / 255.0), String(names[i])).toBeLessThanOrEqual(1e-6);
        }
    }

    public IncompletePanoramaGivesTheSkyColor(): void {
        let provider: MemoryProvider = new MemoryProvider();
        provider.putImage("scenes/front.png", new Int32Array([0xffffff]));
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        expect(
            PersistenceWrlTest.importText(
                "#VRML V2.0 utf8\n" +
                    "Background {\n" +
                    "  skyColor 0.2 0.4 0.6\n" +
                    '  frontUrl "front.png" backUrl "front.png" leftUrl "front.png"\n' +
                    '  rightUrl "front.png" topUrl "front.png" bottomUrl "missing.png"\n' +
                    "}\n",
                provider,
                scene,
                diagnostics,
            ),
        ).toBe(true);
        let background: SimpleBackground | null =
            scene.getActiveBackground() instanceof SimpleBackground
                ? (scene.getActiveBackground() as SimpleBackground)
                : null;
        expect(background).not.toBeNull();
        expect(JavaMath.abs(background!.colorInDireccion(new Vector3Dd(0, 0, 1)).g() - 0.4)).toBeLessThanOrEqual(
            PersistenceWrlTest.TOLERANCE,
        );
        expect(scene.getImages().size()).toEqual(0);
        expect(diagnostics.size(), String(PersistenceWrlTest.diagnosticsText(diagnostics))).toEqual(1);
        expect(diagnostics.get(0).getLine()).toEqual(2);
    }

    public DocumentWithAnErrorLeavesTheSceneAsItWas(): void {
        let provider: MemoryProvider = new MemoryProvider();
        let texts: string[] = [
            "#VRML V2.0 utf8\nShape { geometry Box { size 1 1 } }\n",
            "#VRML V2.0 utf8\nShape { geometry Box { } }\nUnknownNode { }\n",
        ];
        for (let i: number = 0; i < 2; i++) {
            let scene: SimpleScene = new SimpleScene();
            let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
            expect(PersistenceWrlTest.importText(texts[i]!, provider, scene, diagnostics), String(i)).toBe(false);
            expect(scene.getSimpleBodies().size(), String(i)).toEqual(0);
            expect(
                diagnostics.size() > 0 && diagnostics.get(0).isError(),
                String(PersistenceWrlTest.diagnosticsText(diagnostics)),
            ).toBe(true);
        }
    }

    public ExportedSceneImportsBack(): void {
        let provider: MemoryProvider = new MemoryProvider();
        let original: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        expect(
            PersistenceWrlTest.importText(
                "#VRML V2.0 utf8\n" +
                    "Transform { translation 1 2 3 children Shape { geometry Sphere { radius 2 } } }\n",
                provider,
                original,
                diagnostics,
            ),
        ).toBe(true);

        let output: ByteArrayOutputStream = new ByteArrayOutputStream();
        let destination: FilePersistenceElement = new FilePersistenceElement(output);
        expect(PersistenceWrl.exportEnvironment(destination, original, new WrlExportConfiguration(), diagnostics)).toBe(
            true,
        );
        let text: string = new TextDecoder().decode(output.toByteArray());

        let copy: SimpleScene = new SimpleScene();
        expect(PersistenceWrlTest.importText(text, provider, copy, diagnostics), String(text)).toBe(true);
        expect(diagnostics.size(), String(PersistenceWrlTest.diagnosticsText(diagnostics))).toEqual(0);
        expect(copy.getSimpleBodies().size()).toEqual(1);
        let sphere: Sphere | null =
            copy.getSimpleBodies().get(0).getGeometry() instanceof Sphere
                ? (copy.getSimpleBodies().get(0).getGeometry() as Sphere)
                : null;
        expect(sphere).not.toBeNull();
        expect(JavaMath.abs(sphere!.getRadius() - 2.0)).toBeLessThanOrEqual(PersistenceWrlTest.TOLERANCE);
        PersistenceWrlTest.expectNear(
            copy
                .getSimpleBodies()
                .get(0)
                .getAffinePlacement()
                .multiply(new Vector3Dd(0, 0, 0)),
            PersistenceWrlTest.zUp(1, 2, 3),
        );
        expect(JavaTestSupport.sizeOf(provider.opened)).toBe(0);
    }

    public ShapeUnderAZeroScaleIsLeftOutAndReported(): void {
        let provider: MemoryProvider = new MemoryProvider();
        let scene: SimpleScene = new SimpleScene();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        expect(
            PersistenceWrlTest.importText(
                "#VRML V2.0 utf8\n" +
                    "Transform { scale 0 1 1 children\n" +
                    "  Shape { geometry Box { } }\n" +
                    "}\n" +
                    "Shape { geometry Sphere { } }\n",
                provider,
                scene,
                diagnostics,
            ),
        ).toBe(true);
        expect(scene.getSimpleBodies().size()).toEqual(1);
        expect(diagnostics.size(), String(PersistenceWrlTest.diagnosticsText(diagnostics))).toEqual(1);
        expect(diagnostics.get(0).getLine()).toEqual(3);
    }
}

/**
Texts and one-color images in memory, by URL: the tests touch no file. It
remembers every URL it was asked for
*/
class MemoryProvider extends WrlResourceProvider {
    private readonly texts: HashMap<string, string> = new HashMap<string, string>();
    private readonly pictures: HashMap<string, Int32Array> = new HashMap<string, Int32Array>();
    readonly opened: ArrayList<string> = new ArrayList<string>();
    readonly imagesRead: ArrayList<string> = new ArrayList<string>();

    public put(url: string, text: string): void {
        this.texts.put(url, text);
    }

    /**
    An image of `rows` rows of one pixel, row 0 at the top, each of the color 0xRRGGBB given
    */
    public putImage(url: string, rows: Int32Array): void {
        this.pictures.put(url, rows);
    }

    public override open(url: string): PersistenceElement | null {
        this.opened.add(url);
        let found: string | null = this.texts.get(url) ?? null;
        if (found === null) {
            return null;
        }
        return FilePersistenceElement.ofBytes(new TextEncoder().encode(found));
    }

    public override readImage(url: string): Image | null {
        this.imagesRead.add(url);
        let found: Int32Array | null = this.pictures.get(url) ?? null;
        if (found === null) {
            return null;
        }
        let image: RGBImageUncompressed = new RGBImageUncompressed();
        let height: number = found.length;
        image.init(1, height);
        for (let y: number = 0; y < height; y++) {
            let color: number = found[y]!;
            image.putPixel(0, y, ((color >> 16) << 24) >> 24, ((color >> 8) << 24) >> 24, (color << 24) >> 24);
        }
        return image;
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

describe("PersistenceWrlTest", () => {
    it("ImportsInlinesInPlaceWithTheirOwnBaseUrls", () => {
        new PersistenceWrlTest().ImportsInlinesInPlaceWithTheirOwnBaseUrls();
    });
    it("InlineTriesItsUrlsInOrderAndReportsWhenNoneOpens", () => {
        new PersistenceWrlTest().InlineTriesItsUrlsInOrderAndReportsWhenNoneOpens();
    });
    it("InlineThatIncludesItselfIsReportedOnce", () => {
        new PersistenceWrlTest().InlineThatIncludesItselfIsReportedOnce();
    });
    it("InlineWithAnErrorGivesWayToItsNextUrl", () => {
        new PersistenceWrlTest().InlineWithAnErrorGivesWayToItsNextUrl();
    });
    it("ExternProtoComesFromTheProvider", () => {
        new PersistenceWrlTest().ExternProtoComesFromTheProvider();
    });
    it("ImageTextureComesFromTheProviderWithItsTopRowUp", () => {
        new PersistenceWrlTest().ImageTextureComesFromTheProviderWithItsTopRowUp();
    });
    it("PanoramaBecomesACubemapWithTheFacesOfTheSameName", () => {
        new PersistenceWrlTest().PanoramaBecomesACubemapWithTheFacesOfTheSameName();
    });
    it("IncompletePanoramaGivesTheSkyColor", () => {
        new PersistenceWrlTest().IncompletePanoramaGivesTheSkyColor();
    });
    it("DocumentWithAnErrorLeavesTheSceneAsItWas", () => {
        new PersistenceWrlTest().DocumentWithAnErrorLeavesTheSceneAsItWas();
    });
    it("ExportedSceneImportsBack", () => {
        new PersistenceWrlTest().ExportedSceneImportsBack();
    });
    it("ShapeUnderAZeroScaleIsLeftOutAndReported", () => {
        new PersistenceWrlTest().ShapeUnderAZeroScaleIsLeftOutAndReported();
    });
});
