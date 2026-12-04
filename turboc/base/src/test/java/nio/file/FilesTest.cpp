#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/File.h"
#include "java/io/FileOutputStream.h"
#include "java/lang/StringBuilder.h"
#include "java/lang/System.h"
#include "java/nio/file/Files.h"
#include "java/nio/file/Path.h"

// The expected values are the ones of the JDK 17 in Linux. Where Java throws
// IOException, Files reports the failure in its returned values.

// A new directory in /tmp, with the files that each test leaves in it
// deleted by the test
static String
newDirectory() {
    StringBuilder name;
    name.append("/tmp/vitralFiles").append(System::nanoTime());
    EXPECT_TRUE(File(name.toString()).mkdirs());
    return name.toString();
}

static void
touch(const String &name) {
    FileOutputStream os(name.c_str());
    EXPECT_TRUE(os.getFD().valid());
}

static BOOLEAN
deleteIfExists(const String &name) {
    String error;
    const BOOLEAN deleted = Files::deleteIfExists(File(name).toPath(), error);
    EXPECT_STREQ("", error.c_str());
    return deleted;
}

// The EXPECT_THROW(deleteIfExists(name), IOException) of the cpp version
static BOOLEAN
deleteFails(const String &name) {
    String error;
    const BOOLEAN deleted = Files::deleteIfExists(File(name).toPath(), error);
    return !deleted && !error.isEmpty();
}

TEST(FilesTest, pathNames)
{
    // 1. Arrange
    static const char *const names[][2] = {
        {"", ""}, {"/", "/"}, {"//", "/"}, {"a", "a"}, {"a/", "a"}, {"a//b", "a/b"},
        {"/a//b///", "/a/b"}, {"./a", "./a"}, {"a/../b", "a/../b"}
    };
    for ( int i = 0; i < ((int)(sizeof(names) / sizeof(names[0]))); i++ ) {
        // Action
        const String fromPath = Path::of(names[i][0]).toString();
        const String fromFile = File(names[i][0]).toPath().toString();

        // Assert
        EXPECT_STREQ(names[i][1], fromPath.c_str());
        EXPECT_STREQ(names[i][1], fromFile.c_str());
    }
}

TEST(FilesTest, deleteIfExists)
{
    // 1. Arrange
    const String dir = newDirectory();

    // Action
    const BOOLEAN deletedMissing = deleteIfExists(dir + "/none");

    // Assert
    EXPECT_FALSE(deletedMissing);

    // Action
    touch(dir + "/f");
    const BOOLEAN deletedFile = deleteIfExists(dir + "/f");

    // Assert
    EXPECT_TRUE(deletedFile);
    EXPECT_FALSE(File(dir + "/f").exists());

    // Action
    const BOOLEAN deletedAgain = deleteIfExists(dir + "/f");

    // Assert
    EXPECT_FALSE(deletedAgain);

    // Action
    touch(dir + "/f");
    const BOOLEAN deletedWithSlash = deleteIfExists(dir + "/f/");

    // Assert
    EXPECT_TRUE(deletedWithSlash);

    // Action
    touch(dir + "/f");
    const BOOLEAN failedUnderFile = deleteFails(dir + "/f/x");
    const BOOLEAN failedFullDirectory = deleteFails(dir);
    const BOOLEAN failedEmptyName = deleteFails("");

    // Assert
    EXPECT_TRUE(failedUnderFile);
    EXPECT_TRUE(failedFullDirectory);
    EXPECT_TRUE(failedEmptyName);

    // Action
    const BOOLEAN deletedLastFile = deleteIfExists(dir + "/f");
    const BOOLEAN deletedDirectory = deleteIfExists(dir);

    // Assert
    EXPECT_TRUE(deletedLastFile);
    EXPECT_TRUE(deletedDirectory);
    EXPECT_FALSE(File(dir).exists());
}

TEST(FilesTest, renameTo)
{
    // 1. Arrange
    const String dir = newDirectory();
    const File f(dir + "/f");
    const File g(dir + "/g");

    // Action
    const BOOLEAN renamedMissing = f.renameTo(g);

    // Assert
    EXPECT_FALSE(renamedMissing);

    // Action
    touch(f.getPath());
    const BOOLEAN renamed = f.renameTo(g);

    // Assert
    EXPECT_TRUE(renamed);
    EXPECT_FALSE(f.exists());
    EXPECT_TRUE(g.exists());

    // Action
    touch(f.getPath());
    const BOOLEAN renamedOverExisting = g.renameTo(f);

    // Assert
    EXPECT_TRUE(renamedOverExisting);
    EXPECT_FALSE(g.exists());

    // Action
    const BOOLEAN ontoItself = f.renameTo(f);
    const BOOLEAN withTrailingSlash = File(dir + "/f/").renameTo(g);
    const BOOLEAN ontoDirectory = g.renameTo(File(dir));
    const BOOLEAN ontoEmptyName = g.renameTo(File(""));
    const BOOLEAN fromEmptyName = File("").renameTo(f);
    const BOOLEAN intoMissingDirectory = g.renameTo(File(dir + "/none/g"));

    // Assert
    EXPECT_TRUE(ontoItself);
    EXPECT_TRUE(withTrailingSlash);
    EXPECT_FALSE(ontoDirectory);
    EXPECT_FALSE(ontoEmptyName);
    EXPECT_FALSE(fromEmptyName);
    EXPECT_FALSE(intoMissingDirectory);

    // Action
    const BOOLEAN deletedFile = deleteIfExists(g.getPath());
    const BOOLEAN deletedDirectory = deleteIfExists(dir);

    // Assert
    EXPECT_TRUE(deletedFile);
    EXPECT_TRUE(deletedDirectory);
}

TEST(FilesTest, readString)
{
    // 1. Arrange
    const String dir = newDirectory();
    const String name = dir + "/f";
    String text;

    // Action
    const BOOLEAN readMissing = Files::readString(Path::of(name), text);
    const BOOLEAN readDirectory = Files::readString(Path::of(dir), text);
    const BOOLEAN readEmptyName = Files::readString(Path::of(""), text);

    // Assert
    EXPECT_FALSE(readMissing);
    EXPECT_FALSE(readDirectory);
    EXPECT_FALSE(readEmptyName);

    // Action
    touch(name);
    const BOOLEAN readEmptyFile = Files::readString(Path::of(name), text);

    // Assert
    EXPECT_TRUE(readEmptyFile);
    EXPECT_STREQ("", text.c_str());

    // Action
    {
        FileOutputStream os(name.c_str());
        for ( int i = 0; i < 5000; i++ ) {
            os.write('a' + i % 26);
        }
        os.close();
    }
    const BOOLEAN readLongFile = Files::readString(Path::of(name), text);

    // Assert
    EXPECT_TRUE(readLongFile);
    EXPECT_EQ(5000, text.length());
    EXPECT_EQ('a' + 4999 % 26, text.charAt(4999));

    // Action
    const BOOLEAN deletedFile = deleteIfExists(name);
    const BOOLEAN deletedDirectory = deleteIfExists(dir);

    // Assert
    EXPECT_TRUE(deletedFile);
    EXPECT_TRUE(deletedDirectory);
}

VITRAL_TEST_MAIN()
