#include <chrono>
#include <cmath>

#include "java/util/ArrayList.txx"

#include "calligraphic/HiddenLineDisplayFileBuilder.h"
#include "model/PolyhedralScene.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"
#include "vsdk/toolkit/render/hiddenLine/ParallelHiddenLineRenderer.h"

const float HiddenLineDisplayFileBuilder::CONTOUR_INTENSITY = 1.0f;
const float HiddenLineDisplayFileBuilder::NON_CONTOUR_INTENSITY = 0.8f;
const float HiddenLineDisplayFileBuilder::HIDDEN_INTENSITY = 0.4f;

HiddenLineDisplayFileBuilder::HiddenLineDisplayFileBuilder()
    : parallelRenderer(new ParallelHiddenLineRenderer())
{
}

HiddenLineDisplayFileBuilder::~HiddenLineDisplayFileBuilder()
{
    delete parallelRenderer;
}

void
HiddenLineDisplayFileBuilder::setNumberOfThreads(int numberOfThreads)
{
    delete parallelRenderer;
    parallelRenderer = nullptr;
    if (numberOfThreads <= 0) {
        parallelRenderer = new ParallelHiddenLineRenderer();
    }
    else if (numberOfThreads > 1) {
        parallelRenderer = new ParallelHiddenLineRenderer(numberOfThreads);
    }
}

int
HiddenLineDisplayFileBuilder::getNumberOfThreads() const
{
    return parallelRenderer != nullptr ? parallelRenderer->getNumberOfThreads()
                                       : 1;
}

double
HiddenLineDisplayFileBuilder::buildLines(PolyhedralScene &scene,
    const Camera &camera, bool includeHidden, double aspectRatio,
    double dashLength, java::ArrayList<BeamLine> &outLines)
{
    Calligraphic2DBuffer visibleContour;
    Calligraphic2DBuffer visibleNonContour;
    Calligraphic2DBuffer hidden;
    const std::chrono::steady_clock::time_point start =
        std::chrono::steady_clock::now();
    if (parallelRenderer != nullptr) {
        parallelRenderer->executeAppelAlgorithm(scene.getBodies(), &camera,
            &visibleContour, &visibleNonContour, &hidden);
    }
    else {
        HiddenLineRenderer::executeAppelAlgorithm(scene.getBodies(), &camera,
            &visibleContour, &visibleNonContour, &hidden);
    }
    const double milliseconds = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - start).count();

    outLines.clear();
    appendLines(visibleContour, CONTOUR_INTENSITY, outLines);
    appendLines(visibleNonContour, NON_CONTOUR_INTENSITY, outLines);
    if (includeHidden) {
        appendDashedLines(hidden, HIDDEN_INTENSITY, aspectRatio, dashLength,
            outLines);
    }
    return milliseconds;
}

void
HiddenLineDisplayFileBuilder::appendLines(const Calligraphic2DBuffer &lines,
    float intensity, java::ArrayList<BeamLine> &outLines)
{
    for (int i = 0; i < lines.getNumLines(); i++) {
        double x0;
        double y0;
        double x1;
        double y1;
        if (lines.get2DLine(i, x0, y0, x1, y1)) {
            outLines.add(BeamLine(x0, y0, x1, y1, intensity));
        }
    }
}

void
HiddenLineDisplayFileBuilder::appendDashedLines(
    const Calligraphic2DBuffer &lines, float intensity, double aspectRatio,
    double dashLength, java::ArrayList<BeamLine> &outLines)
{
    for (int i = 0; i < lines.getNumLines(); i++) {
        double x0;
        double y0;
        double x1;
        double y1;
        if (!lines.get2DLine(i, x0, y0, x1, y1)) {
            continue;
        }
        const double dx = (x1 - x0) * aspectRatio;
        const double dy = y1 - y0;
        const double length = std::sqrt(dx * dx + dy * dy);
        // A dash, then a gap of the same length
        const int periods = static_cast<int>(length / (2.0 * dashLength));
        if (periods < 1) {
            outLines.add(BeamLine(x0, y0, x1, y1, intensity));
            continue;
        }
        const double step = 1.0 / (2.0 * periods + 1.0);
        for (int k = 0; k <= periods; k++) {
            const double a = 2.0 * k * step;
            const double b = a + step;
            outLines.add(BeamLine(x0 + (x1 - x0) * a, y0 + (y1 - y0) * a,
                x0 + (x1 - x0) * b, y0 + (y1 - y0) * b, intensity));
        }
    }
}
