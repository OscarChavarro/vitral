import { ColorRgbMutable } from "../../common/color/ColorRgbMutable.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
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
    private inDirT: Vector3Dd = new Vector3Dd(); // Incoming direction, towards the surface
    private inDirF: Vector3Dd = new Vector3Dd(); // The same one, from the surface
    private normal: Vector3Dd = new Vector3Dd();

    private geometricFactor = 0; // Geometry factor from the previous vertex to this one
    private pdfFromPrev = 0; // Density of this vertex, sampled from the previous one
    private pdfFromNext = 0; // Density of this vertex, sampled from the next one
    private rrPdfFromNext = 0; // Survival probability of the roulette there: the
    // length of the path in that direction is not known beforehand
    private accumulatedRussianRouletteFactors = 0;

    private bsdfEval: ColorRgbMutable = new ColorRgbMutable();

    private usedComponents = 0; // Scattering components sampled at this vertex
    private accUsedComponents = 0; // The ones of all the previous vertices of the path

    private rayType: PathRayType = PathRayType.STARTS;
    private depth = 0; // The first vertex of a path has depth 0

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

    public getInDirT(): Vector3Dd {
        return this.inDirT;
    }

    public setInDirT(value: Vector3Dd): void {
        this.inDirT = value;
    }

    public getInDirF(): Vector3Dd {
        return this.inDirF;
    }

    public setInDirF(value: Vector3Dd): void {
        this.inDirF = value;
    }

    public getNormal(): Vector3Dd {
        return this.normal;
    }

    public setNormal(value: Vector3Dd): void {
        this.normal = value;
    }

    public getGeometricFactor(): number {
        return this.geometricFactor;
    }

    public setGeometricFactor(value: number): void {
        this.geometricFactor = value;
    }

    public getPdfFromPrev(): number {
        return this.pdfFromPrev;
    }

    public setPdfFromPrev(value: number): void {
        this.pdfFromPrev = value;
    }

    public getPdfFromNext(): number {
        return this.pdfFromNext;
    }

    public setPdfFromNext(value: number): void {
        this.pdfFromNext = value;
    }

    public getRrPdfFromNext(): number {
        return this.rrPdfFromNext;
    }

    public setRrPdfFromNext(value: number): void {
        this.rrPdfFromNext = value;
    }

    public getAccumulatedRussianRouletteFactors(): number {
        return this.accumulatedRussianRouletteFactors;
    }

    public setAccumulatedRussianRouletteFactors(value: number): void {
        this.accumulatedRussianRouletteFactors = value;
    }

    public getBsdfEval(): ColorRgbMutable {
        return this.bsdfEval;
    }

    public setBsdfEval(value: ColorRgbMutable): void {
        this.bsdfEval = value;
    }

    public getUsedComponents(): number {
        return this.usedComponents;
    }

    public setUsedComponents(value: number): void {
        this.usedComponents = value;
    }

    public getAccUsedComponents(): number {
        return this.accUsedComponents;
    }

    public setAccUsedComponents(value: number): void {
        this.accUsedComponents = value;
    }

    public getRayType(): PathRayType {
        return this.rayType;
    }

    public setRayType(value: PathRayType): void {
        this.rayType = value;
    }

    public getDepth(): number {
        return this.depth;
    }

    public setDepth(value: number): void {
        this.depth = value;
    }
}
