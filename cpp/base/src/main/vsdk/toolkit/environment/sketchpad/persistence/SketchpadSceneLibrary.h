#ifndef __SKETCHPAD_SCENE_LIBRARY__
#define __SKETCHPAD_SCENE_LIBRARY__

#include "jackson/databind/JsonNode.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"

/**
Scenes and demos stored by name in a folder, and perhaps others that come with
the program in a folder that is only read. A stored one hides that of the
program with the same name.

A scene is `{title, description, drawing, start, script}`, with the drawing as
`SketchpadPersistence` writes it. The script begins with the drawing `start`,
or with `drawing` if it is missing. A demo is `{title, description, scenes}`.
*/
class SketchpadSceneLibrary {
  public:
    enum Type { SCENE = 0, DEMO };

  private:
    java::String folder;
    java::String shippedFolder;

    static java::String toFileName(const java::String &folder, Type type, const java::String &name);
    static void addNames(const java::String &folder, Type type, java::ArrayList<java::String> &outNames);

  public:
    SketchpadSceneLibrary() {}
    /** @param inFolder and `inShippedFolder` empty for none */
    SketchpadSceneLibrary(const java::String &inFolder, const java::String &inShippedFolder);

    /** Letters, digits, `-` and `_`; 1 to 64: a name can not leave the folder */
    static bool isValidName(const java::String &name);

    /** @return in alphabetical order */
    java::ArrayList<java::String> list(Type type) const;
    bool exists(Type type, const java::String &name) const;
    /** @return true if it only comes with the program, and can not be deleted */
    bool isShipped(Type type, const java::String &name) const;
    SketchpadResult load(Type type, const java::String &name, jackson::databind::JsonNode &outTree) const;
    /** @param replacing false to fail if the name is used */
    SketchpadResult save(Type type, const java::String &name, const jackson::databind::JsonNode &tree,
        bool replacing) const;
    SketchpadResult remove(Type type, const java::String &name) const;
};

#endif
