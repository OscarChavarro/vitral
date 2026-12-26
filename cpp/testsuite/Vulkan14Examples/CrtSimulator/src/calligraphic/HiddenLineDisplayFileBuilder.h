#ifndef __HIDDEN_LINE_DISPLAY_FILE_BUILDER__
#define __HIDDEN_LINE_DISPLAY_FILE_BUILDER__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/media/crt/BeamLine.h"

class Calligraphic2DBuffer;
class Camera;
class ParallelHiddenLineRenderer;
class PolyhedralScene;

/**
Host side of the picture: Appel's hidden line algorithm
(`HiddenLineRenderer::executeAppelAlgorithm`) over the scene, seen by the
camera, gives three `Calligraphic2DBuffer` (visible contour, visible non
contour and hidden lines); they become beam lines with an intensity each
(z axis modulation), and the hidden ones, when requested, are dashed as in
the hidden line drawings of the time.

Appel's algorithm runs on several threads (`ParallelHiddenLineRenderer`,
same lines in the same order as the serial renderer); its threads are created
once and reused by every picture. With one thread the serial
`HiddenLineRenderer` is used.
*/
class HiddenLineDisplayFileBuilder {
  public:
    static const float CONTOUR_INTENSITY;
    static const float NON_CONTOUR_INTENSITY;
    static const float HIDDEN_INTENSITY;

    HiddenLineDisplayFileBuilder();
    ~HiddenLineDisplayFileBuilder();

    /**
    @param numberOfThreads threads of Appel's algorithm: 0 for one per
    processor, 1 for the serial renderer
    */
    void setNumberOfThreads(int numberOfThreads);

    /** @return threads Appel's algorithm runs on (1: serial) */
    int getNumberOfThreads() const;

    /**
    @param camera with its viewport set to the aspect of the tube face
    @param dashLength hidden line dash length, half screen heights
    @return milliseconds taken by Appel's algorithm
    */
    double buildLines(PolyhedralScene &scene, const Camera &camera,
        bool includeHidden, double aspectRatio, double dashLength,
        java::ArrayList<BeamLine> &outLines);

  private:
    // Owns the threads of the parallel renderer
    HiddenLineDisplayFileBuilder(const HiddenLineDisplayFileBuilder &other);
    HiddenLineDisplayFileBuilder &operator=(
        const HiddenLineDisplayFileBuilder &other);

    /** Null for the serial renderer */
    ParallelHiddenLineRenderer *parallelRenderer;

    static void appendLines(const Calligraphic2DBuffer &lines, float intensity,
        java::ArrayList<BeamLine> &outLines);
    static void appendDashedLines(const Calligraphic2DBuffer &lines,
        float intensity, double aspectRatio, double dashLength,
        java::ArrayList<BeamLine> &outLines);
};

#endif
