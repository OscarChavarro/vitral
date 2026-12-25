//= References:                                                             =
//= [VANV1997] van Velsen, Martin. Fercoq, Robin. Szilvasy, Albert.         =
//=     "3D Studio File Format (rewritten)", internet document posted at    =
//=     alt.3d and alt.3d-studio (usenet lists), revision 0.93, january     =
//=     1997.                                                               =

#ifndef ___READER_3DS_CHUNK__
#define ___READER_3DS_CHUNK__

#include "vsdk/toolkit/common/VSDK.h"

class PersistenceElement;

/**
A chunk of a 3DS file ([VANV1997]): a 16-bit identifier, a 32-bit length
that counts the 6 bytes of the header too, and the content, which holds data,
sub-chunks or both. The content is read from the `PersistenceElement` as the
reader walks it; `end` keeps a chunk that is skipped or read in part from
moving the reading of the next one.

The reader labels each chunk `chunk`, around its `header` and its content,
and the content of the chunks it interprets with its role (`material`,
`vertices`...), so that elements that report labels show the tree of chunks
of the file. Only the identifiers that `Reader3ds` interprets are listed;
[VANV1997] has the complete list.

C++ port of Java's `vsdk.toolkit.io.geometry._Reader3dsChunk`. C++ port
notes: the operations answer a `PersistenceStatus` (Java throws an
`IOException`), or `FORMAT_ERROR` when the data are not consistent.
*/
class _Reader3dsChunk {
public:
    enum {
        HEADER_SIZE = 6
    };

    // The identifiers, as `long`s: Turbo C++ has a 16-bit `int`
    static const long ID_MAIN;
    static const long ID_MESH;
    static const long ID_OBJECT_BLOCK;
    static const long ID_TRIANGLE_MESH;
    static const long ID_VERTEX_LIST;
    static const long ID_TRIANGLE_LIST;
    static const long ID_MATERIAL_MAPPING_TABLE;
    static const long ID_MAP_LIST;
    static const long ID_MATERIAL;
    static const long ID_MATERIAL_NAME;
    static const long ID_MATERIAL_AMBIENT;
    static const long ID_MATERIAL_DIFFUSE;
    static const long ID_MATERIAL_SPECULAR;
    static const long ID_MATERIAL_SHININESS;
    static const long ID_MATERIAL_TRANSPARENCY;
    static const long ID_MATERIAL_TWO_SIDED;
    static const long ID_MATERIAL_TEXTURE1;
    static const long ID_MATERIAL_BUMP_MAP;
    static const long ID_MATERIAL_TEXTURE2;
    static const long ID_MATERIAL_MAP_FILENAME;
    static const long ID_COLOR_FLOAT;
    static const long ID_COLOR_BYTES;
    static const long ID_PERCENTAGE;

    /// A status beyond `PersistenceStatus`: the data are not a consistent 3DS file
    enum {
        FORMAT_ERROR = -1
    };

    /// The label type of the chunks, as Java names the class
    /// BORROW: string constant; never deleted.
    static const char *const TYPE;

private:
    /// BORROW: data of the caller being read; must outlive this chunk; never deleted here.
    PersistenceElement *dataRef;
    /// The identifier, from 0 to 0xFFFF (Turbo C++ has a 16-bit int)
    long id;
    /// The position after the chunk, within the chunk that holds it
    long end;

public:
    _Reader3dsChunk();

    /**
    Reads the header of the chunk at the position of the data.
    @param limit the position where the chunk that holds it ends: a chunk
    longer than its holder ends with it
    */
    /// BORROW: `dataRef`: data of the caller; the chunk read keeps it, so it must outlive the
    /// chunk; never deleted here.
    /// BORROW: `outChunkRef`: valid during the call; never deleted here.
    static int read(PersistenceElement *dataRef, long limit, _Reader3dsChunk *outChunkRef);

    /**
    The chunk at the start of the data, which ends with them: from the
    current position of an element that cannot seek, which then must be at
    the start.
    */
    /// BORROW: `dataRef`: data of the caller; the chunk read keeps it, so it must outlive the
    /// chunk; never deleted here.
    /// BORROW: `outChunkRef`: valid during the call; never deleted here.
    static int readMain(PersistenceElement *dataRef, _Reader3dsChunk *outChunkRef);

    /// Answers whether the rest of the content holds the header of a sub-chunk
    /// BORROW: `outHasSubChunkRef`: valid during the call; never deleted here.
    int hasSubChunk(BOOLEAN *outHasSubChunkRef) const;

    /// Reads the header of the next sub-chunk
    /// BORROW: `outChunkRef`: valid during the call; never deleted here.
    int nextSubChunk(_Reader3dsChunk *outChunkRef) const;

    /// The number of bytes of the chunk that are still to be read
    /// BORROW: `outRemainingRef`: valid during the call; never deleted here.
    int remaining(long *outRemainingRef) const;

    /// Skips the bytes of the chunk that are still to be read
    int skipRest() const;

    /// BORROW (return): data being read, owned by the caller of the reader; never deleted here.
    PersistenceElement *getData() const { return dataRef; }
    long getId() const { return id; }
    long getEnd() const { return end; }
};

#endif
