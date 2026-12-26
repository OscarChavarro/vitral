#ifndef __SKETCHPAD_PICTURE__
#define __SKETCHPAD_PICTURE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/**
A named drawing. Any picture can be drawn, shown by instances (as their
master) or copied as a definition.
*/
class SketchpadPicture {
  private:
    int id;
    java::String name;
    bool threeDimensional;
    // Ids of its entities, in creation order
    java::ArrayList<int> entities;
    // Its attachers, in the order that matters for instances and copies
    java::ArrayList<int> attachers;
    // Size that an instance has when it is not scaled: half the extent of the
    // drawing when it was first used as a master. It stays then, so that
    // editing the master does not scale its instances
    double naturalSize;

  public:
    SketchpadPicture() : id(0), threeDimensional(false), naturalSize(0.0) {}
    SketchpadPicture(int inId, const java::String &inName, bool inThreeDimensional)
        : id(inId), name(inName), threeDimensional(inThreeDimensional), naturalSize(0.0)
    {
    }

    int getId() const { return id; }
    const java::String &getName() const { return name; }
    void setName(const java::String &value) { name = value; }
    bool isThreeDimensional() const { return threeDimensional; }
    const java::ArrayList<int> &getEntities() const { return entities; }
    java::ArrayList<int> &getEntities() { return entities; }
    const java::ArrayList<int> &getAttachers() const { return attachers; }
    java::ArrayList<int> &getAttachers() { return attachers; }
    /** @return 0 while no instance has shown the picture */
    double getNaturalSize() const { return naturalSize; }
    void setNaturalSize(double value) { naturalSize = value; }
};

#endif
