package interiors.server;

import interiors.planar.WallSegment;
import interiors.rules.PlanOutline;
import interiors.shape.BuildingMesh;
import java.util.List;

record MeshAnswer(String name, long revision, List<Double> points, List<BuildingMesh.Surface> surfaces,
    List<WallSegment> walls, List<PlanOutline> openings)
{
}
