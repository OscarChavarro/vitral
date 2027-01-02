#ifndef __ACOUSTIC_SPACE_VALIDATOR__
#define __ACOUSTIC_SPACE_VALIDATOR__

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/acoustics/AcousticSpace.h"

/**
Compares what is in the cells of an `AcousticSpace` with the polygons between them.
Stateless.
*/
class AcousticSpaceValidator final {
  private:
    static bool joins(const AcousticSpace &space, const BinarySpacePartitionLink &link, AcousticCellKind one,
        AcousticCellKind other);
    static void checkOpenLink(const AcousticSpace &space, int index, java::ArrayList<java::String> &problems);
    static void checkCoveredLink(const AcousticSpace &space, int index, java::ArrayList<java::String> &problems);
    static void checkSides(const AcousticSpace &space, java::ArrayList<java::String> &problems);

  public:
    AcousticSpaceValidator() = delete;

    /**
    @return the problems; empty when:
    - what is open joins two cells of the same kind, or is an opening to the outside;
    - what is behind a polygon is solid;
    - what touches the sides of the domain is out of the building.
    A space without the outer side of the walls can have a wall and the outside in the same cell, so there
    the two of them are not told apart
    */
    static java::ArrayList<java::String> validate(const AcousticSpace &space);
};

#endif
