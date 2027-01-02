#ifndef __MGF_WRITER__
#define __MGF_WRITER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "java/util/HashSet.h"
#include "vsdk/toolkit/common/color/Cie.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class PersistenceElement;

/**
Writer of scenes of diffuse faces as an MGF file ([WARD1996]), in the order of its
calls: each material before the faces that use it, and the faces in the
object that is open. MgfReader gives back the same faces, materials and
objects.

The materials have one side (`sides 1`), so the corners of a face go
counterclockwise seen from where it is lighted. Their colors are RGB of a
color space, which the reader has to use too (both have the default one of
Cie): they are written as a chromaticity and a photometric value. The vertices are
shared by all the faces of the file, and have no normal. Nothing is included
from other files.

Each method that writes throws an IOException when the output fails.
*/
class MgfWriter final {
  private:
    /// BORROW: the output of the constructor; must outlive this writer; never deleted here.
    PersistenceElement *targetRef;
    Cie colorSpace;
    java::HashSet<java::String> materials;
    java::HashMap<java::String, int> vertices;
    // Empty when there is none
    java::String selectedMaterial;
    int numberOfOpenObjects;

    void writeLine(const java::String &line);
    int vertexAt(const java::String &place);
    static java::String placeOf(const Vector3Dd &point);
    static java::String coordinate(double value);
    void writeComponent(const java::String &entity, const ColorRgb &color, double scale);
    static ColorRgb insideGamut(const ColorRgb &color);
    /// BORROW: `xRef`, `yRef`: valid during the call; never deleted here.
    void findChromaticity(const ColorRgb &color, double *xRef, double *yRef) const;
    static double efficacyOf(double x, double y);
    static void checkColor(const ColorRgb &color, double limit, const java::String &name);
    static void checkName(const java::String &name);

  public:
    /// BORROW: `targetRef`: it must outlive this writer; never deleted here.
    explicit MgfWriter(PersistenceElement *targetRef);
    /// BORROW: `targetRef`: it must outlive this writer; never deleted here.
    MgfWriter(PersistenceElement *targetRef, const Cie &colorSpace);
    MgfWriter(const MgfWriter &other) = delete;
    MgfWriter &operator=(const MgfWriter &other) = delete;

    /** Each line of the text is a comment */
    void writeComment(const java::String &text);
    /**
    Writes a diffuse material.
    @param name an MGF name: letters, digits and punctuation, from a letter
    @param reflectance from 0 to less than 1 in each channel
    @param emittance W / m^2 in each channel; black for what is not a light
    @throws IllegalArgumentException for what MGF cannot have, as the next ones
    */
    void defineMaterial(const java::String &name, const ColorRgb &reflectance, const ColorRgb &emittance);
    /** What follows is part of this object, which can be inside another one */
    void beginObject(const java::String &name);
    /** @throws IllegalStateException when there is no open object */
    void endObject();
    /**
    Writes a flat convex face.
    @param material name of a material that is already written
    @param corners counterclockwise seen from where the face is lighted
    */
    void writeFace(const java::String &material, const java::ArrayList<Vector3Dd> &corners);
};

#endif
