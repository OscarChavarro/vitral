#include "java/io/File.h"
#include "java/io/IOException.h"
#include "java/nio/file/Files.h"
#include "java/nio/file/Path.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadSceneLibrary.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"

using jackson::databind::JsonNode;

static const char *const EXTENSIONS[] = {".scene.json", ".demo.json"};
static const char *const TYPES[] = {"scene", "demo"};
static const int MAXIMUM_NAME = 64;

SketchpadSceneLibrary::SketchpadSceneLibrary(const java::String &inFolder, const java::String &inShippedFolder)
    : folder(inFolder), shippedFolder(inShippedFolder)
{
}

bool
SketchpadSceneLibrary::isValidName(const java::String &name)
{
    if ( name.length() < 1 || name.length() > MAXIMUM_NAME ) {
        return false;
    }
    for ( int i = 0; i < name.length(); i++ ) {
        const char c = name.charAt(i);
        if ( !(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') && !(c >= '0' && c <= '9') && c != '-' &&
            c != '_' ) {
            return false;
        }
    }
    return true;
}

java::String
SketchpadSceneLibrary::toFileName(const java::String &folder, Type type, const java::String &name)
{
    return folder + "/" + name + EXTENSIONS[type];
}

void
SketchpadSceneLibrary::addNames(const java::String &folder, Type type, java::ArrayList<java::String> &outNames)
{
    if ( folder.length() == 0 || !java::File(folder).isDirectory() ) {
        return;
    }
    const java::ArrayList<java::String> files = java::File(folder).list();
    const java::String extension(EXTENSIONS[type]);
    for ( long i = 0; i < files.size(); i++ ) {
        if ( !files.get(i).endsWith(extension) ) {
            continue;
        }
        const java::String name = files.get(i).substring(0, files.get(i).length() - extension.length());
        if ( !isValidName(name) || outNames.contains(name) ) {
            continue;
        }
        long place = 0;
        while ( place < outNames.size() && outNames.get(place).compareTo(name) < 0 ) {
            place++;
        }
        outNames.add(place, name);
    }
}

java::ArrayList<java::String>
SketchpadSceneLibrary::list(Type type) const
{
    java::ArrayList<java::String> names;
    addNames(folder, type, names);
    addNames(shippedFolder, type, names);
    return names;
}

bool
SketchpadSceneLibrary::exists(Type type, const java::String &name) const
{
    return isValidName(name) && ((folder.length() > 0 && java::File(toFileName(folder, type, name)).isFile()) ||
        (shippedFolder.length() > 0 && java::File(toFileName(shippedFolder, type, name)).isFile()));
}

bool
SketchpadSceneLibrary::isShipped(Type type, const java::String &name) const
{
    return exists(type, name) && (folder.length() == 0 || !java::File(toFileName(folder, type, name)).isFile());
}

static SketchpadResult
wrongName(const java::String &name)
{
    return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
        java::String("a name has 1 to 64 letters, digits, '-' or '_': ") + name);
}

SketchpadResult
SketchpadSceneLibrary::load(Type type, const java::String &name, JsonNode &outTree) const
{
    if ( !isValidName(name) ) {
        return wrongName(name);
    }
    if ( !exists(type, name) ) {
        return SketchpadResult::failure(SketchpadResult::NOT_FOUND,
            java::String("there is no ") + TYPES[type] + " " + name);
    }
    return SketchpadPersistence::readTree(toFileName(isShipped(type, name) ? shippedFolder : folder, type, name),
        outTree);
}

SketchpadResult
SketchpadSceneLibrary::save(Type type, const java::String &name, const JsonNode &tree, bool replacing) const
{
    if ( !isValidName(name) ) {
        return wrongName(name);
    }
    if ( folder.length() == 0 ) {
        return SketchpadResult::failure(SketchpadResult::INPUT_OUTPUT,
            "the program was started without a folder for scenes (--scenes)");
    }
    if ( !replacing && exists(type, name) ) {
        return SketchpadResult::failure(SketchpadResult::ALREADY_EXISTS,
            java::String("there is already a ") + TYPES[type] + " " + name + "; use replace");
    }
    java::File(folder).mkdirs();
    return SketchpadPersistence::writeFile(toFileName(folder, type, name), JsonWriter::toString(tree) + "\n");
}

SketchpadResult
SketchpadSceneLibrary::remove(Type type, const java::String &name) const
{
    if ( !isValidName(name) ) {
        return wrongName(name);
    }
    if ( !exists(type, name) ) {
        return SketchpadResult::failure(SketchpadResult::NOT_FOUND,
            java::String("there is no ") + TYPES[type] + " " + name);
    }
    if ( isShipped(type, name) ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
            java::String("it comes with the program and can not be deleted: ") + name);
    }
    try {
        java::Files::deleteIfExists(java::Path::of(toFileName(folder, type, name)));
    } catch ( const java::IOException &exception ) {
        return SketchpadResult::failure(SketchpadResult::INPUT_OUTPUT, java::String("can not delete ") + name);
    }
    return SketchpadResult::success();
}
