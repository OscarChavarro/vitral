#ifndef __PREPARED_ACOUSTIC_SCENE__
#define __PREPARED_ACOUSTIC_SCENE__

#include "vsdk/toolkit/environment/acoustics/AcousticMaterial.h"
#include "vsdk/toolkit/environment/acoustics/AcousticReceiverSet.h"
#include "vsdk/toolkit/environment/acoustics/AcousticSource.h"
#include "vsdk/toolkit/environment/acoustics/AcousticSpace.h"

/**
All that an `Auralizer` needs of a scene, in tables: the divided space, the material of each
one of its polygons, the sources, and the sets of receivers.
It does not change after it is made.
*/
class PreparedAcousticScene final {
  private:
    /// OWN: deleted in `PreparedAcousticScene::~PreparedAcousticScene`.
    AcousticSpace *space;
    java::ArrayList<AcousticMaterial> materials;
    java::ArrayList<int> polygonMaterials;
    java::ArrayList<AcousticSource> sources;
    java::ArrayList<AcousticReceiverSet> receiverSets;

    void checkPlace(const java::String &id, const AcousticPose &pose) const;

  public:
    /**
    @param materials at least the ones that the polygons of the space name; all with the same bands
    @throws IllegalArgumentException if a material is missing or has other bands, or if a source or a
    receiver is out of the domain or inside something solid. The space stays with the caller then
    */
    /// OWN: `space`: ownership passes to this object; deleted in the destructor.
    PreparedAcousticScene(AcousticSpace *space, const java::ArrayList<AcousticMaterial> &materials,
        const java::ArrayList<AcousticSource> &sources, const java::ArrayList<AcousticReceiverSet> &receiverSets);
    PreparedAcousticScene(const PreparedAcousticScene &other) = delete;
    PreparedAcousticScene &operator=(const PreparedAcousticScene &other) = delete;
    ~PreparedAcousticScene() { delete space; }

    const AcousticSpace &getSpace() const { return *space; }
    const AcousticMaterial &getMaterialOf(int polygon) const { return materials.get(polygonMaterials.get(polygon)); }
    int getSourceCount() const { return (int)sources.size(); }
    const AcousticSource &getSource(int index) const { return sources.get(index); }
    int getReceiverSetCount() const { return (int)receiverSets.size(); }
    const AcousticReceiverSet &getReceiverSet(int index) const { return receiverSets.get(index); }
};

#endif
