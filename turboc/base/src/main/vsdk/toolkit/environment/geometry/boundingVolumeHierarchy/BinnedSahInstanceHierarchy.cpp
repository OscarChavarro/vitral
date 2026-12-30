//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

#include "vsdk/toolkit/common/Entity.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahInstanceHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTraversalWorkspace.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

BinnedSahInstanceVisitor::~BinnedSahInstanceVisitor()
{
}

/** Leaf test of the inner hierarchy: takes the ray to object space */
class _BinnedSahInstanceAdapter : public BinnedSahLeafVisitor {
  private:
    /// BORROW: hierarchy that is traversed; valid during the call that makes this object; never
    /// deleted here.
    const BinnedSahInstanceHierarchy &owner;
    /// BORROW: ray of the caller; valid during the call that makes this object; never deleted here.
    const Ray &worldRay;
    /// BORROW: visitor of the caller; valid during the call that makes this object; never deleted
    /// here.
    BinnedSahInstanceVisitor &visitor;

  public:
    _BinnedSahInstanceAdapter(const BinnedSahInstanceHierarchy &inOwner,
        const Ray &inWorldRay, BinnedSahInstanceVisitor &inVisitor)
        : owner(inOwner), worldRay(inWorldRay), visitor(inVisitor) {}

    void visit(int instance, double &inOutBestT)
    {
        visitor.visit(instance, owner.toObjectSpace(instance, worldRay), inOutBestT);
    }
};

BinnedSahInstanceHierarchy::BinnedSahInstanceHierarchy()
{
}

void
BinnedSahInstanceHierarchy::setArrayAllocator(ArrayAllocator *inArrayAllocatorRef)
{
    hierarchy.setArrayAllocator(inArrayAllocatorRef);
}

ArrayAllocator *
BinnedSahInstanceHierarchy::getArrayAllocator() const
{
    return hierarchy.getArrayAllocator();
}

int
BinnedSahInstanceHierarchy::getSizeInBytes() const
{
    return hierarchy.getSizeInBytes() +
        2 * (int)objectToWorldMatrices.size() * (16 * Entity::DOUBLE_SIZE_IN_BYTES + Entity::POINTER_SIZE_IN_BYTES) +
        (int)worldBoxes.size() * Entity::DOUBLE_SIZE_IN_BYTES + 4 * Entity::POINTER_SIZE_IN_BYTES;
}

Vector3Dd
BinnedSahInstanceHierarchy::transformPoint(const Matrix4x4d &m, const Vector3Dd &p)
{
    return Vector3Dd(
        m.get(0, 0) * p.x() + m.get(0, 1) * p.y() + m.get(0, 2) * p.z() + m.get(0, 3),
        m.get(1, 0) * p.x() + m.get(1, 1) * p.y() + m.get(1, 2) * p.z() + m.get(1, 3),
        m.get(2, 0) * p.x() + m.get(2, 1) * p.y() + m.get(2, 2) * p.z() + m.get(2, 3));
}

Vector3Dd
BinnedSahInstanceHierarchy::transformVector(const Matrix4x4d &m, const Vector3Dd &v)
{
    return Vector3Dd(
        m.get(0, 0) * v.x() + m.get(0, 1) * v.y() + m.get(0, 2) * v.z(),
        m.get(1, 0) * v.x() + m.get(1, 1) * v.y() + m.get(1, 2) * v.z(),
        m.get(2, 0) * v.x() + m.get(2, 1) * v.y() + m.get(2, 2) * v.z());
}

void
BinnedSahInstanceHierarchy::transformBox(const double *objectBoxRef,
    const Matrix4x4d &m, double *outWorldBoxRef)
{
    int a;
    for (a = 0; a < 3; a++) {
        outWorldBoxRef[a] = 1e30;
        outWorldBoxRef[a + 3] = -1e30;
    }
    if (objectBoxRef[0] > objectBoxRef[3] || objectBoxRef[1] > objectBoxRef[4] ||
        objectBoxRef[2] > objectBoxRef[5]) {
        return;
    }
    for (int corner = 0; corner < 8; corner++) {
        const Vector3Dd p((corner & 1) ? objectBoxRef[3] : objectBoxRef[0],
            (corner & 2) ? objectBoxRef[4] : objectBoxRef[1],
            (corner & 4) ? objectBoxRef[5] : objectBoxRef[2]);
        const Vector3Dd w = transformPoint(m, p);
        // C++ port note: filled one by one, without an aggregate
        // initializer of non constant values
        double c[3];
        c[0] = w.x(); c[1] = w.y(); c[2] = w.z();
        for (a = 0; a < 3; a++) {
            outWorldBoxRef[a] = c[a] < outWorldBoxRef[a] ? c[a] : outWorldBoxRef[a];
            outWorldBoxRef[a + 3] = c[a] > outWorldBoxRef[a + 3] ? c[a] : outWorldBoxRef[a + 3];
        }
    }
}

void
BinnedSahInstanceHierarchy::build(const ArrayList<double> &objectBoxes,
    const ArrayList<Matrix4x4d> &objectToWorld, int maximumLeafSize)
{
    long int count = objectBoxes.size() / 6;
    if (objectToWorld.size() < count) {
        count = objectToWorld.size();
    }
    objectToWorldMatrices.clear();
    worldToObjectMatrices.clear();
    worldBoxes.clear();
    worldBoxes.ensureCapacity(6 * (count > 0 ? count : 1));
    for (long int i = 0; i < count; i++) {
        const Matrix4x4d &m = objectToWorld.get(i);
        objectToWorldMatrices.add(m);
        worldToObjectMatrices.add(m.inverse());
        double world[6];
        transformBox(&ArrayListStorage<double>::data(objectBoxes)[6 * i], m, world);
        if (world[0] <= world[3]) {
            // [WALD2007].3.2: the build only sees these boxes; padded so
            // rounding of the transform never hides a hit.
            TriangleAccelerationStructure::padBox(world, world + 3);
        }
        for (int k = 0; k < 6; k++) {
            worldBoxes.add(world[k]);
        }
    }
    hierarchy.build(worldBoxes, maximumLeafSize);
}

Ray
BinnedSahInstanceHierarchy::toObjectSpace(int instance, const Ray &worldRay) const
{
    const Matrix4x4d &m = worldToObjectMatrices.get(instance);
    return Ray::fromAffine(transformPoint(m, worldRay.getOrigin()),
        transformVector(m, worldRay.getDirection()));
}

void
BinnedSahInstanceHierarchy::traverseClosest(const Ray &worldRay,
    BinnedSahInstanceVisitor &visitor, double &inOutBestT) const
{
    traverseClosest(worldRay, visitor, inOutBestT, (BinnedSahTraversalWorkspace *)NULL);
}

void
BinnedSahInstanceHierarchy::traverseClosest(const Ray &worldRay,
    BinnedSahInstanceVisitor &visitor, double &inOutBestT,
    BinnedSahTraversalWorkspace *workspaceRef) const
{
    _BinnedSahInstanceAdapter adapter(*this, worldRay, visitor);
    if (!hierarchy.traverseClosest(worldRay, adapter, inOutBestT, workspaceRef,
            BinnedSahTraversalWorkspace::INSTANCE_LEVEL)) {
        // Stack overflow: visiting every instance still gives the closest
        // hit (the visitor only lowers inOutBestT).
        for (int i = 0; i < getInstanceCount(); i++) {
            adapter.visit(i, inOutBestT);
        }
    }
}

int
BinnedSahInstanceHierarchy::getInstanceCount() const
{
    return (int)objectToWorldMatrices.size();
}

const BinnedSahHierarchy &
BinnedSahInstanceHierarchy::getHierarchy() const
{
    return hierarchy;
}

const Matrix4x4d &
BinnedSahInstanceHierarchy::getObjectToWorld(int instance) const
{
    return objectToWorldMatrices.get(instance);
}

const Matrix4x4d &
BinnedSahInstanceHierarchy::getWorldToObject(int instance) const
{
    return worldToObjectMatrices.get(instance);
}

void
BinnedSahInstanceHierarchy::getWorldBox(int instance, double *outBoxRef) const
{
    for (int k = 0; k < 6; k++) {
        outBoxRef[k] = worldBoxes.get(6 * instance + k);
    }
}
