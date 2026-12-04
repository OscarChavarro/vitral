package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation;

class BoundingBox2D
{
    final double minX;
    final double minY;
    final double maxX;
    final double maxY;

    BoundingBox2D(double minX, double minY, double maxX, double maxY)
    {
        this.minX = minX;
        this.minY = minY;
        this.maxX = maxX;
        this.maxY = maxY;
    }

    double width()
    {
        return maxX - minX;
    }

    double height()
    {
        return maxY - minY;
    }
}
