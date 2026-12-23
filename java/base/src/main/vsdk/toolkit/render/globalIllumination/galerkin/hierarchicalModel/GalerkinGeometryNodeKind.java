package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

/**
The kind of a node of the GalerkinGeometryTable, which says how a visibility
test visits it:
- AGGREGATE: a group of other nodes; the ray is tested against its bounding
  box (when bounded) before its children
- FACE_SET: a list of faces; the ray is tested against its bounding box (when
  bounded) before its faces
- MESH: a list of faces, whose faces are tested directly, without a test
  against the bounding box
*/
public enum GalerkinGeometryNodeKind {
    AGGREGATE,
    FACE_SET,
    MESH
}
