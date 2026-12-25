#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/glsl/GlslFolderSourceReader.h"
#include "vsdk/toolkit/render/glsl/GlslProgramComposition.h"
#include "vsdk/toolkit/render/glsl/GlslSourcePreprocessor.h"
#include "vsdk/toolkit/render/glsl/GlslSourceReader.h"

namespace {

/** Shader files kept in memory */
class MemorySourceReader : public GlslSourceReader {
  private:
    java::ArrayList<java::String> names;
    java::ArrayList<java::String> sources;

  public:
    void put(const char* name, const char* source)
    {
        names.add(name);
        sources.add(source);
    }

    bool read(const java::String& name, java::String* outSource) const override
    {
        for ( long int i = 0; i < names.size(); i++ ) {
            if ( names.get(i).equals(name) ) {
                *outSource = sources.get(i);
                return true;
            }
        }
        return false;
    }
};

int occurrences(const java::String& text, const char* fragment)
{
    int count = 0;
    int position = text.indexOf(java::String(fragment));
    while ( position >= 0 ) {
        count++;
        position = text.indexOf(java::String(fragment), position + 1);
    }
    return count;
}

}

TEST(GlslSourcePreprocessorTest, given_repeatedInclude_when_preprocessing_then_fileIsInsertedOnceWithLineDirectives) {
    // 1. Arrange
    MemorySourceReader reader;
    reader.put("main.glsl", "#version 410 core\n#include \"common/a.glsl\"\n#include \"common/a.glsl\"\nvoid main() {}\n");
    reader.put("common/a.glsl", "float a() { return 1.0; }\n");
    GlslSourcePreprocessor preprocessor(reader);
    GlslProgramComposition composition("main.glsl", "main.glsl");
    java::String problem;
    java::ArrayList<java::String> sourceNames;

    // Action
    java::String source = preprocessor.preprocess("main.glsl", composition, &problem, &sourceNames);

    // Assert
    EXPECT_TRUE(problem.isEmpty()) << problem.c_str();
    EXPECT_TRUE(source.startsWith("#version 410 core\n#line 1 1\nfloat a() { return 1.0; }\n#line 3 0\n"));
    EXPECT_EQ(1, occurrences(source, "float a()"));
    EXPECT_TRUE(source.endsWith("#line 4 0\nvoid main() {}\n"));
    ASSERT_EQ(2, sourceNames.size());
    EXPECT_TRUE(sourceNames.get(1).equals("common/a.glsl"));
}

TEST(GlslSourcePreprocessorTest, given_slotWithTwoModules_when_preprocessing_then_functionAddsThemInBindingOrder) {
    // 1. Arrange
    MemorySourceReader reader;
    reader.put("main.glsl", "#version 410 core\n#slot light vec3 evaluateLight(vec3 p, in float k)\n"
        "void main() { vec3 c = evaluateLight(vec3(0.0), 1.0); }\n");
    reader.put("light/red.glsl", "vec3 evaluateLight_red(vec3 p, in float k) { return vec3(k, 0.0, 0.0); }\n");
    reader.put("light/blue.glsl", "vec3 evaluateLight_blue(vec3 p, in float k) { return vec3(0.0, 0.0, k); }\n");
    GlslSourcePreprocessor preprocessor(reader);
    GlslProgramComposition composition("main.glsl", "main.glsl");
    composition.addModule("light", "blue");
    composition.addModule("light", "red");
    java::String problem;

    // Action
    java::String source = preprocessor.preprocess("main.glsl", composition, &problem, 0);

    // Assert
    EXPECT_TRUE(problem.isEmpty()) << problem.c_str();
    EXPECT_LT(source.indexOf(java::String("evaluateLight_blue(vec3 p")),
        source.indexOf(java::String("evaluateLight_red(vec3 p")));
    EXPECT_GE(source.indexOf(java::String(
        "vec3 evaluateLight(vec3 p, in float k)\n{\n    vec3 sum = vec3(0.0);\n"
        "    sum += evaluateLight_blue(p, k);\n    sum += evaluateLight_red(p, k);\n    return sum;\n}\n")), 0);
    EXPECT_TRUE(composition.getKey().equals("main.glsl|main.glsl|light=blue|light=red"));
}

TEST(GlslSourcePreprocessorTest, given_invalidSources_when_preprocessing_then_problemIsReported) {
    // 1. Arrange
    MemorySourceReader reader;
    reader.put("unbound.glsl", "#version 410 core\n#slot light vec3 evaluateLight()\n");
    reader.put("cycle.glsl", "#version 410 core\n#include \"b.glsl\"\n");
    reader.put("b.glsl", "#include \"c.glsl\"\n");
    reader.put("c.glsl", "#include \"b.glsl\"\n");
    reader.put("missing.glsl", "#version 410 core\n#include \"nowhere.glsl\"\n");
    reader.put("version.glsl", "#version 410 core\n#include \"versioned.glsl\"\n");
    reader.put("versioned.glsl", "#version 410 core\n");
    reader.put("malformed.glsl", "#version 410 core\n#slot light\n");
    GlslSourcePreprocessor preprocessor(reader);
    GlslProgramComposition composition("a", "b");
    java::String problems[6];

    // Action
    java::String unbound = preprocessor.preprocess("unbound.glsl", composition, &problems[0], 0);
    preprocessor.preprocess("cycle.glsl", composition, &problems[1], 0);
    preprocessor.preprocess("missing.glsl", composition, &problems[2], 0);
    preprocessor.preprocess("version.glsl", composition, &problems[3], 0);
    preprocessor.preprocess("malformed.glsl", composition, &problems[4], 0);
    preprocessor.preprocess("absent.glsl", composition, &problems[5], 0);

    // Assert
    EXPECT_TRUE(unbound.isEmpty());
    EXPECT_TRUE(problems[0].equals("Slot light of unbound.glsl:2 has no module bound")) << problems[0].c_str();
    EXPECT_TRUE(problems[1].equals("Inclusion cycle: cycle.glsl -> b.glsl -> c.glsl -> b.glsl"))
        << problems[1].c_str();
    EXPECT_TRUE(problems[2].equals("Shader not found: nowhere.glsl, included from missing.glsl:2"))
        << problems[2].c_str();
    EXPECT_TRUE(problems[3].equals("An included shader has no #version: versioned.glsl:1")) << problems[3].c_str();
    EXPECT_TRUE(problems[4].startsWith("Malformed #slot in malformed.glsl:2")) << problems[4].c_str();
    EXPECT_TRUE(problems[5].equals("Shader not found: absent.glsl")) << problems[5].c_str();
}

TEST(GlslSourcePreprocessorTest, given_sharedLitShaders_when_composingEachIndirectScheme_then_everyShaderComposes) {
    // 1. Arrange
    GlslFolderSourceReader reader(VITRAL_REPOSITORY_ROOT "/etc/glslShaders");
    GlslSourcePreprocessor preprocessor(reader);
    const char* shaders[] = {
        "flatPixelShader.glsl", "flatTexturedPixelShader.glsl", "gouraudTextureVertexShader.glsl",
        "phongTexturePixelShader.glsl", "phongTextureBumpPixelShader.glsl", "cookTexturePixelShader.glsl",
        "cookTextureBumpPixelShader.glsl"
    };
    const char* modules[] = {"constantAmbient", "noIndirectIllumination"};

    for ( int m = 0; m < 2; m++ ) {
        GlslProgramComposition composition("v", "f");
        composition.addModule("indirectIllumination", modules[m]);
        for ( size_t s = 0; s < sizeof(shaders) / sizeof(shaders[0]); s++ ) {
            java::String problem;

            // Action
            java::String source = preprocessor.preprocess(shaders[s], composition, &problem, 0);

            // Assert
            EXPECT_TRUE(problem.isEmpty()) << shaders[s] << ": " << problem.c_str();
            // The definition of the module and its call in the function of the slot
            EXPECT_EQ(2, occurrences(source, "evaluateIndirectIllumination_")) << shaders[s];
            EXPECT_EQ(0, occurrences(source, "#include")) << shaders[s];
            EXPECT_EQ(0, occurrences(source, "#slot")) << shaders[s];
        }
    }
}

TEST(GlslSourcePreprocessorTest, given_invalidDirectivesInModules_when_preprocessing_then_problemIsReported) {
    // 1. Arrange
    MemorySourceReader reader;
    reader.put("include.glsl", "#version 410 core\n#include common.glsl\n");
    reader.put("twice.glsl", "#version 410 core\n#slot light vec3 lightA()\n#slot light vec3 lightB()\n");
    reader.put("light/red.glsl", "vec3 lightA_red() { return vec3(1.0); }\n");
    reader.put("absentModule.glsl", "#version 410 core\n#slot fog vec3 fog()\n");
    GlslSourcePreprocessor preprocessor(reader);
    GlslProgramComposition composition("a", "b");
    composition.addModule("light", "red");
    composition.addModule("fog", "dense");
    java::String problems[3];

    // Action
    preprocessor.preprocess("include.glsl", composition, &problems[0], 0);
    preprocessor.preprocess("twice.glsl", composition, &problems[1], 0);
    preprocessor.preprocess("absentModule.glsl", composition, &problems[2], 0);

    // Assert
    EXPECT_STREQ("Malformed #include in include.glsl:2", problems[0].c_str());
    EXPECT_STREQ("Slot light declared twice, again in twice.glsl:3", problems[1].c_str());
    EXPECT_STREQ("Shader not found: fog/dense.glsl, included from absentModule.glsl:2", problems[2].c_str());
}

TEST(GlslSourcePreprocessorTest, given_windowsLinesWithoutTheLastEnd_when_preprocessing_then_linesEndAsInUnix) {
    // 1. Arrange
    MemorySourceReader reader;
    reader.put("main.glsl", "#version 410 core\r\n#include \"a.glsl\"\r\nvoid main() {}");
    reader.put("a.glsl", "float a;\r\n");
    GlslSourcePreprocessor preprocessor(reader);
    GlslProgramComposition composition("a", "b");
    java::String problem;

    // Action
    java::String source = preprocessor.preprocess("main.glsl", composition, &problem, 0);

    // Assert
    EXPECT_TRUE(problem.isEmpty()) << problem.c_str();
    EXPECT_STREQ("#version 410 core\n#line 1 1\nfloat a;\n#line 3 0\nvoid main() {}\n", source.c_str());
}
