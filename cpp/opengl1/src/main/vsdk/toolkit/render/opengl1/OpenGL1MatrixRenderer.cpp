#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/MatrixAxesPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MatrixRenderer.h"

/**
Draws the axes of a matrix (see `MatrixAxesPainter`).
*/
void OpenGL1MatrixRenderer::draw(const float* mvpColumnMajor16, const Matrix4x4d& A) {
    Gizmo3DDrawList lines;

    MatrixAxesPainter::paint(&lines, A);
    double mvpValues[4][4];
    int pos = 0;
    for ( int column = 0; column < 4; column++ ) {
        for ( int row = 0; row < 4; row++, pos++ ) {
            mvpValues[row][column] = mvpColumnMajor16[pos];
        }
    }
    Matrix4x4d mvp(mvpValues);
    OpenGL1LineRenderer::drawLineList(mvp, lines);
}

void OpenGL1MatrixRenderer::release() {
    OpenGL1LineRenderer::release();
}
