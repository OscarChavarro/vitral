#ifndef __SKETCHPAD_MODEL__
#define __SKETCHPAD_MODEL__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadEntity.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadPicture.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadTransform2D.h"

/**
The pictures of a drawing and their entities, with the relations between
them. It keeps the adjacency (`SketchpadEntity::getDependents`) consistent;
the operations with a meaning for the user (recursive delete, merge, copies)
are in `SketchpadTopologyEditor`.

Entities and pictures are named by ids, never by pointers: a pointer that
this class gives is valid until the entity is removed.
*/
class SketchpadModel {
  private:
    /// OWN: deleted in `clear` and `remove`; indexed by id, null for the ids without entity.
    java::ArrayList<SketchpadEntity *> entities;
    /// OWN: deleted in `clear`; indexed by id, null for the ids without picture.
    java::ArrayList<SketchpadPicture *> pictures;
    long structureRevision;

    void copyFrom(const SketchpadModel &other);
    SketchpadEntity *insert(SketchpadEntityKind::Value kind, int pictureId);
    void attach(SketchpadEntity &entity, int referencedId);
    void detach(const SketchpadEntity &entity, int referencedId);
    void extendBounds(int pictureId, const SketchpadTransform2D &transform, java::ArrayList<int> &path,
        double (&bounds)[4]) const;

  public:
    SketchpadModel();
    SketchpadModel(const SketchpadModel &other);
    SketchpadModel &operator=(const SketchpadModel &other);
    ~SketchpadModel();
    void clear();

    /**
    @return a number that changes when entities, relations or fixed marks do,
    and not when only the values of the variables change
    */
    long getStructureRevision() const { return structureRevision; }
    void touchStructure() { structureRevision++; }

    // Pictures
    int createPicture(const java::String &name, bool threeDimensional = false);
    /// BORROW (return): picture of this model, or null; valid until `clear` or `removePicture`.
    SketchpadPicture *getPicture(int pictureId);
    /// BORROW (return): picture of this model, or null; valid until `clear` or `removePicture`.
    const SketchpadPicture *getPicture(int pictureId) const;
    java::ArrayList<int> getPictureIds() const;
    /** @return the id of the first picture with that name, or 0 */
    int findPicture(const java::String &name) const;
    /** Removes the picture and its entities; its instances stay, empty */
    void removePicture(int pictureId);

    // Entities
    /// BORROW (return): entity of this model, or null; valid until it is removed.
    SketchpadEntity *get(int id);
    /// BORROW (return): entity of this model, or null; valid until it is removed.
    const SketchpadEntity *get(int id) const;
    bool isKind(int id, SketchpadEntityKind::Value kind) const;
    /** @return greater than every id in use */
    int getIdLimit() const;
    /** @return the ids of a kind in a picture, in creation order */
    java::ArrayList<int> getEntities(int pictureId, SketchpadEntityKind::Value kind) const;
    /** @return the instances of a picture in the whole model, in creation order */
    java::ArrayList<int> getInstancesOf(int pictureId) const;

    int addPoint(int pictureId, double x, double y);
    int addDummy(int pictureId, double x, double y);
    int addLine(int pictureId, int startId, int endId);
    /** Without the C constraint that `SketchpadTopologyEditor::createArc` adds */
    int addArc(int pictureId, int centerId, int startId, int endId, double sweep);
    int addScalar(int pictureId, double value);
    int addText(int pictureId, const java::String &text, double size, double angle, double x, double y);
    int addDigits(int pictureId, int scalarId, double size, double angle, double x, double y);
    /** Without attacher points: see `SketchpadTopologyEditor::createInstance` */
    int addInstance(int pictureId, int masterPictureId, double size, double angle, double x, double y);
    int addConstraint(int pictureId, int type, const java::ArrayList<int> &references, int variation,
        int referenceOnlyMask, bool automatic);
    int addPoint3(int pictureId, double x, double y, double z);
    int addLine3(int pictureId, int startId, int endId);
    int addFace3(int pictureId, const java::ArrayList<int> &points);
    int addSolid3(int pictureId, const java::ArrayList<int> &faces);
    /** @param valuesRef translation (3), rotation vector (3) and logarithm of the scale */
    /// BORROW: `valuesRef`: seven numbers, valid during the call; never deleted here.
    int addInstance3(int pictureId, int masterPictureId, const double *valuesRef);

    /**
    Adds an entity with its own id, for the reading of a file: the id must be
    free, and its references must be attached later with `attachReferences`.
    @return false if the id is not free or the picture does not exist
    */
    bool restoreEntity(const SketchpadEntity &entity);
    /** Attaches every entity to its references, after `restoreEntity`; false if one is unknown */
    bool attachReferences();
    bool restorePicture(const SketchpadPicture &picture);
    /** The next entity will not have an id under the limit */
    void reserveIds(int limit);

    /**
    Removes one entity, that must have no dependents.
    */
    void remove(int id);
    /** Changes the `index` reference of an entity */
    void setReference(int id, int index, int referencedId);
    void setFixed(int id, bool fixed);
    /** Makes the entity an attacher of its picture, the last one; or not */
    void setAttacher(int id, bool attacher);
    bool isAttacher(int id) const;

    // Geometry
    /**
    @return the transformation from the master of an instance to its picture
    */
    SketchpadTransform2D getInstanceTransform(const SketchpadEntity &instance) const;
    /** Gives the natural size to a picture that has none */
    void defineNaturalSize(int pictureId);
    /** Box of a picture with its instances. @return false if it is empty */
    bool getBounds(int pictureId, double &outMinX, double &outMinY, double &outMaxX, double &outMaxY) const;
    /** Radius and sweep of the arcs of a picture, from their points */
    void updateArcs(int pictureId);
    void updateArc(SketchpadEntity &arc);
    /** @return true if the C constraint of the arc defines its radius */
    bool isArcConstrained(const SketchpadEntity &arc) const;

    /**
    Checks that references and dependents correspond.
    @return the first problem found, or an empty text
    */
    java::String validate() const;
};

#endif
