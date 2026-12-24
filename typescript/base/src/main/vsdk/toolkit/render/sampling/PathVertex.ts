import { ColorRgbMutable } from "../../common/color/ColorRgbMutable.js";
import { Vector3Dd } from "../../common/linealAlgebra/Vector3Dd.js";
import { PathRayType } from "./PathRayType.js";

/**
What a stochastic raytracer records of each vertex of a path, whatever its
scene and its materials are: directions, geometry factor, densities and the
scattering value. A renderer extends it with its own hit and materials.

Densities are measured over the area of the surfaces, except the ones named
as direction densities, which are measured over solid angle, as a BSDF
samples them.
*/
export class PathVertex {
    public inDirT: Vector3Dd = new Vector3Dd(); // Incoming direction, towards the surface
    public inDirF: Vector3Dd = new Vector3Dd(); // The same one, from the surface
    public normal: Vector3Dd = new Vector3Dd();

    public geometricFactor = 0; // Geometry factor from the previous vertex to this one
    public pdfFromPrev = 0; // Density of this vertex, sampled from the previous one
    public pdfFromNext = 0; // Density of this vertex, sampled from the next one
    public rrPdfFromNext = 0; // Survival probability of the roulette there: the
    // length of the path in that direction is not known beforehand
    public accumulatedRussianRouletteFactors = 0;

    public bsdfEval: ColorRgbMutable = new ColorRgbMutable();

    public usedComponents = 0; // Scattering components sampled at this vertex
    public accUsedComponents = 0; // The ones of all the previous vertices of the path

    public rayType: PathRayType = PathRayType.STARTS;
    public depth = 0; // The first vertex of a path has depth 0

    /**
    Converts a direction density to an area density
    @param cosine of the angle between the direction and the normal of the
    surface it reaches
    */
    public static areaDensity(directionDensity: number, cosine: number, squaredDistance: number): number {
        return (directionDensity * cosine) / squaredDistance;
    }

    /**
    Fills the geometry factor and the density of a vertex reached from the
    previous one
    @param cosineAtPrevious,cosineHere of the angles between the direction and
    each normal
    */
    public arrive(
        directionDensity: number,
        cosineAtPrevious: number,
        cosineHere: number,
        squaredDistance: number,
    ): void {
        this.geometricFactor = (cosineAtPrevious * cosineHere) / squaredDistance;
        this.pdfFromPrev = PathVertex.areaDensity(directionDensity, cosineHere, squaredDistance);
    }

    /**
    Area density of the previous vertex when this one samples it, from the
    density of the direction that goes back to it
    @param cosineHere of the angle between that direction and this normal
    */
    public previousAreaDensity(directionDensity: number, cosineHere: number): number {
        return (directionDensity * this.geometricFactor) / cosineHere;
    }
}
