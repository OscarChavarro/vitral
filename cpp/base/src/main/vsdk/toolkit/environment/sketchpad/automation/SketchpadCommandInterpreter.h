#ifndef __SKETCHPAD_COMMAND_INTERPRETER__
#define __SKETCHPAD_COMMAND_INTERPRETER__

#include "jackson/databind/JsonNode.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadCommand.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadPlace.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"

class SketchpadDocument;
class SketchpadModel;
class SketchpadSession;
class SketchpadWorkspace;

/**
Commands with a name and JSON arguments, for the scripts of the scenes and for
the agents. They use the same document and pen as the panel, so they can do
what the user can, in the same mode.
*/
class SketchpadCommandInterpreter {
  private:
    typedef jackson::databind::JsonNode JsonNode;

    /// BORROW: of the caller, valid while this object is; never deleted here.
    SketchpadSession *sessionRef;
    /// BORROW: of the caller, valid while this object is, or null in the script of a scene; never deleted here.
    SketchpadWorkspace *workspaceRef;

    SketchpadDocument &getDocument() const;
    const SketchpadModel &getModel() const;

    bool readPlace(const JsonNode &node, SketchpadPlace &outPlace, SketchpadResult &outProblem) const;
    SketchpadResult readPicture(const JsonNode &node, int &outPictureId) const;
    static bool readIds(const JsonNode &node, java::ArrayList<int> &outIds);

    void describeStatus(JsonNode &outData) const;
    void describePicture(int pictureId, JsonNode &outData) const;
    void describeReport(JsonNode &outData) const;
    void describeView(JsonNode &outData) const;
    void describeDemo(JsonNode &outData) const;
    static void describeTypes(JsonNode &outData);
    SketchpadResult capture(const JsonNode &arguments, JsonNode &outData) const;

    bool runQuery(const java::String &name, const JsonNode &arguments, JsonNode &outData, SketchpadResult &outResult);
    bool runDrawing(const java::String &name, const JsonNode &arguments, JsonNode &outData,
        SketchpadResult &outResult);
    bool runStructure(const java::String &name, const JsonNode &arguments, JsonNode &outData,
        SketchpadResult &outResult);
    bool runConstraints(const java::String &name, const JsonNode &arguments, JsonNode &outData,
        SketchpadResult &outResult);
    bool runView(const java::String &name, const JsonNode &arguments, JsonNode &outData,
        SketchpadResult &outResult);
    bool runLibrary(const java::String &name, const JsonNode &arguments, JsonNode &outData,
        SketchpadResult &outResult);
    bool runDemo(const java::String &name, const JsonNode &arguments, JsonNode &outData,
        SketchpadResult &outResult);
    SketchpadResult runPenScript(const JsonNode &arguments, JsonNode &outData);

  public:
    /// BORROW: `inSessionRef` and `inWorkspaceRef`: see the attributes. With a workspace the session can be null.
    SketchpadCommandInterpreter(SketchpadSession *inSessionRef, SketchpadWorkspace *inWorkspaceRef);

    static int getCommandCount();
    static const SketchpadCommand &getCommand(int index);
    /** @return the JSON Schema of the arguments */
    static java::String getSchema(const SketchpadCommand &command);

    /**
    @param outData an object with what the command answers. After a change of
    the drawing: `created` with the new ids, and `solve`
    */
    SketchpadResult execute(const java::String &name, const JsonNode &arguments, JsonNode &outData);
};

#endif
