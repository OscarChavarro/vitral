#ifndef __SKETCHPAD_ENTITY__
#define __SKETCHPAD_ENTITY__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadEntityKind.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadVisibility.h"

/**
An entity of a drawing. As the generic block of the thesis (figure 3.8), all
the kinds have the same structure, so that deleting, merging, copying and
solving do not depend on the kind:

- `references`: ids of the entities it is made of, in the order of its kind.
  LINE: start, end. ARC: center, start, end. DIGITS: scalar. CONSTRAINT: its
  variables. LINE3: start, end. FACE3: the points of its loop. SOLID3: faces.
- `dependents`: ids of the entities that reference it, in the order in which
  they were attached. Kept by `SketchpadModel`.
- `values`: the numeric variable (`SketchpadEntityKind::getValueCount`).

The id is also the creation sequence number: older entities have smaller ids
and an id is never reused.
*/
class SketchpadEntity {
  public:
    static const int MAXIMUM_VALUES = 7;
    /** No entity, no picture */
    static const int NO_ID = 0;

  private:
    int id;
    SketchpadEntityKind::Value kind;
    int pictureId;
    java::ArrayList<int> references;
    java::ArrayList<int> dependents;
    double values[MAXIMUM_VALUES];

    SketchpadVisibility::Value visibility;
    bool fixed;
    bool designated;
    // Made by the system (as the C constraint of an arc), not by the user
    bool automatic;
    // Imported from other modeler, not a native topology
    bool external;

    // INSTANCE and INSTANCE3: the picture they show
    int masterPictureId;
    // ARC: signed angle in radians, and radius while no constraint defines it
    double sweep;
    double radius;
    // TEXT
    java::String text;
    // CONSTRAINT: `SketchpadConstraintType`, the chosen variation, a bit for
    // each reference that the solver must not change, and the length of the
    // last snapshot (W, Y and the 3D distance)
    int constraintType;
    int variation;
    int referenceOnlyMask;
    double snapshotLength;

  public:
    SketchpadEntity();
    SketchpadEntity(int inId, SketchpadEntityKind::Value inKind, int inPictureId);

    int getId() const { return id; }
    SketchpadEntityKind::Value getKind() const { return kind; }
    void setKind(SketchpadEntityKind::Value value) { kind = value; }
    int getPictureId() const { return pictureId; }

    const java::ArrayList<int> &getReferences() const { return references; }
    java::ArrayList<int> &getReferences() { return references; }
    int getReference(int index) const;
    const java::ArrayList<int> &getDependents() const { return dependents; }
    java::ArrayList<int> &getDependents() { return dependents; }

    int getValueCount() const { return SketchpadEntityKind::getValueCount(kind); }
    double getValue(int index) const { return values[index]; }
    void setValue(int index, double value) { values[index] = value; }

    /** Position of a "p-thing": a point, or the center of a 4-thing */
    double getX() const { return values[SketchpadEntityKind::isFourThing(kind) ? 2 : 0]; }
    double getY() const { return values[SketchpadEntityKind::isFourThing(kind) ? 3 : 1]; }
    double getZ() const { return values[2]; }
    void setPosition(double x, double y);
    void setPosition3(double x, double y, double z);
    /** Size and angle of a 4-thing */
    double getSize() const;
    double getAngle() const;
    void setSizeAndAngle(double size, double angle);

    SketchpadVisibility::Value getVisibility() const { return visibility; }
    void setVisibility(SketchpadVisibility::Value value) { visibility = value; }
    bool isFixed() const { return fixed; }
    void setFixed(bool value) { fixed = value; }
    bool isDesignated() const { return designated; }
    void setDesignated(bool value) { designated = value; }
    bool isAutomatic() const { return automatic; }
    void setAutomatic(bool value) { automatic = value; }
    bool isExternal() const { return external; }
    void setExternal(bool value) { external = value; }

    int getMasterPictureId() const { return masterPictureId; }
    void setMasterPictureId(int value) { masterPictureId = value; }
    double getSweep() const { return sweep; }
    void setSweep(double value) { sweep = value; }
    double getRadius() const { return radius; }
    void setRadius(double value) { radius = value; }
    const java::String &getText() const { return text; }
    void setText(const java::String &value) { text = value; }

    int getConstraintType() const { return constraintType; }
    void setConstraintType(int value) { constraintType = value; }
    int getVariation() const { return variation; }
    void setVariation(int value) { variation = value; }
    int getReferenceOnlyMask() const { return referenceOnlyMask; }
    void setReferenceOnlyMask(int value) { referenceOnlyMask = value; }
    bool isReferenceOnly(int index) const { return ((referenceOnlyMask >> index) & 1) != 0; }
    double getSnapshotLength() const { return snapshotLength; }
    void setSnapshotLength(double value) { snapshotLength = value; }
};

#endif
