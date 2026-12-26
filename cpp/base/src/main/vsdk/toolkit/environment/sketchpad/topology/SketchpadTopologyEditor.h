#ifndef __SKETCHPAD_TOPOLOGY_EDITOR__
#define __SKETCHPAD_TOPOLOGY_EDITOR__

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadTransform2D.h"

class SketchpadEntity;
class SketchpadModel;
class SketchpadPicture;

/**
Operations that change the structure of a drawing: what is made together,
deleted together and merged together (chapters III, VI and VII of the
thesis). When an operation fails the model does not change.
*/
class SketchpadTopologyEditor {
  public:
    /** Use the variation nearest to the present drawing */
    static const int NEAREST_VARIATION = -1;
    /** Take from the table which variables are only for reference */
    static const int DEFAULT_REFERENCE_ONLY = -1;

  private:
    typedef java::HashMap<int, int> IdMap;

    static int findRoot(IdMap &parents, int id);
    static bool pairForMerge(const SketchpadModel &model, int a, int b, java::ArrayList<int> &outPairs,
        java::String &outProblem);
    static void completeConstraint(SketchpadModel &model, SketchpadEntity &constraint);
    static bool isDegenerate(const SketchpadEntity &entity);
    static void removeTree(SketchpadModel &model, int id);
    static void removeRepeated(SketchpadModel &model, int id);
    static void findCopyTransform(const SketchpadModel &model, const java::ArrayList<int> &attachers,
        const java::ArrayList<int> &targets, SketchpadTransform2D &transform);
    static void clonePicture(SketchpadModel &model, int sourceId, int hostId, const SketchpadTransform2D &transform,
        bool keepingOrientation, IdMap &clones);
    static int addInstancePoint(SketchpadModel &model, int instanceId, int masterPointId);
    static bool isAttachable(const SketchpadModel &model, int id);

  public:
    /** An arc with the C constraint that keeps its ends at the same distance */
    static SketchpadResult createArc(SketchpadModel &model, int pictureId, int centerId, int startId, int endId,
        double sweep);
    /**
    An instance, with a point of this picture and a T constraint for each
    attacher of the master.
    @param size 0 for the natural size of the master
    */
    static SketchpadResult createInstance(SketchpadModel &model, int pictureId, int masterPictureId, double size,
        double angle, double x, double y);
    static SketchpadResult createInstance3(SketchpadModel &model, int pictureId, int masterPictureId, double x,
        double y, double z, double scale);
    static SketchpadResult createConstraint(SketchpadModel &model, int pictureId, int type,
        const java::ArrayList<int> &references, int variation, int referenceOnlyMask, bool automatic);

    /** Deletes an entity and everything that depends on it */
    static SketchpadResult deleteEntity(SketchpadModel &model, int id);

    /**
    Makes one entity of two of the same kind, and of what they are made of.
    The older one survives with its numbers; a dummy never survives.
    @return the id of the survivor
    */
    static SketchpadResult merge(SketchpadModel &model, int a, int b);

    /** Attacher or not; the instances of the picture get or lose their point */
    static SketchpadResult setAttacher(SketchpadModel &model, int id, bool attacher);
    static SketchpadResult changeInstance(SketchpadModel &model, int instanceId, int masterPictureId);
    /** Replaces an instance by a copy of one level of its master */
    static SketchpadResult dismember(SketchpadModel &model, int instanceId);

    /**
    Copies a picture inside other one (a definition), and merges its
    attachers with entities of the host, from the last to the first.
    @param targets an entity for each attacher, or 0; it can be shorter
    @param x and `y` place of the copy, that with two targets that are points
    are not used, nor `scale`: it is put over them
    @param scale of the copy
    @param outCopies the entities that remain of the copy
    @return the entity that is now the last attacher
    */
    static SketchpadResult copyDefinition(SketchpadModel &model, int definitionId, int hostId,
        const java::ArrayList<int> &targets, double x, double y, double scale, java::ArrayList<int> &outCopies);

    /** W and Y constraints of the picture take their present distance */
    static void takeSnapshot(SketchpadModel &model, int pictureId);
};

#endif
