import { describe, expect, it } from "vitest";
import { VITRAL_REPOSITORY_ROOT } from "../../../ReaderTestPaths.js";
import { WrlResourceProvider } from "vsdk/toolkit/io/geometry/vrml/WrlResourceProvider.js";
import type { PersistenceElement } from "vsdk/toolkit/io/PersistenceElement.js";
import { ArrayList } from "java/util/ArrayList.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { FilePersistenceElement } from "../../../../../../main/vsdk/toolkit/io/FilePersistenceElement.js";
import * as fs from "node:fs";
import { IOException } from "java/io/IOException.js";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { Integer } from "java/lang/Integer.js";
import { ReaderWrl } from "vsdk/toolkit/io/geometry/vrml/ReaderWrl.js";
import { WriterWrl } from "vsdk/toolkit/io/geometry/vrml/WriterWrl.js";
import { WrlBuiltInNodeTypes } from "vsdk/toolkit/io/geometry/vrml/WrlBuiltInNodeTypes.js";
import type { WrlDiagnostic } from "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.js";
import type { WrlDocument } from "vsdk/toolkit/io/geometry/vrml/WrlDocument.js";
import type { WrlFieldDeclaration } from "vsdk/toolkit/io/geometry/vrml/WrlFieldDeclaration.js";
import { WrlFieldTypeId } from "vsdk/toolkit/io/geometry/vrml/WrlFieldTypeId.js";
import type { WrlFieldValue } from "vsdk/toolkit/io/geometry/vrml/WrlFieldValue.js";
import type { WrlNode } from "vsdk/toolkit/io/geometry/vrml/WrlNode.js";
import type { WrlNodeType } from "vsdk/toolkit/io/geometry/vrml/WrlNodeType.js";
import type { WrlPrototype } from "vsdk/toolkit/io/geometry/vrml/WrlPrototype.js";
import { WrlPrototypeExpander } from "vsdk/toolkit/io/geometry/vrml/WrlPrototypeExpander.js";
import { _WrlParser } from "vsdk/toolkit/io/geometry/vrml/_WrlParser.js";

class ReaderWrlTest {
    private static readonly SCENES: string = VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml";

    // TypeScript port note: the sources of this port
    private static readonly SOURCES: string =
        VITRAL_REPOSITORY_ROOT + "/typescript/base/src/main/vsdk/toolkit/io/geometry/vrml";

    private static diagnosticsText(diagnostics: ArrayList<WrlDiagnostic>): string {
        let text: string = "";
        for (let i: number = 0; i < diagnostics.size(); i++) {
            text += diagnostics.get(i).toString();
            text += "\n";
        }
        return text;
    }

    private static readText(text: string, diagnostics: ArrayList<WrlDiagnostic>): WrlDocument | null {
        let source: FilePersistenceElement = FilePersistenceElement.ofBytes(new TextEncoder().encode(text));
        return ReaderWrl.readDocument(source, diagnostics);
    }

    private static readFile(path: string, diagnostics: ArrayList<WrlDiagnostic>): WrlDocument | null {
        let source: FilePersistenceElement;
        try {
            source = FilePersistenceElement.open(path, "read");
        } catch (caught) {
            if (caught instanceof IOException) {
                return null;
            } else {
                throw caught;
            }
        }
        try {
            return ReaderWrl.readDocument(source, diagnostics);
        } finally {
            source.close();
        }
    }

    private static readBytes(path: string): Uint8Array {
        try {
            return new Uint8Array(fs.readFileSync(path));
        } catch {
            return new Uint8Array(0);
        }
    }

    private static write(document: WrlDocument, significantDigits: number = 0): string {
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
    The files of the folder with that extension, sorted by name
    */
    private static filesIn(directory: string, extension: string): ArrayList<string> {
        let names: string[] | null = fs.existsSync(directory) ? fs.readdirSync(directory) : null;
        let files: ArrayList<string> = new ArrayList<string>();
        for (let i: number = 0; names !== null && i < names.length; i++) {
            let name: string = names[i]!;
            if (name.length > extension.length && name.endsWith(extension)) {
                files.add(directory + "/" + name);
            }
        }
        files.sort(null);
        return files;
    }

    /**
    Writes, reads back and writes again: the two texts are the same
    */
    private static expectStableRoundTrip(document: WrlDocument, name: string): void {
        let first: string = ReaderWrlTest.write(document);
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let again: WrlDocument | null = ReaderWrlTest.readText(first, diagnostics);
        expect(again, String(name + "\n" + ReaderWrlTest.diagnosticsText(diagnostics) + first)).not.toBeNull();
        expect(
            ReaderWrl.hasErrors(diagnostics),
            String(name + "\n" + ReaderWrlTest.diagnosticsText(diagnostics) + first),
        ).toBe(false);
        expect(ReaderWrlTest.write(again!), String(name)).toEqual(first);
        expect(again!.getNodeCount(), String(name)).toEqual(document.getNodeCount());
    }

    public BuiltInTableHasEveryVrml97NodeType(): void {
        expect(WrlBuiltInNodeTypes.getCount()).toEqual(54);
        let extrusion: WrlNodeType | null = WrlBuiltInNodeTypes.find("Extrusion");
        expect(extrusion).not.toBeNull();
        let crossSection: WrlFieldDeclaration | null = extrusion!.findDeclaration("crossSection");
        expect(crossSection).not.toBeNull();
        expect(crossSection!.getType()).toEqual(WrlFieldTypeId.WRL_MFVEC2F);
        expect(crossSection!.getValue().getValueCount()).toEqual(5);
        let navigation: WrlNodeType | null = WrlBuiltInNodeTypes.find("NavigationInfo");
        expect(navigation).not.toBeNull();
        expect(navigation!.findDeclaration("type")!.getValue().getStringCount()).toEqual(2);
        expect(navigation!.findDeclaration("type")!.getValue().getString(0) === "WALK").toBe(true);
        let shape: WrlNodeType | null = WrlBuiltInNodeTypes.find("Shape");
        expect(shape).not.toBeNull();
        expect(shape!.getDeclarationCount()).toEqual(2);
        expect(WrlBuiltInNodeTypes.find("Script")!.isScript()).toBe(true);
        expect(WrlBuiltInNodeTypes.find("Teapot")).toBeNull();
        let transform: WrlNodeType | null = WrlBuiltInNodeTypes.find("Transform");
        expect(transform).not.toBeNull();
        expect(transform!.findEventIn("set_translation")).not.toBeNull();
        expect(transform!.findEventIn("addChildren")).not.toBeNull();
        expect(transform!.findEventOut("translation_changed")).not.toBeNull();
        expect(transform!.findEventOut("bboxSize")).toBeNull();
    }

    public ReadsValuesDefaultsAndDefUse(): void {
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let document: WrlDocument | null = ReaderWrlTest.readText(
            "#VRML V2.0 utf8\n" +
                "DEF ball Transform { translation 1,2 3 children [ Shape { geometry Sphere { radius 2.5 } } ] }\n" +
                "Transform { children USE ball }\n",
            diagnostics,
        );
        expect(document, String(ReaderWrlTest.diagnosticsText(diagnostics))).not.toBeNull();
        expect(diagnostics.size()).toEqual(0);
        let roots: ArrayList<WrlNode> = document!.getRootNodes();
        expect(roots.size()).toEqual(2);
        let ball: WrlNode = roots.get(0);
        expect(ball.getDefName() === "ball").toBe(true);
        let translation: WrlFieldValue = ball.getValue("translation");
        expect(translation.getNumberCount()).toEqual(3);
        expect(translation.getNumber(2)).toEqual(3.0);
        let scale: WrlFieldValue = ball.getValue("scale");
        expect(scale.getNumberCount()).toEqual(3);
        expect(scale.getNumber(0)).toEqual(1.0);
        let shape: WrlNode = ball.getValue("children").getNode(0);
        let sphere: WrlNode = shape.getValue("geometry").getNode(0);
        expect(sphere.getValue("radius").getNumber(0)).toEqual(2.5);
        expect(roots.get(1).getValue("children").getNode(0)).toEqual(ball);
    }

    public ConvertsNumbersAsAnnexA(): void {
        let value: Float64Array = new Float64Array([0.0]);
        expect(_WrlParser.convertNumber("0x1F", true, value)).toBe(true);
        expect(value[0]).toEqual(31.0);
        expect(_WrlParser.convertNumber("-12", true, value)).toBe(true);
        expect(value[0]).toEqual(-12.0);
        expect(_WrlParser.convertNumber("1.5", true, value)).toBe(false);
        expect(_WrlParser.convertNumber(".5e+1", false, value)).toBe(true);
        expect(value[0]).toEqual(5.0);
        expect(_WrlParser.convertNumber("7.", false, value)).toBe(true);
        expect(value[0]).toEqual(7.0);
        expect(_WrlParser.convertNumber("1e", false, value)).toBe(false);
        expect(_WrlParser.convertNumber("-", false, value)).toBe(false);
        expect(_WrlParser.convertNumber("1.2.3", false, value)).toBe(false);
        expect(WriterWrl.formatNumber(10.0, 0) === "10").toBe(true);
        expect(WriterWrl.formatNumber(0.1, 0) === "0.1").toBe(true);
        expect(WriterWrl.formatNumber(1.0e7, 0) === "1E7").toBe(true);
        expect(WriterWrl.formatNumber(1.0 / 3.0, 4) === "0.3333").toBe(true);
    }

    public ReadsAndRewritesEveryTestScene(): void {
        let files: ArrayList<string> = ReaderWrlTest.filesIn(ReaderWrlTest.SCENES, ".wrl");
        expect(files.size()).toBeGreaterThanOrEqual(15);
        for (const file of files) {
            let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
            let document: WrlDocument | null = ReaderWrlTest.readFile(file, diagnostics);
            expect(document, String(file + "\n" + ReaderWrlTest.diagnosticsText(diagnostics))).not.toBeNull();
            expect(
                ReaderWrl.hasErrors(diagnostics),
                String(file + "\n" + ReaderWrlTest.diagnosticsText(diagnostics)),
            ).toBe(false);
            ReaderWrlTest.expectStableRoundTrip(document!, file);
        }
    }

    /**
    Each file says, in a comment `# expect-error: line N: text`, the line and the start of its first error
    */
    public ReportsTheExpectedErrorOfEachErrorScene(): void {
        let files: ArrayList<string> = ReaderWrlTest.filesIn(String(ReaderWrlTest.SCENES) + "/errors", ".wrl");
        expect(files.size()).toBeGreaterThanOrEqual(15);
        for (const file of files) {
            // The bytes as they are: an error file may hold bytes that are not
            // UTF-8
            let bytes: Uint8Array = ReaderWrlTest.readBytes(file);
            let text: string = new TextDecoder("latin1").decode(bytes);
            let marker: string = "# expect-error: line ";
            let at: number = text.indexOf(marker);
            expect(at, String(file)).not.toEqual(-1);
            let lineEnd: number = text.indexOf("\n", at);
            let expectation: string = text.substring(at + marker.length, lineEnd);
            let line: number = Integer.parseInt(expectation.substring(0, expectation.indexOf(":")).trim());
            let message: string = expectation.substring(expectation.indexOf(": ") + 2);
            let comment: number = message.indexOf(" (");
            if (comment !== -1) {
                message = message.substring(0, comment);
            }

            let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
            ReaderWrl.readDocument(FilePersistenceElement.ofBytes(bytes), diagnostics);
            let first: WrlDiagnostic | null = null;
            for (let i: number = 0; i < diagnostics.size() && first === null; i++) {
                if (diagnostics.get(i).isError()) {
                    first = diagnostics.get(i);
                }
            }
            expect(first, String(file)).not.toBeNull();
            expect(first!.getLine(), String(file + "\n" + ReaderWrlTest.diagnosticsText(diagnostics))).toEqual(line);
            expect(first!.getMessage().startsWith(message), file).toBe(true);
        }
    }

    public KeepsPrototypesRoutesAndScripts(): void {
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let document: WrlDocument | null = ReaderWrlTest.readText(
            "#VRML V2.0 utf8\n" +
                "PROTO Ball [ field SFFloat size 1 eventIn SFVec3f moveTo ] {\n" +
                "  DEF place Transform { set_translation IS moveTo children Shape { geometry Sphere { radius IS size } } }\n" +
                "}\n" +
                "DEF clock TimeSensor { loop TRUE }\n" +
                "DEF mover PositionInterpolator { key [ 0 1 ] keyValue [ 0 0 0, 1 0 0 ] }\n" +
                "DEF ball Ball { size 2 }\n" +
                'DEF logic Script { eventIn SFFloat tick field SFNode target USE ball url "javascript: function tick(v) {}" }\n' +
                "ROUTE clock.fraction_changed TO mover.set_fraction\n" +
                "ROUTE mover.value_changed TO ball.moveTo\n",
            diagnostics,
        );
        expect(document, String(ReaderWrlTest.diagnosticsText(diagnostics))).not.toBeNull();
        expect(diagnostics.size(), String(ReaderWrlTest.diagnosticsText(diagnostics))).toEqual(0);
        expect(document!.getPrototypeCount()).toEqual(1);
        expect(document!.getRouteCount()).toEqual(2);
        let ball: WrlPrototype = document!.getPrototype(0);
        expect(ball.getFirstNode()).not.toBeNull();
        expect(ball.getFirstNode()!.getTypeName() === "Transform").toBe(true);
        let roots: ArrayList<WrlNode> = document!.getRootNodes();
        expect(roots.size()).toEqual(4);
        expect(roots.get(2).getType()).toEqual(ball.getNodeType());
        expect(roots.get(2).getValue("size").getNumber(0)).toEqual(2.0);
        let script: WrlNode = roots.get(3);
        expect(script.getInterfaceDeclarationCount()).toEqual(2);
        expect(script.getValue("target").getNode(0)).toEqual(roots.get(2));
        ReaderWrlTest.expectStableRoundTrip(document!, "prototypes");
    }

    public WritesSharedNodesWithGeneratedNames(): void {
        let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let document: WrlDocument | null = ReaderWrlTest.readText(
            "#VRML V2.0 utf8\n" +
                "Group { children [ DEF a Shape { geometry Box { size 1 2 3 } } USE a ] }\n" +
                "PixelTexture { image 2 1 3 0xFF0000 0x00FF00 }\n",
            diagnostics,
        );
        expect(document, String(ReaderWrlTest.diagnosticsText(diagnostics))).not.toBeNull();
        let text: string = ReaderWrlTest.write(document!);
        expect(JavaTestSupport.containsAll(text, "DEF a Shape"), String(text)).toBe(true);
        expect(JavaTestSupport.containsAll(text, "USE a"), String(text)).toBe(true);
        expect(JavaTestSupport.containsAll(text, "size 1 2 3"), String(text)).toBe(true);
        expect(JavaTestSupport.containsAll(text, "0xFF0000 0x00FF00"), String(text)).toBe(true);
    }

    /**
    Optional: the examples of Annex D and the NIST conformance files, in the
    directory named by VITRAL_VRML_CORPUS (not searched recursively). Each
    valid file must round trip, before and after expanding its prototypes
    */
    public ReadsAnExternalCorpusWhenGiven(): void {
        let corpus: string | undefined = process.env["VITRAL_VRML_CORPUS"];
        if (!(corpus !== undefined)) return;
        let files: ArrayList<string> = ReaderWrlTest.filesIn(corpus, ".wrl");
        let failures: number = 0;
        for (const file of files) {
            let diagnostics: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
            let document: WrlDocument | null = ReaderWrlTest.readFile(file, diagnostics);
            if (document === null || ReaderWrl.hasErrors(diagnostics)) {
                failures++;
            }
            if (document !== null) {
                ReaderWrlTest.expectStableRoundTrip(document, file);
            }
            if (document !== null && !ReaderWrl.hasErrors(diagnostics)) {
                let provider: FileProvider = new FileProvider();
                let expansion: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
                let expanded: WrlDocument = WrlPrototypeExpander.expand(document, file, provider, expansion);
                expect(
                    ReaderWrl.hasErrors(expansion),
                    String(file + "\n" + ReaderWrlTest.diagnosticsText(expansion)),
                ).toBe(false);
                ReaderWrlTest.expectStableRoundTrip(expanded, file + " (expanded)");
            }
        }
        expect(failures, String("of " + files.size() + " files")).toEqual(0);
    }

    /**
    The parser reaches data only through PersistenceElement; the file resource adapter performs file I/O.
    Java port note: the calls are the ones of the JDK; java.io.IOException,
    which PersistenceElement throws, is allowed
    */
    public PackageUsesNoFileOrStreamCalls(): void {
        // TypeScript port note: the modules of Node and of @vitral/fs
        let forbidden: (string | null)[] = [
            "java/io/File",
            "FileInputStream",
            "FileOutputStream",
            "RandomAccessFile",
            "FileReader",
            "FileWriter",
            "java/nio/file",
            '"node:',
            "process.",
            "@vitral/fs",
            null,
        ];
        let files: ArrayList<string> = ReaderWrlTest.filesIn(ReaderWrlTest.SOURCES, ".ts");
        expect(files.size()).toBeGreaterThanOrEqual(30);
        for (const file of files) {
            let name: string = file.substring(file.lastIndexOf("/") + 1);
            if (name === "WrlFileResourceProvider.ts") {
                continue;
            }
            let text: string = new TextDecoder().decode(ReaderWrlTest.readBytes(file));
            for (let i: number = 0; forbidden[i] !== null; i++) {
                expect(JavaTestSupport.containsAny(text, forbidden[i]), String(file + " uses " + forbidden[i])).toBe(
                    false,
                );
            }
        }
    }
}

/**
Files of the test machine
*/
class FileProvider extends WrlResourceProvider {
    public override open(url: string): PersistenceElement | null {
        try {
            return FilePersistenceElement.open(url, "read");
        } catch (caught) {
            if (caught instanceof IOException) {
                return null;
            } else {
                throw caught;
            }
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

describe("ReaderWrlTest", () => {
    it("BuiltInTableHasEveryVrml97NodeType", () => {
        new ReaderWrlTest().BuiltInTableHasEveryVrml97NodeType();
    });
    it("ReadsValuesDefaultsAndDefUse", () => {
        new ReaderWrlTest().ReadsValuesDefaultsAndDefUse();
    });
    it("ConvertsNumbersAsAnnexA", () => {
        new ReaderWrlTest().ConvertsNumbersAsAnnexA();
    });
    it("ReadsAndRewritesEveryTestScene", () => {
        new ReaderWrlTest().ReadsAndRewritesEveryTestScene();
    });
    it("ReportsTheExpectedErrorOfEachErrorScene", () => {
        new ReaderWrlTest().ReportsTheExpectedErrorOfEachErrorScene();
    });
    it("KeepsPrototypesRoutesAndScripts", () => {
        new ReaderWrlTest().KeepsPrototypesRoutesAndScripts();
    });
    it("WritesSharedNodesWithGeneratedNames", () => {
        new ReaderWrlTest().WritesSharedNodesWithGeneratedNames();
    });
    it("ReadsAnExternalCorpusWhenGiven", () => {
        new ReaderWrlTest().ReadsAnExternalCorpusWhenGiven();
    });
    it("PackageUsesNoFileOrStreamCalls", () => {
        new ReaderWrlTest().PackageUsesNoFileOrStreamCalls();
    });
});
