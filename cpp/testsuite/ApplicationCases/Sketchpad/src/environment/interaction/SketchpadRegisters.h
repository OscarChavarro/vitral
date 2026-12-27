#ifndef __SKETCHPAD_REGISTERS__
#define __SKETCHPAD_REGISTERS__

#include "java/lang/String.h"

/**
The toggles that say what some buttons use: the picture of the next instance,
the definitions of the "copy" buttons, the type of the next constraint...
*/
class SketchpadRegisters {
  public:
    static const int DEFINITIONS = 4;

  private:
    int masterPictureId;
    int definitions[DEFINITIONS];
    int constraintType;
    int variation;
    java::String text;
    double number;

  public:
    SketchpadRegisters() : masterPictureId(0), constraintType(1), variation(-1), text("TEXT"), number(0.0)
    {
        for ( int i = 0; i < DEFINITIONS; i++ ) {
            definitions[i] = 0;
        }
    }

    int getMasterPictureId() const { return masterPictureId; }
    void setMasterPictureId(int value) { masterPictureId = value; }
    int getDefinition(int index) const { return definitions[index]; }
    void setDefinition(int index, int pictureId) { definitions[index] = pictureId; }
    int getConstraintType() const { return constraintType; }
    /** Also returns to the nearest variation */
    void setConstraintType(int value) { constraintType = value; variation = -1; }
    /** @return -1 to take the nearest to the drawing */
    int getVariation() const { return variation; }
    void setVariation(int value) { variation = value; }
    const java::String &getText() const { return text; }
    void setText(const java::String &value) { text = value; }
    double getNumber() const { return number; }
    void setNumber(double value) { number = value; }
};

#endif
