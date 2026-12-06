#include <math.h>
#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/fixtures/OpenGL1SimpleCorridorSample.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
OpenGL1SimpleCorridorSample::OpenGL1SimpleCorridorSample()
    : corridor(), initialized(FALSE), displayListId(0), vertexCount(0) {
}

OpenGL1SimpleCorridorSample::~OpenGL1SimpleCorridorSample() {
    if (initialized) {
        dispose();
    }
}

/**
Compiles the tiles, with their vertex colors, in a display list.
*/
void OpenGL1SimpleCorridorSample::initialize() {
    ArrayList<float> positions;
    ArrayList<float> colors;

    buildGeometry(positions, colors);

    displayListId = glGenLists(1);
    if (displayListId == 0) {
        fprintf(stderr, "Error: Failed to create display list\n");
        return;
    }

    vertexCount = positions.size() / 3;
    glNewList(displayListId, GL_COMPILE);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, ArrayListStorage<float>::data(positions));
    glColorPointer(3, GL_FLOAT, 0, ArrayListStorage<float>::data(colors));
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glEndList();

    initialized = TRUE;
}

void OpenGL1SimpleCorridorSample::drawGL(const float* mvpColumnMajor16, const Matrix4x4d& modelViewProjection) {
    if (!initialized) {
        initialize();
    }
    if (displayListId == 0) {
        return;
    }
    (void)modelViewProjection;

    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadMatrixf(mvpColumnMajor16);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glCallList(displayListId);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glPopAttrib();
    glEnable(GL_CULL_FACE);
}

void OpenGL1SimpleCorridorSample::dispose() {
    if (displayListId != 0) {
        glDeleteLists(displayListId, 1);
        displayListId = 0;
    }
    initialized = FALSE;
    vertexCount = 0;
}

/**
Fills the positions and the RGB colors of the triangles of the corridor
(see `SimpleCorridorSample::paint`).
*/
void OpenGL1SimpleCorridorSample::buildGeometry(ArrayList<float>& positions, ArrayList<float>& colors) {
    Gizmo3DDrawList list;

    corridor.paint(&list);
    for (long i = 0; i < list.getPrimitives().size(); i++) {
        const Gizmo3DDrawList::Primitive& p = list.getPrimitives().get(i);
        positions.addAll(p.buildPositions());
        colors.addAll(p.buildRgbColors());
    }
}
