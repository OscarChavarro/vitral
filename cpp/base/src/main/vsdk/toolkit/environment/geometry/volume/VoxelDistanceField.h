//= References:                                                             =
//= [ROSE1966] Rosenfeld, Azriel and Pfaltz, John L. "Sequential Operations =
//=     in Digital Picture Processing", Journal of the ACM 13(4), 1966.     =
//=     PDF: doc/references/[ROSE1966]_*.pdf                                =
//= [FRIS2000] Frisken, Sarah F., Perry, Ronald N., Rockwood, Alyn P. and   =
//=     Jones, Thouis R. "Adaptively Sampled Distance Fields: A General     =
//=     Representation of Shape for Computer Graphics", SIGGRAPH 2000       =
//=     Proceedings, 2000.                                                  =
//=     PDF: doc/references/[FRIS2000]_*.pdf                                =
//= [JONE2006] Jones, Mark W., Baerentzen, J. Andreas and Sramek, Milos.    =
//=     "3D Distance Fields: A Survey of Techniques and Applications", IEEE =
//=     Transactions on Visualization and Computer Graphics 12(4), 2006.    =
//=     PDF: doc/references/[JONE2006]_*.pdf                                =
//= [HART1996a] Hart, John C. "Sphere Tracing: A Geometric Method for the   =
//=     Antialiased Ray Tracing of Implicit Surfaces", The Visual           =
//=     Computer 12, 1996.                                                  =
//=     PDF: doc/references/[HART1996a]_*.pdf                               =
//= [HANS2022] Hansson Soderlund, Herman, Evans, Alex and Akenine-Moller,   =
//=     Tomas. "Ray Tracing of Signed Distance Function Grids", Journal of  =
//=     Computer Graphics Techniques 11(3), 2022.                           =
//=     PDF: doc/references/[HANS2022]_*.pdf                                =

#ifndef __VOXEL_DISTANCE_FIELD__
#define __VOXEL_DISTANCE_FIELD__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class VoxelCellSurface;
class VoxelVolume;

/**
Signed distance of the filled voxels of a volume, sampled at the centers of the
voxels and interpolated between them, in the coordinates of the volume.

- The samples are a distance transform ([ROSE1966], section 4.2) of the volume,
  as a set of points that are inside or outside ([JONE2006], equation 9).
- Between samples the distance is interpolated by the trilinear function of
  each cell ([FRIS2000], section 3.3), and the normal is a mean of the
  gradients of the cells around ([HANS2022], section 3.2). So the
  surface passes half way between filled and empty neighbors, and the edges of
  the voxels are smoothed.

Departures from the papers:
- [ROSE1966] works on pictures and counts steps between neighbors, and the
  chamfer and vector transforms of [JONE2006], section 3.2, are approximate.
  These distances may exceed the Euclidean one, and a ray would cross the
  surface. This transform is exact: the squared distance is separable, so its
  minimum is found along one axis after another.
- The samples are in a regular grid and not in the octree of [FRIS2000].
- A layer of empty samples surrounds the volume, to close the surface.

It does not change after its construction: several threads can read it.
*/
class VoxelDistanceField {
  private:
    int size[3]; // Samples along each axis, with the empty layer
    double spacing[3];
    java::ArrayList<float> samples;
    double lipschitzConstant;
    bool empty;

    /** Position in a cell: its first sample and the weights of the next ones */
    struct CellPosition {
        int index[3];
        double fraction[3];
        double outside; // Distance from the point to the samples
    };

    Vector3Dd toGrid(const Vector3Dd& point) const;
    VoxelCellSurface cellAt(const int index[3]) const;
    CellPosition locate(const Vector3Dd& point) const;
    double sampleAt(int i, int j, int k) const { return samples.get(i + (long)size[0] * (j + (long)size[1] * k)); }
    static void minimizeAlong(java::ArrayList<double>& inoutSquares, long first, long stride, int count,
        double spacing, java::ArrayList<double>& line);
    void transform(java::ArrayList<double>& inoutSquares) const;
    double computeLipschitzConstant() const;

  public:
    explicit VoxelDistanceField(const VoxelVolume& volume);

    /** @return true if the volume has no filled voxel, and then no surface */
    bool isEmpty() const { return empty; }

    /** @return the number of samples along an axis, with the empty layer */
    int getSize(int axis) const { return size[axis]; }
    /** @return the distance between samples along an axis */
    double getSpacing(int axis) const { return spacing[axis]; }
    /** @return the samples, by x, y and z; none if the volume is empty */
    const java::ArrayList<float>& getSamples() const { return samples; }

    /** @return a bound of the length of the gradient of `fieldAt` */
    double getLipschitzConstant() const { return lipschitzConstant; }

    /** @return the interpolated samples; the surface is where they are zero */
    double fieldAt(const Vector3Dd& point) const;

    /** @return the gradient of the trilinear function of the cell of the point */
    Vector3Dd gradientAt(const Vector3Dd& point) const;

    /**
    The normal of [HANS2022], section 3.2, which is continuous across the cells:
    the mean of the unit gradients of the eight cells that are nearest to the
    point, each one evaluated at the point itself.
    @return a unit vector, or zero where there is no gradient
    */
    Vector3Dd normalAt(const Vector3Dd& point) const;

    /** @return true if the surface passes by the cell that starts in a sample */
    bool hasSurface(int i, int j, int k) const;

    /**
    The first change of side of a ray, solved in the cells that it crosses
    ([HANS2022], section 2, and see `VoxelCellSurface`). The cells without
    surface are jumped with the distance, as in the grid sphere tracing of
    section 4.1.1.

    Departure from the paper: the distances are not clamped, and those far
    from the surface tell it, so there is no hierarchy of grids.
    @param direction of any length
    @param nearT, farT part of the ray to search
    @param inside the side of the ray at `nearT`
    @param maximumCells how many cells may be visited
    @param outCells how many were visited
    @param outLastT where the search ended without a hit, if it was not the
    end of the ray; infinite otherwise
    @return the position in units of `direction`, or infinite
    */
    double firstCrossing(const Vector3Dd& origin, const Vector3Dd& direction, double nearT, double farT,
        bool inside, int maximumCells, int& outCells, double& outLastT) const;

    /**
    @return the distance to the surface or less, negative inside; infinite if
    there is no surface
    */
    double signedDistance(const Vector3Dd& point) const;

    /** @return size in bytes */
    int getSizeInBytes() const;
};

#endif
