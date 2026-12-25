#ifndef __TRNGL_MSH_GRP_VXLZTN__
#define __TRNGL_MSH_GRP_VXLZTN__

class TriangleMeshGroup;
class VoxelVolume;
class Matrix4x4d;
class ProgressMonitor;

class TriangleMeshGroupVoxelization {
public:
    /// BORROW: `reporterRef`: valid during the call; never deleted here.
    static void doVoxelization(
        TriangleMeshGroup& meshGroup,
        VoxelVolume& vv,
        const Matrix4x4d& M,
        ProgressMonitor* reporterRef);
};

#endif
