#ifndef __MGF_TRANSFORMATION_SUPPORT__
#define __MGF_TRANSFORMATION_SUPPORT__

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformArray.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransform.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformContext.h"

/**
The transformation handler should do most of the work that needs
doing. Just pass it any xf entities, then use the associated
functions to transform and translate positions, transform vectors
(without translation), rotate vectors (without scaling) and scale
values appropriately.

The routines mgfTransformPoint and mgfTransformVector takes two
3-D vectors (which may be identical), transforms the second and
puts the result into the first.
*/

class _MgfTransformationSupport {
  private:
    /// BORROW: `xfmRef`: valid during the call; never deleted here.
    static long computeUniqueId(const Matrix4x4d *xfmRef);
    static double d2r(double a);
    /// BORROW: `flRef`: valid during the call; never deleted here.
    static int checkForBadArguments(const java::ArrayList<java::String> &av, int first, const char *flRef);
    /// BORROW: `lRef`: valid during the call; never deleted here.
    static bool checkArgument(int a, const char *lRef, const java::ArrayList<java::String> &av, int i);
    /// BORROW: `apRef`, `stateRef`: valid during the call; never deleted here.
    static int transformName(const _MgfTransformArray *apRef, _MgfReaderState *stateRef);
    static int arrayDimensions(const java::ArrayList<java::String> &av);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    /// OWN (return): new context, or null for too many dimensions; the caller gives it to the
    /// transform stack.
    static _MgfTransformContext *newTransform(const java::ArrayList<java::String> &av, _MgfReaderState *stateRef);
    /// BORROW: `specRef`: valid during the call; never deleted here.
    static java::ArrayList<java::String> appliedArguments(const _MgfTransformContext *specRef);
    /// BORROW: `retRef`, `transformMatrixRef`: valid during the call; never deleted here.
    static void finish(int count, _MgfTransform *retRef, const Matrix4x4d *transformMatrixRef, double scaTransform);
    /// BORROW: `retRef`: valid during the call; never deleted here.
    static int xf(_MgfTransform *retRef, const java::ArrayList<java::String> &av);

  public:
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleTransformationEntity(const java::ArrayList<java::String> &av, _MgfReaderState *stateRef);
    /// BORROW: `v1Ref`, `v2Ref`, `stateRef`: valid during the call; never deleted here.
    static void mgfTransformPoint(Vector3Dd *v1Ref, const Vector3Dd *v2Ref, const _MgfReaderState *stateRef); // Transform point
    /// BORROW: `v1Ref`, `v2Ref`, `stateRef`: valid during the call; never deleted here.
    static void mgfTransformVector(Vector3Dd *v1Ref, const Vector3Dd *v2Ref, const _MgfReaderState *stateRef); // Transform vector
};

#endif
