package interiors.store;

import interiors.shape.BuildingMesh;

/**
@param revision the one that was drawn
@param failure null when there is a mesh
*/
public record MeshState(String name, long revision, BuildingMesh mesh, MeshFailure failure)
{
}
