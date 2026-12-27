#ifndef FACE_EXCLUSIONS_GLSL
#define FACE_EXCLUSIONS_GLSL

// The faces that a query of planarFaceHierarchy.glsl or of
// planarFaceRayQueries.glsl ignores: by default up to three positions in the
// table of faces (-1 for none), the faces that a ray leaves. A program with
// other rule defines, before including those files, FACE_EXCLUSIONS (a type),
// NO_FACE_EXCLUSIONS (a value of it) and
//   bool faceExcluded(int face, FACE_EXCLUSIONS excluded)

#ifndef FACE_EXCLUSIONS
#define FACE_EXCLUSIONS ivec3
#define NO_FACE_EXCLUSIONS ivec3(-1)

bool faceExcluded(int face, ivec3 excluded)
{
    return face == excluded.x || face == excluded.y || face == excluded.z;
}
#endif

#endif
