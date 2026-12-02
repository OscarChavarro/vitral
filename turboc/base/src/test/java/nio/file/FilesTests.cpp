#include "vsdk/toolkit/common/VSDK.h"
#include "VitralTest.h"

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

TEST(FilesTests, pathNames)
{
    static const char *const names[][2] = {
        {"", ""}, {"/", "/"}, {"//", "/"}, {"a", "a"}, {"a/", "a"}, {"a//b", "a/b"},
        {"/a//b///", "/a/b"}, {"./a", "./a"}, {"a/../b", "a/../b"}
    };
    for ( int i = 0; i < ((int)(sizeof(names) / sizeof(names[0]))); i++ ) {
        EXPECT_STREQ(names[i][1], Path::of(names[i][0]).toString().c_str());
        EXPECT_STREQ(names[i][1], File(names[i][0]).toPath().toString().c_str());
    }
}

TEST(FilesTests, deleteIfExists)
{
    const String dir = newDirectory();
    EXPECT_FALSE(deleteIfExists(dir + "/none"));
    touch(dir + "/f");
    EXPECT_TRUE(deleteIfExists(dir + "/f"));
    EXPECT_FALSE(File(dir + "/f").exists());
    EXPECT_FALSE(deleteIfExists(dir + "/f"));
    touch(dir + "/f");
    EXPECT_TRUE(deleteIfExists(dir + "/f/"));
    touch(dir + "/f");
    EXPECT_TRUE(deleteFails(dir + "/f/x"));
    EXPECT_TRUE(deleteFails(dir));
    EXPECT_TRUE(deleteFails(""));
    EXPECT_TRUE(deleteIfExists(dir + "/f"));
    EXPECT_TRUE(deleteIfExists(dir));
    EXPECT_FALSE(File(dir).exists());
}

TEST(FilesTests, renameTo)
{
    const String dir = newDirectory();
    const File f(dir + "/f");
    const File g(dir + "/g");
    EXPECT_FALSE(f.renameTo(g));
    touch(f.getPath());
    EXPECT_TRUE(f.renameTo(g));
    EXPECT_FALSE(f.exists());
    EXPECT_TRUE(g.exists());
    touch(f.getPath());
    EXPECT_TRUE(g.renameTo(f));
    EXPECT_FALSE(g.exists());
    EXPECT_TRUE(f.renameTo(f));
    EXPECT_TRUE(File(dir + "/f/").renameTo(g));
    EXPECT_FALSE(g.renameTo(File(dir)));
    EXPECT_FALSE(g.renameTo(File("")));
    EXPECT_FALSE(File("").renameTo(f));
    EXPECT_FALSE(g.renameTo(File(dir + "/none/g")));
    EXPECT_TRUE(deleteIfExists(g.getPath()));
    EXPECT_TRUE(deleteIfExists(dir));
}

TEST(FilesTests, readString)
{
    const String dir = newDirectory();
    const String name = dir + "/f";
    String text;
    EXPECT_FALSE(Files::readString(Path::of(name), text));
    EXPECT_FALSE(Files::readString(Path::of(dir), text));
    EXPECT_FALSE(Files::readString(Path::of(""), text));
    touch(name);
    EXPECT_TRUE(Files::readString(Path::of(name), text));
    EXPECT_STREQ("", text.c_str());
    {
        FileOutputStream os(name.c_str());
        for ( int i = 0; i < 5000; i++ ) {
            os.write('a' + i % 26);
        }
        os.close();
    }
    EXPECT_TRUE(Files::readString(Path::of(name), text));
    EXPECT_EQ(5000, text.length());
    EXPECT_EQ('a' + 4999 % 26, text.charAt(4999));
    EXPECT_TRUE(deleteIfExists(name));
    EXPECT_TRUE(deleteIfExists(dir));
}

VITRAL_TEST_MAIN()
