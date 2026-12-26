#ifndef __SKETCHPAD_SPACE_INTERPRETER__
#define __SKETCHPAD_SPACE_INTERPRETER__

#include "jackson/databind/JsonNode.h"
#include "java/lang/String.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadPlace3.h"

class SketchpadSession;

/**
The commands of `SketchpadCommandInterpreter` that are only of the pictures in
space.
*/
class SketchpadSpaceInterpreter {
  private:
    typedef jackson::databind::JsonNode JsonNode;

    SketchpadSession &session;

    static bool readVector(const JsonNode &node, Vector3Dd &outVector);
    static bool readPlace(const JsonNode &node, SketchpadPlace3 &outPlace, SketchpadResult &outProblem);
    /** Position, scale and rotation (degrees), with the values given when they are missing */
    static bool readTurn(const JsonNode &arguments, double &scale, Vector3Dd &rotation);
    SketchpadResult createInstance(const JsonNode &arguments);
    SketchpadResult setInstance(const JsonNode &arguments);
    SketchpadResult setView(const JsonNode &arguments);
    void describeViews(JsonNode &outData) const;
    SketchpadResult createSolid(const JsonNode &arguments);
    SketchpadResult combineSolids(const JsonNode &arguments);
    void checkSolids(const JsonNode &arguments, JsonNode &outData, SketchpadResult &outResult) const;
    SketchpadResult pick(const JsonNode &arguments, JsonNode &outData);

  public:
    explicit SketchpadSpaceInterpreter(SketchpadSession &inSession) : session(inSession) {}

    /** @return false if the command is not one of these */
    bool run(const java::String &name, const JsonNode &arguments, JsonNode &outData, SketchpadResult &outResult);
};

#endif
