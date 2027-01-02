#ifndef __DIRECT_SOUND_AURALIZER__
#define __DIRECT_SOUND_AURALIZER__

#include "vsdk/toolkit/environment/acoustics/PreparedAcousticScene.h"
#include "vsdk/toolkit/render/auralization/Auralizer.h"

/**
Only the sound that goes straight from the source to the receiver, when no polygon of the
scene is between them. It tries all the polygons, without the cells of the space, so it is also
what the first step of other methods is compared with.
*/
class DirectSoundAuralizer final : public Auralizer {
  private:
    /// BORROW: scene of the caller; must outlive this object; never deleted here.
    const PreparedAcousticScene &scene;

    bool isCrossed(const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &start, const Vector3Dd &end) const;

  public:
    explicit DirectSoundAuralizer(const PreparedAcousticScene &scene): scene(scene) {}

    java::ArrayList<AcousticPath> findPaths(const AcousticSource &source,
        const AcousticReceiver &receiver) const override;
};

#endif
