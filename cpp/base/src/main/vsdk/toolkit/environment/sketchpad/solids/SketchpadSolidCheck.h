#ifndef __SKETCHPAD_SOLID_CHECK__
#define __SKETCHPAD_SOLID_CHECK__

#include "java/lang/String.h"

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidProblem.h"

/**
Outcome of the validation of a solid: the first problem found, with the
entities where it is. The ids are 0 when they do not apply.
*/
class SketchpadSolidCheck {
  private:
    SketchpadSolidProblem::Value problem;
    java::String message;
    int solidId;
    int faceId;
    int otherFaceId;
    int pointId;
    int otherPointId;
    bool correctable;

  public:
    SketchpadSolidCheck()
        : problem(SketchpadSolidProblem::NONE), solidId(0), faceId(0), otherFaceId(0), pointId(0), otherPointId(0),
          correctable(false)
    {
    }
    SketchpadSolidCheck(SketchpadSolidProblem::Value inProblem, const java::String &inMessage)
        : problem(inProblem), message(inMessage), solidId(0), faceId(0), otherFaceId(0), pointId(0),
          otherPointId(0), correctable(false)
    {
    }

    bool isOk() const { return problem == SketchpadSolidProblem::NONE; }
    SketchpadSolidProblem::Value getProblem() const { return problem; }
    const java::String &getMessage() const { return message; }
    int getSolidId() const { return solidId; }
    void setSolidId(int value) { solidId = value; }
    int getFaceId() const { return faceId; }
    int getOtherFaceId() const { return otherFaceId; }
    void setFaces(int first, int second) { faceId = first; otherFaceId = second; }
    int getPointId() const { return pointId; }
    int getOtherPointId() const { return otherPointId; }
    void setPoints(int first, int second) { pointId = first; otherPointId = second; }
    /** @return true if turning some faces is enough (`SketchpadSolidValidator::orient`) */
    bool isCorrectable() const { return correctable; }
    void setCorrectable(bool value) { correctable = value; }

    /** As the result of a command: `NOT_A_SOLID` with the reason in its text */
    SketchpadResult toResult() const
    {
        if ( isOk() ) {
            return SketchpadResult::success(solidId);
        }
        return SketchpadResult::failure(problem == SketchpadSolidProblem::UNKNOWN_ENTITY ?
            SketchpadResult::UNKNOWN_ENTITY : SketchpadResult::NOT_A_SOLID,
            java::String(SketchpadSolidProblem::getName(problem)) + ": " + message);
    }
};

#endif
