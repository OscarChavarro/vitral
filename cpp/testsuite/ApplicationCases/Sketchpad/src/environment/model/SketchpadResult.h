#ifndef __SKETCHPAD_RESULT__
#define __SKETCHPAD_RESULT__

#include "java/lang/String.h"

/**
Outcome of an operation on a drawing. When it is not `OK` the drawing did not
change.
*/
class SketchpadResult {
  public:
    enum Code {
        OK = 0,
        UNKNOWN_ENTITY,
        UNKNOWN_PICTURE,
        INCOMPATIBLE,
        INVALID_ARGUMENT,
        NOT_IN_THIS_MODE,
        NOTHING_POINTED,
        NOT_A_SOLID,
        NOT_FOUND,
        ALREADY_EXISTS,
        UNSAVED_CHANGES,
        INPUT_OUTPUT
    };

  private:
    Code code;
    java::String message;
    int id;

    SketchpadResult(Code inCode, const java::String &inMessage, int inId)
        : code(inCode), message(inMessage), id(inId)
    {
    }

  public:
    SketchpadResult() : code(OK), id(0) {}
    static SketchpadResult success(int id = 0) { return SketchpadResult(OK, java::String(), id); }
    static SketchpadResult failure(Code code, const java::String &message)
    {
        return SketchpadResult(code, message, 0);
    }

    bool isOk() const { return code == OK; }
    Code getCode() const { return code; }
    const java::String &getMessage() const { return message; }
    /** @return the entity or picture made by the operation, or 0 */
    int getId() const { return id; }

    static const char *getCodeName(Code code)
    {
        static const char *const NAMES[] = {"ok", "unknown_entity", "unknown_picture", "incompatible",
            "invalid_argument", "not_in_this_mode", "nothing_pointed", "not_a_solid", "not_found",
            "already_exists", "unsaved_changes", "input_output"};
        return NAMES[code];
    }
};

#endif
