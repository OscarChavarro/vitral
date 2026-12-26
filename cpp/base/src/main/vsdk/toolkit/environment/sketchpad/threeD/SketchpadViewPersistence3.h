#ifndef __SKETCHPAD_VIEW_PERSISTENCE_3__
#define __SKETCHPAD_VIEW_PERSISTENCE_3__

#include "jackson/databind/JsonNode.h"

class SketchpadDocument;
class SketchpadViewSet3;

/**
The views of the pictures in space, for the `view` part of the files of
`SketchpadPersistence`. What is not in a file, or is wrong in it, takes its
default: the views are not part of the drawing.
*/
class SketchpadViewPersistence3 {
  public:
    static jackson::databind::JsonNode writeViewSet(const SketchpadViewSet3 &viewSet);
    /** @return an array with the views of each picture in space */
    static jackson::databind::JsonNode write(const SketchpadDocument &document);
    static void read(const jackson::databind::JsonNode &array, SketchpadDocument &outDocument);
};

#endif
