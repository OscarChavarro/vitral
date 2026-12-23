package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

import vsdk.toolkit.common.color.ColorRgb;

/**
The radiometric summary of the faces of a solve that the solver takes as
reference: the total area of the faces, the maximum self-emitted radiance and
power of a face (the references of the refinement thresholds), and an
estimate of the average radiance of the scene (the initial and ambient
radiance). An input given by the host, either its own summary of the scene or
the one of fromFaces.

Value: immutable.
*/
public final class GalerkinRadiometry {
    private final double totalArea;
    private final ColorRgb maxSelfEmittedRadiance;
    private final ColorRgb maxSelfEmittedPower;
    private final ColorRgb estimatedAverageRadiance;

    /** The summary of no faces: all values zero */
    public GalerkinRadiometry() {
        this(0.0, new ColorRgb(0.0, 0.0, 0.0), new ColorRgb(0.0, 0.0, 0.0), new ColorRgb(0.0, 0.0, 0.0));
    }

    public GalerkinRadiometry(
        double inTotalArea,
        ColorRgb inMaxSelfEmittedRadiance,
        ColorRgb inMaxSelfEmittedPower,
        ColorRgb inEstimatedAverageRadiance)
    {
        totalArea = inTotalArea;
        maxSelfEmittedRadiance = inMaxSelfEmittedRadiance;
        maxSelfEmittedPower = inMaxSelfEmittedPower;
        estimatedAverageRadiance = inEstimatedAverageRadiance;
    }

    /**
    The summary of the faces of the table in a closed scene of diffuse faces
    without background radiation. The average radiance is estimated as the
    emitted power spread over the whole area, divided by the average
    absorption: (sum A Ed / (pi sum A)) / (1 - sum A rho / sum A), per channel
    */
    public static GalerkinRadiometry fromFaces(GalerkinFaceTable faces) {
        double area = 0.0;
        double[] power = {0.0, 0.0, 0.0};
        double[] reflectivity = {0.0, 0.0, 0.0};
        ColorRgb maxRadiance = new ColorRgb(0.0, 0.0, 0.0);
        ColorRgb maxPower = new ColorRgb(0.0, 0.0, 0.0);
        for ( int k = 0; k < faces.getNumberOfOrderedFaces(); k++ ) {
            final int face = faces.getFaceInOrder(k);
            final double faceArea = faces.getFace(face).getArea();
            final ColorRgb ed = faces.isLightSource(face) ? faces.getEd(face) : new ColorRgb(0.0, 0.0, 0.0);
            final ColorRgb rd = faces.getRd(face);
            final ColorRgb facePower = new ColorRgb(faceArea * ed.getR(), faceArea * ed.getG(), faceArea * ed.getB());
            area += faceArea;
            power[0] += facePower.getR();
            power[1] += facePower.getG();
            power[2] += facePower.getB();
            reflectivity[0] += faceArea * rd.getR();
            reflectivity[1] += faceArea * rd.getG();
            reflectivity[2] += faceArea * rd.getB();
            maxRadiance = ed.multiply(1.0 / Math.PI).maximum(maxRadiance);
            maxPower = facePower.maximum(maxPower);
        }
        if ( area <= 0.0 ) {
            return new GalerkinRadiometry();
        }
        final ColorRgb averageAbsorption = new ColorRgb(
            1.0 - reflectivity[0] / area, 1.0 - reflectivity[1] / area, 1.0 - reflectivity[2] / area);
        final ColorRgb averageRadiance = new ColorRgb(power[0], power[1], power[2])
            .scaleInverse(Math.PI * area).divide(averageAbsorption);
        return new GalerkinRadiometry(area, maxRadiance, maxPower, averageRadiance);
    }

    public double getTotalArea() {
        return totalArea;
    }

    public ColorRgb getMaxSelfEmittedRadiance() {
        return maxSelfEmittedRadiance;
    }

    public ColorRgb getMaxSelfEmittedPower() {
        return maxSelfEmittedPower;
    }

    public ColorRgb getEstimatedAverageRadiance() {
        return estimatedAverageRadiance;
    }
}
