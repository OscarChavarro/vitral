#ifndef __ACOUSTIC_SPACE_READER__
#define __ACOUSTIC_SPACE_READER__

#include "jackson/databind/JsonNode.h"
#include "java/io/InputStream.h"
#include "vsdk/toolkit/environment/acoustics/AcousticSpace.h"

/**
Reader of `bsp.json`, the space of an environment that the tool of the
interiors divided in cells. The links are not in the file: they are made here.

Its content: `version`; `tolerance` and `domain` (the lowest corner and the highest one), in
meters; `settings.walls`, whether the walls have their two sides; `planes`, each one with
the a, b, c and d of ax + by + cz + d = 0; `nodes`, with plane, front and back, where a leaf is -1 less
its number; `leaves`, with `kind`, `bounds` and `polygons`; and `polygons`, with `plane`,
`acoustic` and `corners`. What is named by a number is in its list, from 0. The
other fields are not read.
Stateless.
*/
class AcousticSpaceReader final {
  private:
    /** The one that this reader knows: a file of other version can have another meaning */
    /// BORROW: string constant; never deleted.
    static const char *const VERSION;

    /// OWN (return): new object; the caller deletes it.
    static BinarySpacePartitionSubdivision *readSubdivision(const jackson::databind::JsonNode &root);
    /// BORROW: `treeRef`: valid during the call; never deleted here.
    static void readTree(const jackson::databind::JsonNode &root, BinarySpacePartitionTree *treeRef);
    static AxisAlignedBoundingBox readChildBox(const jackson::databind::JsonNode &root, int node, int code,
        const java::ArrayList<AxisAlignedBoundingBox> &boxes);
    static java::ArrayList<AcousticPolygon> readPolygons(const jackson::databind::JsonNode &root);
    static java::ArrayList<AcousticCellKind> readKinds(const jackson::databind::JsonNode &root);
    static AxisAlignedBoundingBox readBox(const jackson::databind::JsonNode &node);
    static double readNumber(const jackson::databind::JsonNode &node);
    static int readIndex(const jackson::databind::JsonNode &node, long count);
    static const jackson::databind::JsonNode &readList(const jackson::databind::JsonNode &parent,
        const java::String &name);

  public:
    AcousticSpaceReader() = delete;

    /**
    @param inputRef is not closed
    @throws IOException if the content is not a divided space, or is of other version
    */
    /// BORROW: `inputRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static AcousticSpace *read(java::InputStream *inputRef);
};

#endif
