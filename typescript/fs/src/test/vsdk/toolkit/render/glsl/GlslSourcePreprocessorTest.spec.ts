// Port of cpp/base/src/test/vsdk/toolkit/render/glsl/GlslSourcePreprocessorTest.cpp. It lives in
// @vitral/fs because its last case reads the shared shaders through GlslFolderSourceReader.
import { describe, it } from "vitest";
import {
    expectEq,
    expectGe,
    expectLt,
    expectTrue,
} from "../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { GlslProgramComposition } from "vsdk/toolkit/render/glsl/GlslProgramComposition.js";
import { GlslSourcePreprocessor } from "vsdk/toolkit/render/glsl/GlslSourcePreprocessor.js";
import { GlslSourceReader } from "vsdk/toolkit/render/glsl/GlslSourceReader.js";
import { GlslFolderSourceReader } from "../../../../../main/vsdk/toolkit/render/glsl/GlslFolderSourceReader.js";
import { VITRAL_REPOSITORY_ROOT } from "../../ReaderTestPaths.js";

/** Shader files kept in memory */
class MemorySourceReader extends GlslSourceReader {
    private readonly names: ArrayList<string> = new ArrayList<string>();
    private readonly sources: ArrayList<string> = new ArrayList<string>();

    public put(name: string, source: string): void {
        this.names.add(name);
        this.sources.add(source);
    }

    public read(name: string, outSource: string[]): Promise<boolean> {
        for (let i = 0; i < this.names.size(); i++) {
            if (this.names.get(i) === name) {
                outSource[0] = this.sources.get(i);
                return Promise.resolve(true);
            }
        }
        return Promise.resolve(false);
    }
}

function occurrences(text: string, fragment: string): number {
    let count = 0;
    let position: number = text.indexOf(fragment);
    while (position >= 0) {
        count++;
        position = text.indexOf(fragment, position + 1);
    }
    return count;
}

describe("GlslSourcePreprocessorTest", () => {
    it("given_repeatedInclude_when_preprocessing_then_fileIsInsertedOnceWithLineDirectives", async () => {
        // 1. Arrange
        const reader: MemorySourceReader = new MemorySourceReader();
        reader.put(
            "main.glsl",
            '#version 410 core\n#include "common/a.glsl"\n#include "common/a.glsl"\nvoid main() {}\n',
        );
        reader.put("common/a.glsl", "float a() { return 1.0; }\n");
        const preprocessor: GlslSourcePreprocessor = new GlslSourcePreprocessor(reader);
        const composition: GlslProgramComposition = new GlslProgramComposition("main.glsl", "main.glsl");
        const problem: string[] = [""];
        const sourceNames: ArrayList<string> = new ArrayList<string>();

        // Action
        const source: string = await preprocessor.preprocess("main.glsl", composition, problem, sourceNames);

        // Assert
        expectTrue(problem[0]!.length === 0, problem[0]);
        expectTrue(source.startsWith("#version 410 core\n#line 1 1\nfloat a() { return 1.0; }\n#line 3 0\n"));
        expectEq(1, occurrences(source, "float a()"));
        expectTrue(source.endsWith("#line 4 0\nvoid main() {}\n"));
        expectEq(2, sourceNames.size());
        expectTrue(sourceNames.get(1) === "common/a.glsl");
    });

    it("given_slotWithTwoModules_when_preprocessing_then_functionAddsThemInBindingOrder", async () => {
        // 1. Arrange
        const reader: MemorySourceReader = new MemorySourceReader();
        reader.put(
            "main.glsl",
            "#version 410 core\n#slot light vec3 evaluateLight(vec3 p, in float k)\n" +
                "void main() { vec3 c = evaluateLight(vec3(0.0), 1.0); }\n",
        );
        reader.put("light/red.glsl", "vec3 evaluateLight_red(vec3 p, in float k) { return vec3(k, 0.0, 0.0); }\n");
        reader.put("light/blue.glsl", "vec3 evaluateLight_blue(vec3 p, in float k) { return vec3(0.0, 0.0, k); }\n");
        const preprocessor: GlslSourcePreprocessor = new GlslSourcePreprocessor(reader);
        const composition: GlslProgramComposition = new GlslProgramComposition("main.glsl", "main.glsl");
        composition.addModule("light", "blue");
        composition.addModule("light", "red");
        const problem: string[] = [""];

        // Action
        const source: string = await preprocessor.preprocess("main.glsl", composition, problem, null);

        // Assert
        expectTrue(problem[0]!.length === 0, problem[0]);
        expectLt(source.indexOf("evaluateLight_blue(vec3 p"), source.indexOf("evaluateLight_red(vec3 p"));
        expectGe(
            source.indexOf(
                "vec3 evaluateLight(vec3 p, in float k)\n{\n    vec3 sum = vec3(0.0);\n" +
                    "    sum += evaluateLight_blue(p, k);\n    sum += evaluateLight_red(p, k);\n    return sum;\n}\n",
            ),
            0,
        );
        expectTrue(composition.getKey() === "main.glsl|main.glsl|light=blue|light=red");
    });

    it("given_invalidSources_when_preprocessing_then_problemIsReported", async () => {
        // 1. Arrange
        const reader: MemorySourceReader = new MemorySourceReader();
        reader.put("unbound.glsl", "#version 410 core\n#slot light vec3 evaluateLight()\n");
        reader.put("cycle.glsl", '#version 410 core\n#include "b.glsl"\n');
        reader.put("b.glsl", '#include "c.glsl"\n');
        reader.put("c.glsl", '#include "b.glsl"\n');
        reader.put("missing.glsl", '#version 410 core\n#include "nowhere.glsl"\n');
        reader.put("version.glsl", '#version 410 core\n#include "versioned.glsl"\n');
        reader.put("versioned.glsl", "#version 410 core\n");
        reader.put("malformed.glsl", "#version 410 core\n#slot light\n");
        const preprocessor: GlslSourcePreprocessor = new GlslSourcePreprocessor(reader);
        const composition: GlslProgramComposition = new GlslProgramComposition("a", "b");
        const problems: string[][] = [[""], [""], [""], [""], [""], [""]];

        // Action
        const unbound: string = await preprocessor.preprocess("unbound.glsl", composition, problems[0]!, null);
        await preprocessor.preprocess("cycle.glsl", composition, problems[1]!, null);
        await preprocessor.preprocess("missing.glsl", composition, problems[2]!, null);
        await preprocessor.preprocess("version.glsl", composition, problems[3]!, null);
        await preprocessor.preprocess("malformed.glsl", composition, problems[4]!, null);
        await preprocessor.preprocess("absent.glsl", composition, problems[5]!, null);

        // Assert
        expectTrue(unbound.length === 0);
        expectTrue(problems[0]![0] === "Slot light of unbound.glsl:2 has no module bound", problems[0]![0]);
        expectTrue(problems[1]![0] === "Inclusion cycle: cycle.glsl -> b.glsl -> c.glsl -> b.glsl", problems[1]![0]);
        expectTrue(problems[2]![0] === "Shader not found: nowhere.glsl, included from missing.glsl:2", problems[2]![0]);
        expectTrue(problems[3]![0] === "An included shader has no #version: versioned.glsl:1", problems[3]![0]);
        expectTrue(problems[4]![0]!.startsWith("Malformed #slot in malformed.glsl:2"), problems[4]![0]);
        expectTrue(problems[5]![0] === "Shader not found: absent.glsl", problems[5]![0]);
    });

    it("given_sharedLitShaders_when_composingEachIndirectScheme_then_everyShaderComposes", async () => {
        // 1. Arrange
        const reader: GlslFolderSourceReader = new GlslFolderSourceReader(VITRAL_REPOSITORY_ROOT + "/etc/glslShaders");
        const preprocessor: GlslSourcePreprocessor = new GlslSourcePreprocessor(reader);
        const shaders: readonly string[] = [
            "flatPixelShader.glsl",
            "flatTexturedPixelShader.glsl",
            "gouraudTextureVertexShader.glsl",
            "phongTexturePixelShader.glsl",
            "phongTextureBumpPixelShader.glsl",
            "cookTexturePixelShader.glsl",
            "cookTextureBumpPixelShader.glsl",
        ];
        const modules: readonly string[] = ["constantAmbient", "noIndirectIllumination"];

        for (let m = 0; m < 2; m++) {
            const composition: GlslProgramComposition = new GlslProgramComposition("v", "f");
            composition.addModule("indirectIllumination", modules[m]!);
            for (let s = 0; s < shaders.length; s++) {
                const problem: string[] = [""];

                // Action
                const source: string = await preprocessor.preprocess(shaders[s]!, composition, problem, null);

                // Assert
                expectTrue(problem[0]!.length === 0, shaders[s] + ": " + problem[0]);
                // The definition of the module and its call in the function of the slot
                expectEq(2, occurrences(source, "evaluateIndirectIllumination_"), shaders[s]);
                expectEq(0, occurrences(source, "#include"), shaders[s]);
                expectEq(0, occurrences(source, "#slot"), shaders[s]);
            }
        }
    });
});
