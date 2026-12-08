import { describe, expect, it } from "vitest";
import { VITRAL_REPOSITORY_ROOT } from "../../../ReaderTestPaths.js";
import { HashMap } from "java/util/HashMap.js";
import { File } from "../../../../../../main/java/io/File.js";
import { ArrayList } from "java/util/ArrayList.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { FilePersistenceElement } from "../../../../../../main/vsdk/toolkit/io/FilePersistenceElement.js";
import { IOException } from "java/io/IOException.js";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import type { PersistenceElement } from "vsdk/toolkit/io/PersistenceElement.js";
import { ReaderWrl } from "vsdk/toolkit/io/geometry/vrml/ReaderWrl.js";
import { WriterWrl } from "vsdk/toolkit/io/geometry/vrml/WriterWrl.js";
import type { WrlDiagnostic } from "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.js";
import type { WrlDocument } from "vsdk/toolkit/io/geometry/vrml/WrlDocument.js";
import type { WrlFieldValue } from "vsdk/toolkit/io/geometry/vrml/WrlFieldValue.js";
import type { WrlNode } from "vsdk/toolkit/io/geometry/vrml/WrlNode.js";
import { WrlPrototypeExpander } from "vsdk/toolkit/io/geometry/vrml/WrlPrototypeExpander.js";
import { WrlResourceProvider } from "vsdk/toolkit/io/geometry/vrml/WrlResourceProvider.js";

class WrlPrototypeExpanderTest {
    private static readonly SCENES: string = VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml";

    private static diagnosticsText(diagnostics: ArrayList<WrlDiagnostic>): string {
        let text: string = "";
        for (let i: number = 0; i < diagnostics.size(); i++) {
            text += diagnostics.get(i).toString();
            text += "\n";
        }
        return text;
    }

    private static readText(text: string): WrlDocument | null {
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let source: FilePersistenceElement = FilePersistenceElement.ofBytes(new TextEncoder().encode(text));
        let document: WrlDocument | null = ReaderWrl.readDocument(source, diagnostics);
        expect(document, String(WrlPrototypeExpanderTest.diagnosticsText(diagnostics))).not.toBeNull();
        expect(ReaderWrl.hasErrors(diagnostics), String(WrlPrototypeExpanderTest.diagnosticsText(diagnostics))).toBe(
            false,
        );
        return document;
    }

    private static write(document: WrlDocument): string {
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
        expect(WriterWrl.writeDocument(document, target)).toBe(true);
        return new TextDecoder().decode(output.toByteArray());
    }

    private static child(node: WrlNode, field: string, index: number = 0): WrlNode | null {
        let value: WrlFieldValue = node.getValue(field);
        return index < value.getNodeCount() ? value.getNode(index) : null;
    }

    /**
    diffuseColor of Shape.appearance.material
    */
    private static diffuseOf(shape: WrlNode): WrlFieldValue {
        return WrlPrototypeExpanderTest.child(
            WrlPrototypeExpanderTest.child(shape, "appearance")!,
            "material",
        )!.getValue("diffuseColor");
    }

    private static expectNumbers(value: WrlFieldValue, a: number, b: number, c: number): void {
        expect(value.getNumberCount()).toEqual(3);
        expect(value.getNumber(0)).toEqual(a);
        expect(value.getNumber(1)).toEqual(b);
        expect(value.getNumber(2)).toEqual(c);
    }

    public ResolvesUrlsAgainstTheNamingFile(): void {
        expect(WrlResourceProvider.resolve("lib.wrl#Pillar", "scenes/main.wrl") === "scenes/lib.wrl").toBe(true);
        expect(WrlResourceProvider.resolve("lib.wrl", "main.wrl") === "lib.wrl").toBe(true);
        expect(WrlResourceProvider.resolve("http://host/lib.wrl#X", "a/b.wrl") === "http://host/lib.wrl").toBe(true);
        expect(WrlResourceProvider.resolve("/root/lib.wrl", "a/b.wrl") === "/root/lib.wrl").toBe(true);
        expect(WrlResourceProvider.resolve("#Local", "a/b.wrl") === "a/b.wrl").toBe(true);
        expect(WrlResourceProvider.getFragment("lib.wrl#Pillar") === "Pillar").toBe(true);
        expect(WrlResourceProvider.getFragment("lib.wrl").length === 0).toBe(true);
    }

    /**
    The expectations written in the comment of etc/geometry/vrml/prototypes.wrl
    */
    public ExpandsThePrototypesScene(): void {
        let url: string = String(WrlPrototypeExpanderTest.SCENES) + "/prototypes.wrl";
        let source: PersistenceElement | null = new FileProvider().open(url);
        expect(source).not.toBeNull();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let document: WrlDocument | null = ReaderWrl.readDocument(source!, diagnostics);
        expect(document, String(WrlPrototypeExpanderTest.diagnosticsText(diagnostics))).not.toBeNull();

        let provider: FileProvider = new FileProvider();
        let expanded: WrlDocument = WrlPrototypeExpander.expand(document!, url, provider, diagnostics);
        expect(expanded).not.toBeNull();
        expect(diagnostics.size(), String(WrlPrototypeExpanderTest.diagnosticsText(diagnostics))).toEqual(0);
        expect(expanded.getPrototypeCount()).toEqual(0);
        for (let i: number = 0; i < expanded.getNodeCount(); i++) {
            expect(expanded.getNode(i).getType().isBuiltIn(), String(expanded.getNode(i).getTypeName())).toBe(true);
        }

        let roots: ArrayList<WrlNode> = expanded.getRootNodes();
        expect(roots.size()).toEqual(6);

        let redBox: WrlNode | null = WrlPrototypeExpanderTest.child(roots.get(1), "children");
        expect(redBox).not.toBeNull();
        expect(redBox!.getTypeName() === "Shape").toBe(true);
        WrlPrototypeExpanderTest.expectNumbers(WrlPrototypeExpanderTest.diffuseOf(redBox!), 1, 0, 0);
        WrlPrototypeExpanderTest.expectNumbers(
            WrlPrototypeExpanderTest.child(redBox!, "geometry")!.getValue("size"),
            1,
            1,
            1,
        );

        let blueBox: WrlNode | null = WrlPrototypeExpanderTest.child(roots.get(2), "children");
        WrlPrototypeExpanderTest.expectNumbers(WrlPrototypeExpanderTest.diffuseOf(blueBox!), 0, 0, 1);
        WrlPrototypeExpanderTest.expectNumbers(
            WrlPrototypeExpanderTest.child(blueBox!, "geometry")!.getValue("size"),
            2,
            1,
            1,
        );

        let pair: WrlNode | null = WrlPrototypeExpanderTest.child(roots.get(3), "children");
        expect(pair!.getTypeName() === "Group").toBe(true);
        let left: WrlNode | null = WrlPrototypeExpanderTest.child(
            WrlPrototypeExpanderTest.child(pair!, "children", 0)!,
            "children",
        );
        let right: WrlNode | null = WrlPrototypeExpanderTest.child(
            WrlPrototypeExpanderTest.child(pair!, "children", 1)!,
            "children",
        );
        expect(WrlPrototypeExpanderTest.child(left!, "appearance")).toEqual(
            WrlPrototypeExpanderTest.child(right!, "appearance"),
        );
        WrlPrototypeExpanderTest.expectNumbers(WrlPrototypeExpanderTest.diffuseOf(left!), 1, 0.5, 0);
        expect(WrlPrototypeExpanderTest.child(left!, "geometry")!.getTypeName() === "Sphere").toBe(true);

        let chain: WrlNode = roots.get(4);
        expect(chain.getTypeName() === "Transform").toBe(true);
        WrlPrototypeExpanderTest.expectNumbers(chain.getValue("translation"), 5, 0, 0);
        let cone: WrlNode | null = WrlPrototypeExpanderTest.child(chain, "children");
        expect(WrlPrototypeExpanderTest.child(cone!, "geometry")!.getTypeName() === "Cone").toBe(true);
        WrlPrototypeExpanderTest.expectNumbers(WrlPrototypeExpanderTest.diffuseOf(cone!), 0, 1, 0);

        let pillar: WrlNode | null = WrlPrototypeExpanderTest.child(roots.get(5), "children");
        expect(pillar).not.toBeNull();
        let cylinder: WrlNode | null = WrlPrototypeExpanderTest.child(pillar!, "geometry");
        expect(cylinder!.getTypeName() === "Cylinder").toBe(true);
        expect(cylinder!.getValue("height").getNumber(0)).toEqual(3.0);
        expect(cylinder!.getValue("radius").getNumber(0)).toEqual(0.3);
        WrlPrototypeExpanderTest.expectNumbers(WrlPrototypeExpanderTest.diffuseOf(pillar!), 1, 1, 0);

        // The copies of a PROTO body repeat its DEF names; the writer makes them unique
        let text: string = WrlPrototypeExpanderTest.write(expanded);
        expect(JavaTestSupport.containsAll(text, "DEF boxMaterial Material"), String(text)).toBe(true);
        expect(JavaTestSupport.containsAll(text, "DEF boxMaterial_2 Material"), String(text)).toBe(true);
        expect(JavaTestSupport.containsAny(text, "PROTO"), String(text)).toBe(false);
        let again: WrlDocument | null = WrlPrototypeExpanderTest.readText(text);
        expect(WrlPrototypeExpanderTest.write(again!)).toEqual(text);
    }

    public KeepsNamesRoutesAndScriptValues(): void {
        let document: WrlDocument | null = WrlPrototypeExpanderTest.readText(
            "#VRML V2.0 utf8\n" +
                "PROTO Mover [ field SFFloat speed 2 eventIn SFVec3f moveTo exposedField SFColor tint 1 1 1 ] {\n" +
                "  Transform {\n" +
                "    set_translation IS moveTo\n" +
                "    children [\n" +
                "      Shape { appearance Appearance { material Material { diffuseColor IS tint } } }\n" +
                "      DEF logic Script { field SFFloat speed IS speed eventIn SFVec3f moveTo IS moveTo }\n" +
                "    ]\n" +
                "  }\n" +
                "}\n" +
                "DEF clock TimeSensor { }\n" +
                "DEF path PositionInterpolator { }\n" +
                "DEF ball Mover { speed 3 }\n" +
                "ROUTE clock.fraction_changed TO path.set_fraction\n" +
                "ROUTE path.value_changed TO ball.moveTo\n",
        );
        expect(document).not.toBeNull();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let expanded: WrlDocument = WrlPrototypeExpander.expand(document!, "main.wrl", null, diagnostics);

        expect(expanded.getRouteCount()).toEqual(1);
        expect(diagnostics.size()).toEqual(1);
        expect(diagnostics.get(0).isError()).toBe(false);
        expect(diagnostics.get(0).getLine()).toEqual(15);

        let roots: ArrayList<WrlNode> = expanded.getRootNodes();
        expect(roots.size()).toEqual(3);
        let ball: WrlNode = roots.get(2);
        expect(ball.getTypeName() === "Transform").toBe(true);
        expect(ball.getDefName() === "ball").toBe(true);
        expect(ball.findField("set_translation")).toBeNull();
        WrlPrototypeExpanderTest.expectNumbers(
            WrlPrototypeExpanderTest.diffuseOf(WrlPrototypeExpanderTest.child(ball, "children", 0)!),
            1,
            1,
            1,
        );
        let script: WrlNode | null = WrlPrototypeExpanderTest.child(ball, "children", 1);
        expect(script!.getInterfaceDeclarationCount()).toEqual(2);
        expect(script!.getValue("speed").getNumber(0)).toEqual(3.0);
        expect(script!.getInterfaceDeclaration(1).isMapped()).toBe(false);
        expect(script!.getInterfaceDeclaration(1).hasValue()).toBe(false);
    }

    public LeavesOutMissingExternalPrototypes(): void {
        let document: WrlDocument | null = WrlPrototypeExpanderTest.readText(
            "#VRML V2.0 utf8\n" +
                'EXTERNPROTO Gone [ field SFFloat size ] [ "missing.wrl#Gone" "urn:nowhere" ]\n' +
                "Group { children [ Gone { size 2 } Shape { } Gone { } ] }\n",
        );
        expect(document).not.toBeNull();
        let provider: MemoryProvider = new MemoryProvider();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let expanded: WrlDocument = WrlPrototypeExpander.expand(document!, "main.wrl", provider, diagnostics);
        let group: WrlNode = expanded.getRootNodes().get(0);
        expect(group.getValue("children").getNodeCount()).toEqual(1);
        expect(WrlPrototypeExpanderTest.child(group, "children")!.getTypeName() === "Shape").toBe(true);
        expect(diagnostics.size(), String(WrlPrototypeExpanderTest.diagnosticsText(diagnostics))).toEqual(1);
        expect(diagnostics.get(0).getLine()).toEqual(3);
    }

    public ResolvesNestedLibrariesAndStopsEndlessOnes(): void {
        let provider: MemoryProvider = new MemoryProvider();
        provider.put(
            "lib/shapes.wrl",
            "#VRML V2.0 utf8\n" +
                'EXTERNPROTO Inner [ field SFFloat r ] "more/inner.wrl"\n' +
                "PROTO Outer [ field SFFloat r 4 ] { Transform { children Inner { r IS r } } }\n",
        );
        provider.put(
            "lib/more/inner.wrl",
            "#VRML V2.0 utf8\n" + "PROTO Inner [ field SFFloat r 1 ] { Shape { geometry Sphere { radius IS r } } }\n",
        );
        provider.put(
            "lib/loop.wrl",
            "#VRML V2.0 utf8\n" +
                'EXTERNPROTO Self [ ] "loop.wrl#Loop"\n' +
                "PROTO Loop [ ] { Group { children Self { } } }\n",
        );
        let document: WrlDocument | null = WrlPrototypeExpanderTest.readText(
            "#VRML V2.0 utf8\n" +
                'EXTERNPROTO Outer [ field SFFloat r ] "lib/shapes.wrl#Outer"\n' +
                'EXTERNPROTO Loop [ ] "lib/loop.wrl#Loop"\n' +
                "Outer { }\n" +
                "Loop { }\n",
        );
        expect(document).not.toBeNull();
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let expanded: WrlDocument = WrlPrototypeExpander.expand(document!, "main.wrl", provider, diagnostics);
        let roots: ArrayList<WrlNode> = expanded.getRootNodes();
        expect(roots.size()).toEqual(2);
        let sphere: WrlNode | null = WrlPrototypeExpanderTest.child(
            WrlPrototypeExpanderTest.child(roots.get(0), "children")!,
            "geometry",
        );
        expect(sphere).not.toBeNull();
        expect(sphere!.getValue("radius").getNumber(0)).toEqual(4.0);
        let depthError: boolean = false;
        for (let i: number = 0; i < diagnostics.size(); i++) {
            depthError = depthError || diagnostics.get(i).isError();
        }
        expect(depthError, String(WrlPrototypeExpanderTest.diagnosticsText(diagnostics))).toBe(true);
    }
}

/**
Files of the test machine, as the applications will give them
*/
class FileProvider extends WrlResourceProvider {
    public override open(url: string): PersistenceElement | null {
        try {
            return FilePersistenceElement.open(new File(url), "read");
        } catch (caught) {
            if (caught instanceof IOException) {
                return null;
            } else {
                throw caught;
            }
        }
    }
}

/**
Texts in memory, by URL
*/
class MemoryProvider extends WrlResourceProvider {
    private readonly files: HashMap<string, string> = new HashMap<string, string>();

    public put(url: string, text: string): void {
        this.files.put(url, text);
    }

    public override open(url: string): PersistenceElement | null {
        let found: string | null = this.files.get(url) ?? null;
        if (found === null) {
            return null;
        }
        return FilePersistenceElement.ofBytes(new TextEncoder().encode(found));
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

describe("WrlPrototypeExpanderTest", () => {
    it("ResolvesUrlsAgainstTheNamingFile", () => {
        new WrlPrototypeExpanderTest().ResolvesUrlsAgainstTheNamingFile();
    });
    it("ExpandsThePrototypesScene", () => {
        new WrlPrototypeExpanderTest().ExpandsThePrototypesScene();
    });
    it("KeepsNamesRoutesAndScriptValues", () => {
        new WrlPrototypeExpanderTest().KeepsNamesRoutesAndScriptValues();
    });
    it("LeavesOutMissingExternalPrototypes", () => {
        new WrlPrototypeExpanderTest().LeavesOutMissingExternalPrototypes();
    });
    it("ResolvesNestedLibrariesAndStopsEndlessOnes", () => {
        new WrlPrototypeExpanderTest().ResolvesNestedLibrariesAndStopsEndlessOnes();
    });
});
