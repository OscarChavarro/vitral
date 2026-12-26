#ifndef __SKETCHPAD_CAPTURE_IMAGE__
#define __SKETCHPAD_CAPTURE_IMAGE__

namespace java {
class OutputStream;
}
class SketchpadDisplayFile;

/**
A picture of the scope made in software, equal for all the outputs.
*/
class SketchpadCaptureImage {
  public:
    /**
    @param size pixels of each side
    @return false if the image could not be made
    */
    static bool writePng(const SketchpadDisplayFile &file, int size, java::OutputStream &outStream);
};

#endif
