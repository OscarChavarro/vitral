package vsdk.toolkit.common;

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.HashMap;
import java.util.Map;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.condition.DisabledOnOs;
import org.junit.jupiter.api.condition.OS;
import org.junit.jupiter.api.io.TempDir;

import static org.assertj.core.api.Assertions.assertThat;

/**
The libraries of the `pkgs` projects are optional, so the successful cases
load `prefs`, a small library that is part of every desktop JDK.
*/
class NativeLibraryLoaderTest
{
    private static final String MISSING = "vitralLibraryThatDoesNotExist";
    private static final String AVAILABLE = "prefs";

    private final Map<String, String> previousProperties = new HashMap<String, String>();

    @AfterEach
    void restoreSystemProperties()
    {
        previousProperties.forEach((name, value) -> {
            if ( value == null ) {
                System.clearProperty(name);
            }
            else {
                System.setProperty(name, value);
            }
        });
    }

    private void setProperty(String name, String value)
    {
        previousProperties.putIfAbsent(name, System.getProperty(name));
        System.setProperty(name, value);
    }

    private static File availableLibrary()
    {
        final String javaHome = System.getProperty("java.home");
        final String folder = OS.WINDOWS.isCurrentOs() ? "bin" : "lib";
        return new File(new File(javaHome, folder), System.mapLibraryName(AVAILABLE));
    }

    @Test
    void given_missingLibrary_when_load_then_nullIsReturnedWithTheReason()
    {
        // 1. Arrange
        final String[] diagnostic = new String[1];

        // Action
        final String path = NativeLibraryLoader.load(MISSING, "NoSuchPackage", diagnostic);

        // Assert
        assertThat(path).isNull();
        assertThat(diagnostic[0]).contains(MISSING);
    }

    @Test
    void given_noPlaceForTheDiagnostic_when_loadFails_then_nullIsReturnedWithoutThrowing()
    {
        // 1. Arrange
        final String[] emptyDiagnostic = new String[0];

        // Action
        final String withoutArray = NativeLibraryLoader.load(MISSING, "NoSuchPackage", null);
        final String withEmptyArray =
            NativeLibraryLoader.load(MISSING, "NoSuchPackage", emptyDiagnostic);

        // Assert
        assertThat(withoutArray).isNull();
        assertThat(withEmptyArray).isNull();
    }

    @Test
    @DisabledOnOs(value = OS.WINDOWS, disabledReason = "The corrupted field is not checked there")
    void given_explicitFileForOtherMachine_when_load_then_nullIsReturnedWithTheReason(
        @TempDir Path folder) throws IOException
    {
        // 1. Arrange
        // Bytes 18 and 19 of an ELF file are its machine type, and in a Mach-O
        // file they belong to the number of load commands.
        final byte[] contents = Files.readAllBytes(availableLibrary().toPath());
        contents[18] = (byte)0xFF;
        contents[19] = (byte)0xFF;
        final Path corrupted = folder.resolve("corrupted.so");
        Files.write(corrupted, contents);
        setProperty("vsdk.nativeLibrary." + MISSING, corrupted.toString());
        final String[] diagnostic = new String[1];

        // Action
        final String path = NativeLibraryLoader.load(MISSING, "NoSuchPackage", diagnostic);

        // Assert
        assertThat(path).isNull();
        assertThat(diagnostic[0]).isNotBlank();
    }

    @Test
    void given_explicitLibraryFile_when_load_then_itsPathIsReturned()
    {
        // 1. Arrange
        final File library = availableLibrary();
        setProperty("vsdk.nativeLibrary." + AVAILABLE, library.getPath());
        final String[] diagnostic = new String[1];

        // Action
        final String path = NativeLibraryLoader.load(AVAILABLE, "NoSuchPackage", diagnostic);

        // Assert
        assertThat(path).isEqualTo(library.getAbsolutePath());
        assertThat(diagnostic[0]).isNull();
    }

    @Test
    void given_libraryInALaterDirectoryOfTheLibraryPath_when_load_then_itsPathIsReturned(
        @TempDir Path emptyFolder)
    {
        // 1. Arrange
        final File library = availableLibrary();
        setProperty("vsdk.nativeLibrary." + AVAILABLE, "");
        setProperty("java.library.path",
            emptyFolder + File.pathSeparator + File.pathSeparator + library.getParent());

        // Action
        final String path = NativeLibraryLoader.load(AVAILABLE, "NoSuchPackage", null);

        // Assert
        assertThat(path).isEqualTo(library.getAbsolutePath());
    }

    @Test
    void given_libraryOnlyKnownByTheVirtualMachine_when_load_then_systemLoadLibraryFindsIt()
    {
        // 1. Arrange
        setProperty("java.library.path", "");

        // Action
        final String description = NativeLibraryLoader.load(AVAILABLE, "NoSuchPackage", null);

        // Assert
        assertThat(description)
            .startsWith(System.mapLibraryName(AVAILABLE))
            .contains("java.library.path");
    }

    @Test
    @DisabledOnOs(value = OS.WINDOWS, disabledReason = "Symbolic links need privileges")
    void given_libraryBuiltInTheSourceTree_when_loadFromASubfolder_then_itWinsOverTheLibraryPath(
        @TempDir Path folder) throws IOException
    {
        // 1. Arrange
        final File library = availableLibrary();
        final Path root = folder.toRealPath();
        final Path build = Files.createDirectories(root.resolve("pkgs/SamplePackage/build"));
        final Path built = Files.createSymbolicLink(
            build.resolve(library.getName()), library.toPath());
        final Path workingFolder = Files.createDirectories(root.resolve("java/testsuite"));
        setProperty("user.dir", workingFolder.toString());
        setProperty("java.library.path", library.getParent());

        // Action
        final String path = NativeLibraryLoader.load(AVAILABLE, "SamplePackage", null);

        // Assert
        assertThat(path).isEqualTo(built.toString());
    }
}
