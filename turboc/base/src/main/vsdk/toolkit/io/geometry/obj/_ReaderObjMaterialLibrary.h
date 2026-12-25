#ifndef __READER_OBJ_MATERIAL_LIBRARY__
#define __READER_OBJ_MATERIAL_LIBRARY__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"

// The materials of an OBJ material library (`.mtl`), in the order of the
// file. The lines before the first `newmtl` define a material named
// `default`, which is only in the library when there is such a line
// (comments aside). The numbers are read as floats.
class _ReaderObjMaterialLibrary {
  private:
    ArrayList<String> names;
    ArrayList<SimpleMaterial> materials;

    // Adds the material, or replaces the one with its name in its place.
    void put(const SimpleMaterial& material);

  public:
    // Reads the library; a file that cannot be opened gives an empty
    // library. FALSE, with the problem, where Java throws: a line has fewer
    // numbers than its keyword needs, or a number is malformed.
    /// BORROW: `libraryRef`, `problemRef`: valid during the call; never deleted here.
    static BOOLEAN read(const String& path, _ReaderObjMaterialLibrary* libraryRef,
                        String* problemRef);

    BOOLEAN isEmpty() const;

    // The material with the name, or NULL.
    /// BORROW (return): material held by value in this library; valid while it lives and does not
    /// change; null if absent.
    const SimpleMaterial* get(const String& name) const;

    // The first material of the file.
    const SimpleMaterial& first() const;
};

#endif
