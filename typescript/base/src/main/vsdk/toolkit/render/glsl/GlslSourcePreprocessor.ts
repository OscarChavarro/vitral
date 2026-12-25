import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { GlslProgramComposition } from "./GlslProgramComposition.js";
import type { GlslSourceReader } from "./GlslSourceReader.js";

const INCLUDE_DIRECTIVE = "#include";
const SLOT_DIRECTIVE = "#slot";
const VERSION_DIRECTIVE = "#version";

function contains(list: ArrayList<string>, value: string): boolean {
    for (let i = 0; i < list.size(); i++) {
        if (list.get(i) === value) {
            return true;
        }
    }
    return false;
}

function isBlank(character: string): boolean {
    return character === " " || character === "\t" || character === "\r" || character === "\n";
}

/** Java's `String.trim`: removes the characters up to the space at both ends */
function trim(text: string): string {
    let start = 0;
    let end: number = text.length;
    while (start < end && text.charCodeAt(start) <= 0x20) {
        start++;
    }
    while (end > start && text.charCodeAt(end - 1) <= 0x20) {
        end--;
    }
    return text.substring(start, end);
}

/**
@param positionRef C++ pointer parameter: `position[0]` is where the search
starts, and it is moved past the word
@return the next word of `text` from `position[0]` on (empty at the end)
*/
/// BORROW: `positionRef`: valid during the call
function nextWord(text: string, positionRef: number[]): string {
    let start: number = positionRef[0]!;
    while (start < text.length && isBlank(text.charAt(start))) {
        start++;
    }
    let end: number = start;
    while (end < text.length && !isBlank(text.charAt(end))) {
        end++;
    }
    positionRef[0] = end;
    return text.substring(start, end);
}

/**
@return the names of the parameters of a parameter list ("vec3 a, in vec2 b"
gives "a, b")
*/
function argumentsOf(parameters: string): string {
    let args = "";
    let start = 0;
    while (start <= parameters.length) {
        const comma: number = parameters.indexOf(",", start);
        const end: number = comma < 0 ? parameters.length : comma;
        const parameter: string = trim(parameters.substring(start, end));
        if (parameter.length > 0 && parameter !== "void") {
            const position: number[] = [0];
            let name = "";
            let word: string = nextWord(parameter, position);
            while (word.length > 0) {
                name = word;
                word = nextWord(parameter, position);
            }
            if (args.length > 0) {
                args += ", ";
            }
            args += name;
        }
        if (comma < 0) {
            break;
        }
        start = comma + 1;
    }
    return args;
}

/**
The state of the composition of one shader
*/
class Expansion {
    /// BORROW: given by the caller of the preprocessor; valid during the expansion
    private readonly readerRef: GlslSourceReader;
    /// BORROW: given by the caller of the preprocessor; valid during the expansion
    private readonly compositionRef: GlslProgramComposition;
    // Files already inserted (each one is inserted once)
    private readonly inserted: ArrayList<string> = new ArrayList<string>();
    // Files being inserted, the outermost first
    private readonly inProgress: ArrayList<string> = new ArrayList<string>();
    private readonly declaredSlots: ArrayList<string> = new ArrayList<string>();
    private readonly sourceNames: ArrayList<string> = new ArrayList<string>();
    private output = "";
    private problem = "";

    /// BORROW: `inReaderRef`: kept in attribute `readerRef`
    /// BORROW: `inCompositionRef`: kept in attribute `compositionRef`
    public constructor(inReaderRef: GlslSourceReader, inCompositionRef: GlslProgramComposition) {
        this.readerRef = inReaderRef;
        this.compositionRef = inCompositionRef;
    }

    private location(fileName: string, lineNumber: number): string {
        return fileName + ":" + String(lineNumber);
    }

    private fail(reason: string): boolean {
        this.problem = reason;
        return false;
    }

    private restoreLine(lineNumber: number, sourceNumber: number): void {
        this.output += "#line " + String(lineNumber) + " " + String(sourceNumber) + "\n";
    }

    private async expandInclude(line: string, fileName: string, lineNumber: number): Promise<boolean> {
        const open: number = line.indexOf('"');
        const close: number = open < 0 ? -1 : line.indexOf('"', open + 1);
        if (close < 0) {
            return this.fail("Malformed #include in " + this.location(fileName, lineNumber));
        }
        return this.expandFile(line.substring(open + 1, close), false, this.location(fileName, lineNumber));
    }

    private async expandSlot(line: string, fileName: string, lineNumber: number): Promise<boolean> {
        const position: number[] = [0];
        nextWord(line, position);
        const name: string = nextWord(line, position);
        const type: string = nextWord(line, position);
        const signature: string = trim(line.substring(position[0]!));
        const open: number = signature.indexOf("(");
        const close: number = signature.lastIndexOf(")");
        if (name.length === 0 || type.length === 0 || open <= 0 || close < open) {
            return this.fail(
                "Malformed #slot in " +
                    this.location(fileName, lineNumber) +
                    ": expected #slot NAME TYPE FUNCTION(PARAMETERS)",
            );
        }
        const functionName: string = trim(signature.substring(0, open));
        const parameters: string = signature.substring(open + 1, close);
        if (contains(this.declaredSlots, name)) {
            return this.fail("Slot " + name + " declared twice, again in " + this.location(fileName, lineNumber));
        }
        if (!this.compositionRef.hasSlot(name)) {
            return this.fail("Slot " + name + " of " + this.location(fileName, lineNumber) + " has no module bound");
        }
        this.declaredSlots.add(name);

        const modules: ArrayList<string> = this.compositionRef.getModules(name);
        for (let i = 0; i < modules.size(); i++) {
            if (
                !(await this.expandFile(
                    name + "/" + modules.get(i) + ".glsl",
                    false,
                    this.location(fileName, lineNumber),
                ))
            ) {
                return false;
            }
        }
        const args: string = argumentsOf(parameters);
        this.output += type + " " + functionName + "(" + parameters + ")\n{\n";
        this.output += "    " + type + " sum = " + type + "(0.0);\n";
        for (let i = 0; i < modules.size(); i++) {
            this.output += "    sum += " + functionName + "_" + modules.get(i) + "(" + args + ");\n";
        }
        this.output += "    return sum;\n}\n";
        return true;
    }

    public async expandFile(fileName: string, root: boolean, includedFrom: string): Promise<boolean> {
        if (contains(this.inProgress, fileName)) {
            let cycle = "";
            for (let i = 0; i < this.inProgress.size(); i++) {
                cycle += this.inProgress.get(i) + " -> ";
            }
            return this.fail("Inclusion cycle: " + cycle + fileName);
        }
        if (contains(this.inserted, fileName)) {
            return true;
        }
        const sourceHolder: string[] = [""];
        if (!(await this.readerRef.read(fileName, sourceHolder))) {
            if (root) {
                return this.fail("Shader not found: " + fileName);
            }
            return this.fail("Shader not found: " + fileName + ", included from " + includedFrom);
        }
        const source: string = sourceHolder[0]!;
        const sourceNumber: number = this.sourceNames.size();
        this.sourceNames.add(fileName);
        this.inserted.add(fileName);
        this.inProgress.add(fileName);
        if (!root) {
            this.restoreLine(1, sourceNumber);
        }

        let lineNumber = 1;
        let start = 0;
        while (start < source.length) {
            const newLine: number = source.indexOf("\n", start);
            const end: number = newLine < 0 ? source.length : newLine;
            let line: string = source.substring(start, end);
            if (line.endsWith("\r")) {
                line = line.substring(0, line.length - 1);
            }
            const trimmed: string = trim(line);
            if (trimmed.startsWith(INCLUDE_DIRECTIVE)) {
                if (!(await this.expandInclude(trimmed, fileName, lineNumber))) {
                    return false;
                }
                this.restoreLine(lineNumber + 1, sourceNumber);
            } else if (trimmed.startsWith(SLOT_DIRECTIVE)) {
                if (!(await this.expandSlot(trimmed, fileName, lineNumber))) {
                    return false;
                }
                this.restoreLine(lineNumber + 1, sourceNumber);
            } else if (!root && trimmed.startsWith(VERSION_DIRECTIVE)) {
                return this.fail("An included shader has no #version: " + this.location(fileName, lineNumber));
            } else {
                this.output += line;
                this.output += "\n";
            }
            if (newLine < 0) {
                break;
            }
            start = newLine + 1;
            lineNumber++;
        }
        this.inProgress.remove(this.inProgress.size() - 1);
        return true;
    }

    public getOutput(): string {
        return this.output;
    }

    public getProblem(): string {
        return this.problem;
    }

    public getSourceNames(): ArrayList<string> {
        return this.sourceNames;
    }
}

/**
Composes a GLSL shader from the partial shaders of the shader root
(`etc/glslShaders`) before it reaches the GLSL compiler, the same way in
every Vitral port (doc/commonMaterialPlan.md, section 2). Two directives
are added to GLSL:

- `#include "path/file.glsl"` inserts that file of the shader root. A file
  is inserted once per shader: a second inclusion is ignored, and a file
  that includes itself (directly or not) is an error. An included file has
  no `#version`.
- `#slot NAME TYPE FUNCTION(PARAMETERS)` declares an additive slot: the
  shader calls `FUNCTION`, whose value is the sum of the modules that the
  program binds to `NAME` (`GlslProgramComposition.addModule`). Each
  module is the file `NAME/MODULE.glsl`, inserted as an `#include`, that
  defines `TYPE FUNCTION_MODULE(PARAMETERS)`; the directive becomes those
  files followed by `FUNCTION`, which adds their values in binding order.
  A slot without a binding is an error.

So a shader names its algorithms by slot and the program chooses them:
the modules of a slot are independent files, and only the combinations
that a renderer asks for are composed, never all of them.

Each inserted file is preceded by `#line 1 N`, and the text after it by the
line where its parent continues, so the messages of the compiler name the
source string N, the N-th file of `outSourceNamesRef`.

TypeScript port note: `preprocess` is asynchronous, as `GlslSourceReader`.
The WebGL renderers adapt its result to GLSL ES 3.00 afterwards
(`WebGLShaderPreprocessor` of `@vitral/webgl`).
*/
export class GlslSourcePreprocessor {
    /// BORROW: reader of the caller; must outlive this preprocessor
    private readonly readerRef: GlslSourceReader;

    /** @param reader gives the files (not copied) */
    public constructor(reader: GlslSourceReader) {
        this.readerRef = reader;
    }

    /**
    @param fileName the shader, a path under the shader root
    @param composition the modules bound to the slots
    @param outProblemRef C++ output parameter (may be null): `outProblem[0]`
    receives the reason when the shader cannot be composed, or an empty
    string
    @param outSourceNamesRef receives the files, by source string number (may be null)
    @return the composed shader, or an empty string when it cannot be composed
    */
    /// BORROW: `outProblemRef`, `outSourceNamesRef`: valid during the call
    public async preprocess(
        fileName: string,
        composition: GlslProgramComposition,
        outProblemRef: string[] | null,
        outSourceNamesRef: ArrayList<string> | null,
    ): Promise<string> {
        const expansion: Expansion = new Expansion(this.readerRef, composition);
        const composed: boolean = await expansion.expandFile(fileName, true, "");
        if (outSourceNamesRef !== null) {
            outSourceNamesRef.clear();
            const names: ArrayList<string> = expansion.getSourceNames();
            for (let i = 0; i < names.size(); i++) {
                outSourceNamesRef.add(names.get(i));
            }
        }
        if (!composed) {
            if (outProblemRef !== null) {
                outProblemRef[0] = expansion.getProblem();
            }
            return "";
        }
        if (outProblemRef !== null) {
            outProblemRef[0] = "";
        }
        return expansion.getOutput();
    }
}
