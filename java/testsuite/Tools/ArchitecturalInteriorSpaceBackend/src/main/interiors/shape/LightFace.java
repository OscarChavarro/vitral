package interiors.shape;

import interiors.model.Environment;
import interiors.model.Light;
import interiors.planar.Point;
import interiors.rules.LightBody;
import interiors.rules.PlanOutline;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
A face of the box of a ceiling panel or of a lamp, or of what holds it.

@param corners counterclockwise from the air
*/
public record LightFace(Part part, List<Vector3Dd> corners)
{
    /** What a face is, with its name as a surface */
    public enum Part
    {
        EMISSION("emission"), SIDE("side"), TOP("top");

        private final String surface;

        Part(String surface)
        {
            this.surface = surface;
        }

        public String getSurface()
        {
            return surface;
        }
    }

    /**
    @param largestSize the faces are divided into pieces with sides of this length at most, in meters; 0 for any
    @return the faces of a light; none for the one of a window, which has no box
    */
    public static List<LightFace> listFaces(Environment environment, Light light, double largestSize)
    {
        List<LightFace> faces = new ArrayList<>();
        Optional<LightBody> body = LightBody.of(environment, light);
        if ( body.isEmpty() ) {
            return faces;
        }
        List<Vector3Dd> low = cornersOf(body.get().outline(), body.get().bottom());
        List<Vector3Dd> high = cornersOf(body.get().outline(), body.get().top());
        addPieces(faces, Part.EMISSION, List.of(low.get(0), low.get(3), low.get(2), low.get(1)), largestSize);
        addSides(faces, low, high, largestSize);
        addPieces(faces, Part.TOP, high, largestSize);
        for ( PlanOutline fitting : body.get().fittings() ) {
            List<Vector3Dd> top = cornersOf(fitting.outline(), fitting.top());
            addSides(faces, cornersOf(fitting.outline(), fitting.bottom()), top, largestSize);
            addPieces(faces, Part.TOP, top, largestSize);
        }
        return faces;
    }

    private static void addSides(List<LightFace> faces, List<Vector3Dd> low, List<Vector3Dd> high, double largestSize)
    {
        for ( int i = 0; i < 4; i++ ) {
            int next = (i + 1) % 4;
            addPieces(faces, Part.SIDE, List.of(low.get(i), low.get(next), high.get(next), high.get(i)), largestSize);
        }
    }

    private static List<Vector3Dd> cornersOf(List<Point> outline, double height)
    {
        return outline.stream().map(point -> new Vector3Dd(point.x(), point.y(), height)).toList();
    }

    private static void addPieces(List<LightFace> faces, Part part, List<Vector3Dd> rectangle, double largestSize)
    {
        Vector3Dd origin = rectangle.get(0);
        Vector3Dd sideU = rectangle.get(1).subtract(origin);
        Vector3Dd sideV = rectangle.get(3).subtract(origin);
        int countU = countOf(sideU.length(), largestSize);
        int countV = countOf(sideV.length(), largestSize);
        for ( int i = 0; i < countU; i++ ) {
            for ( int j = 0; j < countV; j++ ) {
                List<Vector3Dd> corners = new ArrayList<>();
                for ( int[] step : new int[][] {{i, j}, {i + 1, j}, {i + 1, j + 1}, {i, j + 1}} ) {
                    corners.add(origin.add(sideU.multiply((double)step[0] / countU))
                        .add(sideV.multiply((double)step[1] / countV)));
                }
                faces.add(new LightFace(part, corners));
            }
        }
    }

    private static int countOf(double length, double largestSize)
    {
        return largestSize == 0.0 ? 1 : Math.max(1, (int)Math.ceil(length / largestSize - 1.0e-6));
    }
}
