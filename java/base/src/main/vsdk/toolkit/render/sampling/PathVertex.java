package vsdk.toolkit.render.sampling;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
What a stochastic raytracer records of each vertex of a path, whatever its
scene and its materials are: directions, geometry factor, densities and the
scattering value. A renderer extends it with its own hit and materials.

Densities are measured over the area of the surfaces, except the ones named
as direction densities, which are measured over solid angle, as a BSDF
samples them.
*/
public class PathVertex {
    private Vector3Dd inDirT; // Incoming direction, towards the surface
    private Vector3Dd inDirF; // The same one, from the surface
    private Vector3Dd normal;

    private double geometricFactor; // Geometry factor from the previous vertex to this one
    private double pdfFromPrev; // Density of this vertex, sampled from the previous one
    private double pdfFromNext; // Density of this vertex, sampled from the next one
    private double rrPdfFromNext; // Survival probability of the roulette there: the
    // length of the path in that direction is not known beforehand
    private double accumulatedRussianRouletteFactors;

    private ColorRgb bsdfEval;

    private int usedComponents; // Scattering components sampled at this vertex
    private int accUsedComponents; // The ones of all the previous vertices of the path

    private PathRayType rayType;
    private int depth; // The first vertex of a path has depth 0

    public PathVertex()
    {
        inDirT = new Vector3Dd();
        inDirF = new Vector3Dd();
        normal = new Vector3Dd();
        geometricFactor = 0.0;
        pdfFromPrev = 0.0;
        pdfFromNext = 0.0;
        rrPdfFromNext = 0.0;
        accumulatedRussianRouletteFactors = 0.0;
        bsdfEval = new ColorRgb();
        usedComponents = 0;
        accUsedComponents = 0;
        rayType = PathRayType.STARTS;
        depth = 0;
    }

    /**
    Converts a direction density to an area density
    @param cosine of the angle between the direction and the normal of the
    surface it reaches
    */
    public static double areaDensity(double directionDensity, double cosine, double squaredDistance)
    {
        return directionDensity * cosine / squaredDistance;
    }

    /**
    Fills the geometry factor and the density of a vertex reached from the
    previous one
    @param cosineAtPrevious of the angle between the direction and the normal
    of the previous vertex
    @param cosineHere of the angle between the direction and this normal
    */
    public void arrive(double directionDensity, double cosineAtPrevious, double cosineHere, double squaredDistance)
    {
        geometricFactor = cosineAtPrevious * cosineHere / squaredDistance;
        pdfFromPrev = areaDensity(directionDensity, cosineHere, squaredDistance);
    }

    /**
    Area density of the previous vertex when this one samples it, from the
    density of the direction that goes back to it
    @param cosineHere of the angle between that direction and this normal
    */
    public double previousAreaDensity(double directionDensity, double cosineHere)
    {
        return directionDensity * geometricFactor / cosineHere;
    }

    public Vector3Dd getInDirT()
    {
        return inDirT;
    }

    public void setInDirT(Vector3Dd value)
    {
        inDirT = value;
    }

    public Vector3Dd getInDirF()
    {
        return inDirF;
    }

    public void setInDirF(Vector3Dd value)
    {
        inDirF = value;
    }

    public Vector3Dd getNormal()
    {
        return normal;
    }

    public void setNormal(Vector3Dd value)
    {
        normal = value;
    }

    public double getGeometricFactor()
    {
        return geometricFactor;
    }

    public void setGeometricFactor(double value)
    {
        geometricFactor = value;
    }

    public double getPdfFromPrev()
    {
        return pdfFromPrev;
    }

    public void setPdfFromPrev(double value)
    {
        pdfFromPrev = value;
    }

    public double getPdfFromNext()
    {
        return pdfFromNext;
    }

    public void setPdfFromNext(double value)
    {
        pdfFromNext = value;
    }

    public double getRrPdfFromNext()
    {
        return rrPdfFromNext;
    }

    public void setRrPdfFromNext(double value)
    {
        rrPdfFromNext = value;
    }

    public double getAccumulatedRussianRouletteFactors()
    {
        return accumulatedRussianRouletteFactors;
    }

    public void setAccumulatedRussianRouletteFactors(double value)
    {
        accumulatedRussianRouletteFactors = value;
    }

    public ColorRgb getBsdfEval()
    {
        return bsdfEval;
    }

    public void setBsdfEval(ColorRgb value)
    {
        bsdfEval = value;
    }

    public int getUsedComponents()
    {
        return usedComponents;
    }

    public void setUsedComponents(int value)
    {
        usedComponents = value;
    }

    public int getAccUsedComponents()
    {
        return accUsedComponents;
    }

    public void setAccUsedComponents(int value)
    {
        accUsedComponents = value;
    }

    public PathRayType getRayType()
    {
        return rayType;
    }

    public void setRayType(PathRayType value)
    {
        rayType = value;
    }

    public int getDepth()
    {
        return depth;
    }

    public void setDepth(int value)
    {
        depth = value;
    }
}
