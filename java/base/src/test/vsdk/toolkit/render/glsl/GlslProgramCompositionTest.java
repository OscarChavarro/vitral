package vsdk.toolkit.render.glsl;

import java.nio.file.Files;
import java.nio.file.Path;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the description of a GLSL program, and the reader of its files.
*/
class GlslProgramCompositionTest
{
    @Test
    void given_boundModules_when_reading_then_theyKeepTheirOrderAndGiveTheKey()
    {
        // 1. Arrange
        GlslProgramComposition composition = new GlslProgramComposition("v.glsl", "f.glsl");

        // Action
        composition.addModule("light", "red");
        composition.addModule("fog", "dense");
        composition.addModule("light", "blue");

        // Assert
        assertThat(composition.getVertexShaderFile()).isEqualTo("v.glsl");
        assertThat(composition.getFragmentShaderFile()).isEqualTo("f.glsl");
        assertThat(composition.getBindingCount()).isEqualTo(3);
        assertThat(composition.getBindingSlot(1)).isEqualTo("fog");
        assertThat(composition.getBindingModule(1)).isEqualTo("dense");
        assertThat(composition.hasSlot("light")).isTrue();
        assertThat(composition.hasSlot("shadow")).isFalse();
        assertThat(composition.getModules("light")).containsExactly("red", "blue");
        assertThat(composition.getModules("shadow")).isEmpty();
        assertThat(composition.getKey()).isEqualTo("v.glsl|f.glsl|light=red|fog=dense|light=blue");
    }

    @Test
    void given_aFolder_when_readingItsFiles_then_theFinalSeparatorIsOptional(@TempDir Path folder) throws Exception
    {
        // 1. Arrange
        Files.writeString(folder.resolve("a.glsl"), "float a;\n");
        GlslFolderSourceReader plain = new GlslFolderSourceReader(folder.toString());
        GlslFolderSourceReader withSeparator = new GlslFolderSourceReader(folder + "/");
        String[][] sources = new String[3][1];

        // Action
        boolean readPlain = plain.read("a.glsl", sources[0]);
        boolean readWithSeparator = withSeparator.read("a.glsl", sources[1]);
        boolean readAbsent = plain.read("absent.glsl", sources[2]);

        // Assert
        assertThat(readPlain).isTrue();
        assertThat(sources[0][0]).isEqualTo("float a;\n");
        assertThat(readWithSeparator).isTrue();
        assertThat(sources[1][0]).isEqualTo("float a;\n");
        assertThat(readAbsent).isFalse();
    }

    @Test
    void given_theUsualFolders_when_aShaderDoesNotExist_then_isNotRead()
    {
        // 1. Arrange
        GlslFolderSourceReader reader = new GlslFolderSourceReader();
        String[] source = {"unchanged"};

        // Action
        boolean read = reader.read("thisShaderDoesNotExist.glsl", source);

        // Assert
        assertThat(read).isFalse();
        assertThat(source[0]).isEqualTo("unchanged");
    }
}
