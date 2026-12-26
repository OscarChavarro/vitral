#ifndef __SKETCHPAD_PERSISTENCE__
#define __SKETCHPAD_PERSISTENCE__

#include "jackson/databind/JsonNode.h"
#include "java/lang/String.h"

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"

class SketchpadDisplayFile;
class SketchpadDocument;
class SketchpadEntity;
class SketchpadModel;

/**
Drawings as JSON text. The ids, the order of everything and the numbers are
the same after a save and a load. The model and the view are separate parts.
*/
class SketchpadPersistence {
  public:
    static const int FORMAT_VERSION = 1;

    static jackson::databind::JsonNode writeEntity(const SketchpadEntity &entity);
    static jackson::databind::JsonNode writeModel(const SketchpadModel &model);
    /** Model, view and mode */
    static jackson::databind::JsonNode writeDocument(const SketchpadDocument &document);

    /** The model does not change if the tree is wrong */
    static SketchpadResult readModel(const jackson::databind::JsonNode &tree, SketchpadModel &outModel);
    /** The document does not change if the tree is wrong */
    static SketchpadResult readDocument(const jackson::databind::JsonNode &tree, SketchpadDocument &outDocument);

    static SketchpadResult saveDocument(SketchpadDocument &document, const java::String &fileName);
    static SketchpadResult loadDocument(const java::String &fileName, SketchpadDocument &outDocument);

    /** Writes a text in a file that is complete or is not changed */
    static SketchpadResult writeFile(const java::String &fileName, const java::String &text);
    static SketchpadResult readTree(const java::String &fileName, jackson::databind::JsonNode &outTree);

    /**
    @return a SVG drawing with a group for each class of stroke, of the size
    of the scope: 7 inches
    */
    static java::String toSvg(const SketchpadDisplayFile &file);
};

#endif
