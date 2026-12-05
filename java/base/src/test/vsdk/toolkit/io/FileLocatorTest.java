package vsdk.toolkit.io;

import java.io.File;
import java.nio.file.Files;
import java.nio.file.Path;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import static org.assertj.core.api.Assertions.assertThat;

/**
Files found by their name or in the folders of the search paths.
*/
class FileLocatorTest
{
    @Test
    void given_searchPaths_when_locatingAFile_then_givesItInTheFirstFolderThatHasIt(
        @TempDir Path temporary)
        throws Exception
    {
        // 1. Arrange
        Path empty = Files.createDirectory(temporary.resolve("empty"));
        Path first = Files.createDirectory(temporary.resolve("first"));
        Path second = Files.createDirectory(temporary.resolve("second"));
        Files.writeString(first.resolve("mfile.txt"), "x");
        Files.writeString(second.resolve("mfile.txt"), "x");
        FileLocator locator = new FileLocator();
        locator.addSearchPath(empty.toString());
        locator.addSearchPath(first.toString());
        locator.addSearchPath(second.toString());

        // Action
        File located = locator.locate("mfile.txt");
        File missing = locator.locate("nofile.txt");

        // Assert
        assertThat(locator.getSearchPaths()).hasSize(3);
        assertThat(located.getPath()).isEqualTo(first + File.separator + "mfile.txt");
        assertThat(missing).isNull();
    }

    @Test
    void given_readableName_when_locating_then_givesItWithoutSearching(
        @TempDir Path temporary)
        throws Exception
    {
        // 1. Arrange
        Path folder = Files.createDirectory(temporary.resolve("folder"));
        Path file = Files.writeString(temporary.resolve("mfile.txt"), "x");
        Files.writeString(folder.resolve("mfile.txt"), "x");
        FileLocator locator = new FileLocator();
        locator.addSearchPath(folder.toString());

        // Action
        File located = locator.locate(file.toString());

        // Assert
        assertThat(located.getPath()).isEqualTo(file.toString());
    }

    @Test
    void given_clearedSearchPaths_when_locatingAFileOfThem_then_givesNull(
        @TempDir Path temporary)
        throws Exception
    {
        // 1. Arrange
        Path folder = Files.createDirectory(temporary.resolve("folder"));
        Files.writeString(folder.resolve("mfile.txt"), "x");
        FileLocator locator = new FileLocator();
        locator.addSearchPath(folder.toString());

        // Action
        locator.clearSearchPaths();
        File located = locator.locate("mfile.txt");

        // Assert
        assertThat(locator.getSearchPaths()).isEmpty();
        assertThat(located).isNull();
    }
}
