package vsdk.toolkit.render.glsl;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/render/glsl/GlslSourcePreprocessorTest.cpp`;
each test method has the name of its cpp test.
*/
class GlslSourcePreprocessorTest
{
    /** Shader files kept in memory */
    private static final class MemorySourceReader implements GlslSourceReader {
        private final ArrayList<String> names = new ArrayList<>();
        private final ArrayList<String> sources = new ArrayList<>();

        void put(String name, String source)
        {
            names.add(name);
            sources.add(source);
        }

        @Override
        public boolean read(String name, String[] outSource)
        {
            for ( int i = 0; i < names.size(); i++ ) {
                if ( names.get(i).equals(name) ) {
                    outSource[0] = sources.get(i);
                    return true;
                }
            }
            return false;
        }
    }

    private static int occurrences(String text, String fragment)
    {
        int count = 0;
        int position = text.indexOf(fragment);
        while ( position >= 0 ) {
            count++;
            position = text.indexOf(fragment, position + 1);
        }
        return count;
    }

    @Test
    void given_repeatedInclude_when_preprocessing_then_fileIsInsertedOnceWithLineDirectives()
    {
        // 1. Arrange
        MemorySourceReader reader = new MemorySourceReader();
        reader.put("main.glsl", "#version 410 core\n#include \"common/a.glsl\"\n#include \"common/a.glsl\"\n"
            + "void main() {}\n");
        reader.put("common/a.glsl", "float a() { return 1.0; }\n");
        GlslSourcePreprocessor preprocessor = new GlslSourcePreprocessor(reader);
        GlslProgramComposition composition = new GlslProgramComposition("main.glsl", "main.glsl");
        String[] problem = {null};
        ArrayList<String> sourceNames = new ArrayList<>();

        // Action
        String source = preprocessor.preprocess("main.glsl", composition, problem, sourceNames);

        // Assert
        expectTrue(problem[0].isEmpty(), problem[0]);
        expectTrue(source.startsWith("#version 410 core\n#line 1 1\nfloat a() { return 1.0; }\n#line 3 0\n"));
        expectEq(1, occurrences(source, "float a()"));
        expectTrue(source.endsWith("#line 4 0\nvoid main() {}\n"));
        expectEq(2, sourceNames.size());
        expectTrue(sourceNames.get(1).equals("common/a.glsl"));
    }

    @Test
    void given_slotWithTwoModules_when_preprocessing_then_functionAddsThemInBindingOrder()
    {
        // 1. Arrange
        MemorySourceReader reader = new MemorySourceReader();
        reader.put("main.glsl", "#version 410 core\n#slot light vec3 evaluateLight(vec3 p, in float k)\n"
            + "void main() { vec3 c = evaluateLight(vec3(0.0), 1.0); }\n");
        reader.put("light/red.glsl", "vec3 evaluateLight_red(vec3 p, in float k) { return vec3(k, 0.0, 0.0); }\n");
        reader.put("light/blue.glsl", "vec3 evaluateLight_blue(vec3 p, in float k) { return vec3(0.0, 0.0, k); }\n");
        GlslSourcePreprocessor preprocessor = new GlslSourcePreprocessor(reader);
        GlslProgramComposition composition = new GlslProgramComposition("main.glsl", "main.glsl");
        composition.addModule("light", "blue");
        composition.addModule("light", "red");
        String[] problem = {null};

        // Action
        String source = preprocessor.preprocess("main.glsl", composition, problem, null);

        // Assert
        expectTrue(problem[0].isEmpty(), problem[0]);
        expectLt(source.indexOf("evaluateLight_blue(vec3 p"), source.indexOf("evaluateLight_red(vec3 p"));
        expectGe(source.indexOf(
            "vec3 evaluateLight(vec3 p, in float k)\n{\n    vec3 sum = vec3(0.0);\n"
            + "    sum += evaluateLight_blue(p, k);\n    sum += evaluateLight_red(p, k);\n    return sum;\n}\n"), 0);
        expectTrue(composition.getKey().equals("main.glsl|main.glsl|light=blue|light=red"));
    }

    @Test
    void given_invalidSources_when_preprocessing_then_problemIsReported()
    {
        // 1. Arrange
        MemorySourceReader reader = new MemorySourceReader();
        reader.put("unbound.glsl", "#version 410 core\n#slot light vec3 evaluateLight()\n");
        reader.put("cycle.glsl", "#version 410 core\n#include \"b.glsl\"\n");
        reader.put("b.glsl", "#include \"c.glsl\"\n");
        reader.put("c.glsl", "#include \"b.glsl\"\n");
        reader.put("missing.glsl", "#version 410 core\n#include \"nowhere.glsl\"\n");
        reader.put("version.glsl", "#version 410 core\n#include \"versioned.glsl\"\n");
        reader.put("versioned.glsl", "#version 410 core\n");
        reader.put("malformed.glsl", "#version 410 core\n#slot light\n");
        GlslSourcePreprocessor preprocessor = new GlslSourcePreprocessor(reader);
        GlslProgramComposition composition = new GlslProgramComposition("a", "b");
        String[][] problems = new String[6][1];

        // Action
        String unbound = preprocessor.preprocess("unbound.glsl", composition, problems[0], null);
        preprocessor.preprocess("cycle.glsl", composition, problems[1], null);
        preprocessor.preprocess("missing.glsl", composition, problems[2], null);
        preprocessor.preprocess("version.glsl", composition, problems[3], null);
        preprocessor.preprocess("malformed.glsl", composition, problems[4], null);
        preprocessor.preprocess("absent.glsl", composition, problems[5], null);

        // Assert
        expectTrue(unbound.isEmpty());
        expectTrue(problems[0][0].equals("Slot light of unbound.glsl:2 has no module bound"), problems[0][0]);
        expectTrue(problems[1][0].equals("Inclusion cycle: cycle.glsl -> b.glsl -> c.glsl -> b.glsl"),
            problems[1][0]);
        expectTrue(problems[2][0].equals("Shader not found: nowhere.glsl, included from missing.glsl:2"),
            problems[2][0]);
        expectTrue(problems[3][0].equals("An included shader has no #version: versioned.glsl:1"), problems[3][0]);
        expectTrue(problems[4][0].startsWith("Malformed #slot in malformed.glsl:2"), problems[4][0]);
        expectTrue(problems[5][0].equals("Shader not found: absent.glsl"), problems[5][0]);
    }

    @Test
    void given_sharedLitShaders_when_composingEachIndirectScheme_then_everyShaderComposes()
    {
        // 1. Arrange
        GlslFolderSourceReader reader = new GlslFolderSourceReader(vitralRepositoryRoot() + "/etc/glslShaders");
        GlslSourcePreprocessor preprocessor = new GlslSourcePreprocessor(reader);
        String[] shaders = {
            "flatPixelShader.glsl", "flatTexturedPixelShader.glsl", "gouraudTextureVertexShader.glsl",
            "phongTexturePixelShader.glsl", "phongTextureBumpPixelShader.glsl", "cookTexturePixelShader.glsl",
            "cookTextureBumpPixelShader.glsl"
        };
        String[] modules = {"constantAmbient", "noIndirectIllumination"};

        for ( int m = 0; m < 2; m++ ) {
            GlslProgramComposition composition = new GlslProgramComposition("v", "f");
            composition.addModule("indirectIllumination", modules[m]);
            for ( int s = 0; s < shaders.length; s++ ) {
                String[] problem = {null};

                // Action
                String source = preprocessor.preprocess(shaders[s], composition, problem, null);

                // Assert
                expectTrue(problem[0].isEmpty(), shaders[s] + ": " + problem[0]);
                // The definition of the module and its call in the function of the slot
                expectEq(2, occurrences(source, "evaluateIndirectIllumination_"), shaders[s]);
                expectEq(0, occurrences(source, "#include"), shaders[s]);
                expectEq(0, occurrences(source, "#slot"), shaders[s]);
            }
        }
    }

    @Test
    void given_invalidDirectivesInModules_when_preprocessing_then_problemIsReported()
    {
        // 1. Arrange
        MemorySourceReader reader = new MemorySourceReader();
        reader.put("include.glsl", "#version 410 core\n#include common.glsl\n");
        reader.put("twice.glsl", "#version 410 core\n#slot light vec3 lightA()\n#slot light vec3 lightB()\n");
        reader.put("light/red.glsl", "vec3 lightA_red() { return vec3(1.0); }\n");
        reader.put("absentModule.glsl", "#version 410 core\n#slot fog vec3 fog()\n");
        GlslSourcePreprocessor preprocessor = new GlslSourcePreprocessor(reader);
        GlslProgramComposition composition = new GlslProgramComposition("a", "b");
        composition.addModule("light", "red");
        composition.addModule("fog", "dense");
        String[][] problems = new String[3][1];

        // Action
        preprocessor.preprocess("include.glsl", composition, problems[0], null);
        preprocessor.preprocess("twice.glsl", composition, problems[1], null);
        preprocessor.preprocess("absentModule.glsl", composition, problems[2], null);

        // Assert
        expectEq("Malformed #include in include.glsl:2", problems[0][0]);
        expectEq("Slot light declared twice, again in twice.glsl:3", problems[1][0]);
        expectEq("Shader not found: fog/dense.glsl, included from absentModule.glsl:2", problems[2][0]);
    }

    @Test
    void given_windowsLinesWithoutTheLastEnd_when_preprocessing_then_linesEndAsInUnix()
    {
        // 1. Arrange
        MemorySourceReader reader = new MemorySourceReader();
        reader.put("main.glsl", "#version 410 core\r\n#include \"a.glsl\"\r\nvoid main() {}");
        reader.put("a.glsl", "float a;\r\n");
        GlslSourcePreprocessor preprocessor = new GlslSourcePreprocessor(reader);
        GlslProgramComposition composition = new GlslProgramComposition("a", "b");
        String[] problem = {null};

        // Action
        String source = preprocessor.preprocess("main.glsl", composition, problem, null);

        // Assert
        expectTrue(problem[0].isEmpty(), problem[0]);
        expectEq("#version 410 core\n#line 1 1\nfloat a;\n#line 3 0\nvoid main() {}\n", source);
    }
}
