#ifndef __ACOUSTIC_MATERIAL_READER__
#define __ACOUSTIC_MATERIAL_READER__

#include "jackson/databind/JsonNode.h"
#include "java/io/InputStream.h"
#include "vsdk/toolkit/environment/acoustics/AcousticMaterial.h"

/**
Reader of a list of acoustic materials, as `etc/acoustics/materials.json`: in `materials`, each one
with its `name` and, with a number for each band, its `absorption`, and also `scattering` and
`transmission` when they are not 0.
Stateless.
*/
class AcousticMaterialReader final {
  private:
    static java::ArrayList<double> readBands(const jackson::databind::JsonNode &material, const java::String &field,
        long count);

  public:
    AcousticMaterialReader() = delete;

    /**
    @param inputRef is not closed
    @throws IOException if the content is not such a list, or a material is not possible
    */
    /// BORROW: `inputRef`: valid during the call; never deleted here.
    static java::ArrayList<AcousticMaterial> read(java::InputStream *inputRef);
};

#endif
