#include <stdio.h>
#include <string.h>
#ifdef __TURBOC__
#include <dir.h>
#else
#include <unistd.h>
#endif

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FileLocator.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"

// Files found by their name or in the folders of the search paths. The files
// are made in the folder of the temporary files, with 8.3 names.

static void
createFile(const String &name)
{
    FILE *fd = fopen(name.c_str(), "w");
    if ( fd != NULL ) {
        fputs("x", fd);
        fclose(fd);
    }
}

// True when the located file, which is deleted, has the path
static BOOLEAN
takenPathEquals(File *file, const String &path)
{
    if ( file == NULL ) {
        return FALSE;
    }
    const BOOLEAN equal = file->getPath().equals(path) ? TRUE : FALSE;
    delete file;
    return equal;
}

TEST(FileLocatorTest, given_searchPaths_when_locatingAFile_then_givesItInTheFirstFolderThatHasIt)
{
    // 1. Arrange
    const String temporary = vitralTestTempDir() + "flsearch";
    const String empty = temporary + "/empty";
    const String first = temporary + "/first";
    const String second = temporary + "/second";
    ASSERT_TRUE(FilePersistenceElement::checkDirectory(empty.c_str()));
    ASSERT_TRUE(FilePersistenceElement::checkDirectory(first.c_str()));
    ASSERT_TRUE(FilePersistenceElement::checkDirectory(second.c_str()));
    createFile(first + "/mfile.txt");
    createFile(second + "/mfile.txt");
    FileLocator locator;
    locator.addSearchPath(empty.c_str());
    locator.addSearchPath(first.c_str());
    locator.addSearchPath(second.c_str());

    // Action
    File *located = locator.locate("mfile.txt");
    File *missing = locator.locate("nofile.txt");
    const BOOLEAN locatedInFirst = takenPathEquals(located, first + "/mfile.txt");
    remove((first + "/mfile.txt").c_str());
    remove((second + "/mfile.txt").c_str());
    rmdir(empty.c_str());
    rmdir(first.c_str());
    rmdir(second.c_str());
    rmdir(temporary.c_str());

    // Assert
    EXPECT_EQ(3, locator.getSearchPaths().size());
    EXPECT_TRUE(locatedInFirst);
    EXPECT_TRUE(missing == NULL);
}

TEST(FileLocatorTest, given_readableName_when_locating_then_givesItWithoutSearching)
{
    // 1. Arrange
    const String temporary = vitralTestTempDir() + "flread";
    const String searched = temporary + "/folder";
    const String file = temporary + "/mfile.txt";
    ASSERT_TRUE(FilePersistenceElement::checkDirectory(searched.c_str()));
    createFile(file);
    createFile(searched + "/mfile.txt");
    FileLocator locator;
    locator.addSearchPath(searched.c_str());

    // Action
    const BOOLEAN locatedByName = takenPathEquals(locator.locate(file.c_str()), file);
    remove(file.c_str());
    remove((searched + "/mfile.txt").c_str());
    rmdir(searched.c_str());
    rmdir(temporary.c_str());

    // Assert
    EXPECT_TRUE(locatedByName);
}

TEST(FileLocatorTest, given_clearedSearchPaths_when_locatingAFileOfThem_then_givesNull)
{
    // 1. Arrange
    const String searched = vitralTestTempDir() + "flclear";
    ASSERT_TRUE(FilePersistenceElement::checkDirectory(searched.c_str()));
    createFile(searched + "/mfile.txt");
    FileLocator locator;
    locator.addSearchPath(searched.c_str());

    // Action
    locator.clearSearchPaths();
    File *located = locator.locate("mfile.txt");
    remove((searched + "/mfile.txt").c_str());
    rmdir(searched.c_str());

    // Assert
    EXPECT_EQ(0, locator.getSearchPaths().size());
    EXPECT_TRUE(located == NULL);
}

VITRAL_TEST_MAIN()
