#ifndef __GEOMETRY_METADATA__
#define __GEOMETRY_METADATA__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/media/MediaEntity.h"
class ShapeDescriptor;

/**
This class is a container for a set of different ShapeDescriptor's for an
associated Geometry. This class is designed to contain non-geometric data
associated with geometry, or "metadata". Such a metadata is useful for
indexing, querying and matching of 3D models.
*/
class GeometryMetadata : public MediaEntity {

private:
    static long lastId;

    long id;
    /// OWN: deleted in `GeometryMetadata::setFilename`, `GeometryMetadata::~GeometryMetadata`.
    String* filename;
    /// OWN: elements deleted in `GeometryMetadata::~GeometryMetadata`.
    ArrayList<ShapeDescriptor*> descriptors;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    GeometryMetadata();
    virtual ~GeometryMetadata();

    /**
    Given a pair of GeometryMetadata elements, this method computes the
    MinskowskiDistance between feature vectors.

    Two sets of shape descriptors are "comparable" if they are of the same
    type, in the same order and with the same number of features.

    If given shape descriptors are not comparable, this method return infinite
    distance.
    @param otherRef geometry metadata to be compared with current (`this`) set
    @param s Minkowski factor. If s == 1, this method returns the Manhattan
    distance in the Nth-dimensional space. If s == 2, this method returns
    the euclidean distance in the Nth-dimensional space.
    @param subGroupRef group label to search for
    */
    /// BORROW: `otherRef`, `subGroupRef`: valid during the call; never deleted here.
    double doMinskowskiDistance(const GeometryMetadata* otherRef, double s, const String* subGroupRef) const;

    void setId(long id);
    long getId() const;

    /// BORROW: `filenameRef`: valid during the call; never deleted here.
    void setFilename(const String* filenameRef);
    /// OWN (return): new object; the caller deletes it.
    String* getFilename() const;

    ArrayList<ShapeDescriptor*>& getDescriptors();
    const ArrayList<ShapeDescriptor*>& getDescriptors() const;

    /// BORROW: `nameRef`: valid during the call; never deleted here.
    /// BORROW (return): descriptor owned by this object, or null; valid while it lives; never
    /// deleted by the caller.
    ShapeDescriptor* getDescriptorByName(const String* nameRef) const;

    /// OWN: `descriptor`: ownership passes to this object; deleted in the destructor.
    void addDescriptor(ShapeDescriptor* descriptor);

    /// OWN (return): new object; the caller deletes it.
    String* toString() const;
private:
    // Not copyable: declared and not defined
    GeometryMetadata(const GeometryMetadata&);
    GeometryMetadata& operator=(const GeometryMetadata&);
};

#endif
