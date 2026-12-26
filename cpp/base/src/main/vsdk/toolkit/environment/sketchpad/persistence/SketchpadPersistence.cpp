#include <cmath>
#include <cstdio>

#include "jackson/databind/ObjectMapper.h"
#include "java/io/IOException.h"
#include "java/lang/StringBuilder.h"
#include "java/nio/file/Files.h"
#include "java/nio/file/Path.h"
#include "java/nio/file/StandardCopyOption.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayFile.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadDocument.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadViewPersistence3.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"

using jackson::databind::JsonNode;
typedef SketchpadEntityKind K;

static const char *const FORMAT = "vitral-sketchpad";
static const int LEDGER_VERSION = 1;
// More than any drawing needs: a wrong file must not take all the memory
static const long MAXIMUM_ID = 4000000;
static const char *const VISIBILITIES[] = {"visible", "construction", "hidden"};

static SketchpadResult
wrong(const java::String &message)
{
    return SketchpadResult::failure(SketchpadResult::INPUT_OUTPUT, message);
}

static JsonNode
writeIds(const java::ArrayList<int> &ids)
{
    JsonNode array = JsonNode::newArray();
    for ( long i = 0; i < ids.size(); i++ ) {
        array.add(JsonNode::newIntegralNumber(ids.get(i)));
    }
    return array;
}

JsonNode
SketchpadPersistence::writeEntity(const SketchpadEntity &entity)
{
    JsonNode node = JsonNode::newObject();
    node.put("id", JsonNode::newIntegralNumber(entity.getId()));
    node.put("kind", JsonNode::newString(K::getName(entity.getKind())));
    if ( entity.getReferences().size() > 0 ) {
        node.put("references", writeIds(entity.getReferences()));
    }
    if ( entity.getDependents().size() > 0 ) {
        node.put("dependents", writeIds(entity.getDependents()));
    }
    if ( entity.getValueCount() > 0 ) {
        JsonNode values = JsonNode::newArray();
        for ( int i = 0; i < entity.getValueCount(); i++ ) {
            values.add(JsonNode::newNumber(entity.getValue(i)));
        }
        node.put("values", values);
    }
    if ( entity.getVisibility() != SketchpadVisibility::VISIBLE ) {
        node.put("visibility", JsonNode::newString(VISIBILITIES[entity.getVisibility()]));
    }
    if ( entity.isFixed() ) {
        node.put("fixed", JsonNode::newBoolean(true));
    }
    if ( entity.isDesignated() ) {
        node.put("designated", JsonNode::newBoolean(true));
    }
    if ( entity.isAutomatic() ) {
        node.put("automatic", JsonNode::newBoolean(true));
    }
    if ( entity.isExternal() ) {
        node.put("external", JsonNode::newBoolean(true));
    }
    if ( entity.getMasterPictureId() != 0 ) {
        node.put("master", JsonNode::newIntegralNumber(entity.getMasterPictureId()));
    }
    if ( entity.getKind() == K::ARC ) {
        node.put("sweep", JsonNode::newNumber(entity.getSweep()));
        node.put("radius", JsonNode::newNumber(entity.getRadius()));
    }
    if ( entity.getKind() == K::TEXT ) {
        node.put("text", JsonNode::newString(entity.getText()));
    }
    if ( entity.getKind() == K::CONSTRAINT ) {
        node.put("type", JsonNode::newString(SketchpadConstraintCatalog::get(entity.getConstraintType()).nameRef));
        node.put("variation", JsonNode::newIntegralNumber(entity.getVariation()));
        node.put("referenceOnly", JsonNode::newIntegralNumber(entity.getReferenceOnlyMask()));
        node.put("snapshot", JsonNode::newNumber(entity.getSnapshotLength()));
    }
    return node;
}

JsonNode
SketchpadPersistence::writeModel(const SketchpadModel &model)
{
    JsonNode tree = JsonNode::newObject();
    tree.put("nextId", JsonNode::newIntegralNumber(model.getIdLimit()));
    JsonNode pictures = JsonNode::newArray();
    const java::ArrayList<int> ids = model.getPictureIds();
    for ( long i = 0; i < ids.size(); i++ ) {
        const SketchpadPicture &picture = *model.getPicture(ids.get(i));
        JsonNode node = JsonNode::newObject();
        node.put("id", JsonNode::newIntegralNumber(picture.getId()));
        node.put("name", JsonNode::newString(picture.getName()));
        if ( picture.isThreeDimensional() ) {
            node.put("threeDimensional", JsonNode::newBoolean(true));
        }
        node.put("naturalSize", JsonNode::newNumber(picture.getNaturalSize()));
        node.put("attachers", writeIds(picture.getAttachers()));
        JsonNode entities = JsonNode::newArray();
        for ( long j = 0; j < picture.getEntities().size(); j++ ) {
            entities.add(writeEntity(*model.get(picture.getEntities().get(j))));
        }
        node.put("entities", entities);
        pictures.add(node);
    }
    tree.put("pictures", pictures);
    return tree;
}

JsonNode
SketchpadPersistence::writeDocument(const SketchpadDocument &document)
{
    JsonNode tree = JsonNode::newObject();
    tree.put("format", JsonNode::newString(FORMAT));
    tree.put("version", JsonNode::newIntegralNumber(FORMAT_VERSION));
    tree.put("ledger", JsonNode::newIntegralNumber(LEDGER_VERSION));
    tree.put("mode", JsonNode::newString(SketchpadMode::getName(document.getMode())));
    tree.put("model", writeModel(document.getModel()));
    JsonNode view = JsonNode::newObject();
    view.put("picture", JsonNode::newIntegralNumber(document.getCurrentPictureId()));
    view.put("solving", JsonNode::newBoolean(document.isSolving()));
    const SketchpadDisplayOptions &options = document.getDisplayOptions();
    view.put("showConstraints", JsonNode::newBoolean(options.isShowingConstraints()));
    view.put("showConstruction", JsonNode::newBoolean(options.isShowingConstruction()));
    view.put("expandInstances", JsonNode::newBoolean(options.isExpandingInstances()));
    JsonNode windows = JsonNode::newArray();
    const java::ArrayList<int> ids = document.getModel().getPictureIds();
    for ( long i = 0; i < ids.size(); i++ ) {
        const SketchpadWindow &window = document.getWindow(ids.get(i));
        JsonNode node = JsonNode::newObject();
        node.put("picture", JsonNode::newIntegralNumber(ids.get(i)));
        node.put("x", JsonNode::newNumber(window.getCenterX()));
        node.put("y", JsonNode::newNumber(window.getCenterY()));
        node.put("halfSize", JsonNode::newNumber(window.getHalfSize()));
        windows.add(node);
    }
    view.put("windows", windows);
    const JsonNode spaces = SketchpadViewPersistence3::write(document);
    if ( spaces.size() > 0 ) {
        view.put("views3", spaces);
    }
    tree.put("view", view);
    return tree;
}

static bool
readIds(const JsonNode &array, java::ArrayList<int> &outIds)
{
    if ( array.isMissingNode() ) {
        return true;
    }
    if ( !array.isArray() ) {
        return false;
    }
    for ( long i = 0; i < array.size(); i++ ) {
        if ( !array.path(i).isIntegralNumber() ) {
            return false;
        }
        outIds.add(array.path(i).asInt());
    }
    return true;
}

static SketchpadResult
readEntity(const JsonNode &node, int pictureId, SketchpadEntity &outEntity)
{
    const double id = node.path("id").asDouble(-1.0);
    const K::Value kind = K::fromName(node.path("kind").asText().c_str());
    if ( !(id > 0.0 && id < MAXIMUM_ID) || kind == K::NONE ) {
        return wrong(java::String("an entity has a wrong id or kind: ") + node.path("id").asText());
    }
    SketchpadEntity entity(static_cast<int>(id), kind, pictureId);
    const JsonNode &values = node.path("values");
    if ( values.size() != entity.getValueCount() ||
        !readIds(node.path("references"), entity.getReferences()) ||
        !readIds(node.path("dependents"), entity.getDependents()) ) {
        return wrong(java::String::format("entity %d is not complete", entity.getId()));
    }
    for ( int i = 0; i < entity.getValueCount(); i++ ) {
        const double value = values.path(i).asDouble(NAN);
        if ( !std::isfinite(value) ) {
            return wrong(java::String::format("entity %d has a value that is not a number", entity.getId()));
        }
        entity.setValue(i, value);
    }
    const java::String visibility = node.path("visibility").asText("visible");
    for ( int i = 0; i < 3; i++ ) {
        if ( visibility.equals(VISIBILITIES[i]) ) {
            entity.setVisibility(static_cast<SketchpadVisibility::Value>(i));
        }
    }
    entity.setFixed(node.path("fixed").asBoolean());
    entity.setDesignated(node.path("designated").asBoolean());
    entity.setAutomatic(node.path("automatic").asBoolean());
    entity.setExternal(node.path("external").asBoolean());
    entity.setMasterPictureId(node.path("master").asInt());
    entity.setSweep(node.path("sweep").asDouble());
    entity.setRadius(node.path("radius").asDouble());
    entity.setText(node.path("text").asText(""));
    if ( kind == K::CONSTRAINT ) {
        const int type = SketchpadConstraintCatalog::find(node.path("type").asText().c_str());
        const int variation = node.path("variation").asInt();
        if ( type < 0 || variation < -1 || variation >= SketchpadConstraintCatalog::get(type).variationCount ) {
            return wrong(java::String::format("constraint %d has an unknown type or variation", entity.getId()));
        }
        entity.setConstraintType(type);
        entity.setVariation(variation);
        entity.setReferenceOnlyMask(node.path("referenceOnly").asInt());
        entity.setSnapshotLength(node.path("snapshot").asDouble());
    }
    outEntity = entity;
    return SketchpadResult::success();
}

// Every kind has the references that the rest of the program expects
static bool
hasGoodReferences(const SketchpadModel &model, const SketchpadEntity &entity)
{
    const java::ArrayList<int> &references = entity.getReferences();
    long count = 0;
    K::Value kind = K::NONE;
    switch ( entity.getKind() ) {
      case K::LINE:
        count = 2;
        kind = K::POINT;
        break;
      case K::ARC:
        count = 3;
        kind = K::POINT;
        break;
      case K::DIGITS:
        count = 1;
        kind = K::SCALAR;
        break;
      case K::LINE3:
        count = 2;
        kind = K::POINT3;
        break;
      case K::FACE3:
        count = references.size() < 3 ? 3 : references.size();
        kind = K::POINT3;
        break;
      case K::SOLID3:
        count = references.size();
        kind = K::FACE3;
        break;
      case K::CONSTRAINT:
        count = SketchpadConstraintCatalog::getReferenceCount(entity.getConstraintType());
        break;
      default:
        break;
    }
    if ( references.size() != count ) {
        return false;
    }
    for ( long i = 0; i < count; i++ ) {
        const SketchpadEntity *referencedRef = model.get(references.get(i));
        if ( referencedRef == nullptr ) {
            return false;
        }
        const K::Value found = referencedRef->getKind();
        if ( kind != K::NONE ? found != kind : (found != K::DUMMY &&
            !SketchpadConstraintCatalog::accepts(entity.getConstraintType(), static_cast<int>(i), found)) ) {
            return false;
        }
        const bool inMaster = i == 2 && entity.getKind() == K::CONSTRAINT &&
            (entity.getConstraintType() == SketchpadConstraintType::INSTANCE_POINT ||
                entity.getConstraintType() == SketchpadConstraintType::INSTANCE_POINT3);
        if ( !inMaster && referencedRef->getPictureId() != entity.getPictureId() ) {
            return false;
        }
    }
    return true;
}

SketchpadResult
SketchpadPersistence::readModel(const JsonNode &tree, SketchpadModel &outModel)
{
    SketchpadModel model;
    const JsonNode &pictures = tree.path("pictures");
    const double nextId = tree.path("nextId").asDouble();
    if ( !pictures.isArray() || pictures.size() == 0 || !(nextId >= 0.0 && nextId < MAXIMUM_ID) ) {
        return wrong("the file has no pictures");
    }
    for ( long i = 0; i < pictures.size(); i++ ) {
        const JsonNode &node = pictures.path(i);
        const double id = node.path("id").asDouble();
        if ( !(id >= 1.0 && id < MAXIMUM_ID) ) {
            return wrong("a picture has a wrong id");
        }
        SketchpadPicture picture(static_cast<int>(id), node.path("name").asText(""),
            node.path("threeDimensional").asBoolean());
        picture.setNaturalSize(node.path("naturalSize").asDouble());
        if ( !model.restorePicture(picture) ) {
            return wrong("two pictures have the same id");
        }
    }
    for ( long i = 0; i < pictures.size(); i++ ) {
        const JsonNode &node = pictures.path(i);
        const int pictureId = node.path("id").asInt();
        const JsonNode &entities = node.path("entities");
        for ( long j = 0; j < entities.size(); j++ ) {
            SketchpadEntity entity;
            const SketchpadResult result = readEntity(entities.path(j), pictureId, entity);
            if ( !result.isOk() ) {
                return result;
            }
            if ( K::is3D(entity.getKind()) != model.getPicture(pictureId)->isThreeDimensional() &&
                entity.getKind() != K::CONSTRAINT && entity.getKind() != K::SCALAR ) {
                return wrong(java::String::format("entity %d is of other dimension", entity.getId()));
            }
            if ( !model.restoreEntity(entity) ) {
                return wrong(java::String::format("entity %d is repeated", entity.getId()));
            }
            model.getPicture(pictureId)->getEntities().add(entity.getId());
        }
        if ( !readIds(node.path("attachers"), model.getPicture(pictureId)->getAttachers()) ) {
            return wrong("the attachers are wrong");
        }
    }
    for ( int id = 1; id < model.getIdLimit(); id++ ) {
        const SketchpadEntity *entityRef = model.get(id);
        if ( entityRef != nullptr && !hasGoodReferences(model, *entityRef) ) {
            return wrong(java::String::format("entity %d has wrong references", id));
        }
    }
    const java::ArrayList<int> ids = model.getPictureIds();
    for ( long i = 0; i < ids.size(); i++ ) {
        const java::ArrayList<int> &attachers = model.getPicture(ids.get(i))->getAttachers();
        for ( long j = 0; j < attachers.size(); j++ ) {
            if ( model.get(attachers.get(j)) == nullptr ||
                model.get(attachers.get(j))->getPictureId() != ids.get(i) ) {
                return wrong("the attachers are wrong");
            }
        }
    }
    if ( !model.attachReferences() ) {
        return wrong(java::String("the relations are wrong: ") + model.validate());
    }
    model.reserveIds(static_cast<int>(nextId));
    outModel = model;
    return SketchpadResult::success();
}

SketchpadResult
SketchpadPersistence::readDocument(const JsonNode &tree, SketchpadDocument &outDocument)
{
    if ( !tree.path("format").asText().equals(FORMAT) ) {
        return wrong("it is not a Sketchpad drawing");
    }
    if ( tree.path("version").asInt() != FORMAT_VERSION ) {
        return wrong(java::String("unknown version of the format: ") + tree.path("version").asText());
    }
    SketchpadModel model;
    const SketchpadResult result = readModel(tree.path("model"), model);
    if ( !result.isOk() ) {
        return result;
    }
    const JsonNode &view = tree.path("view");
    outDocument.replaceModel(model, view.path("picture").asInt());
    for ( int i = SketchpadMode::HISTORICAL_1963; i <= SketchpadMode::VITRAL; i++ ) {
        if ( tree.path("mode").asText().equals(SketchpadMode::getName(static_cast<SketchpadMode::Value>(i))) ) {
            outDocument.setMode(static_cast<SketchpadMode::Value>(i));
        }
    }
    // Without solving: a loaded drawing is exactly the saved one
    SketchpadDisplayOptions options = outDocument.getDisplayOptions();
    options.setShowingConstraints(view.path("showConstraints").asBoolean());
    options.setShowingConstruction(view.path("showConstruction").asBoolean(true));
    options.setExpandingInstances(view.path("expandInstances").asBoolean(true));
    outDocument.setDisplayOptions(options);
    outDocument.restoreSolving(view.path("solving").asBoolean(true));
    const JsonNode &windows = view.path("windows");
    for ( long i = 0; i < windows.size(); i++ ) {
        SketchpadWindow window(windows.path(i).path("x").asDouble(), windows.path(i).path("y").asDouble(), 1.0);
        window.setHalfSize(windows.path(i).path("halfSize").asDouble(SketchpadUnits::DEFAULT_SCOPE_HALF_SIZE));
        outDocument.setWindow(windows.path(i).path("picture").asInt(), window);
    }
    SketchpadViewPersistence3::read(view.path("views3"), outDocument);
    outDocument.setSaved();
    return result;
}

SketchpadResult
SketchpadPersistence::writeFile(const java::String &fileName, const java::String &text)
{
    const java::String partial = fileName + ".partial";
    try {
        java::Files::write(java::Path::of(partial),
            reinterpret_cast<const unsigned char *>(text.c_str()), text.length());
        java::Files::copy(java::Path::of(partial), java::Path::of(fileName),
            java::StandardCopyOption::REPLACE_EXISTING);
        java::Files::deleteIfExists(java::Path::of(partial));
    } catch ( const java::IOException &exception ) {
        return wrong(java::String("can not write ") + fileName);
    }
    return SketchpadResult::success();
}

SketchpadResult
SketchpadPersistence::readTree(const java::String &fileName, JsonNode &outTree)
{
    java::String text;
    try {
        text = java::Files::readString(java::Path::of(fileName));
    } catch ( const java::IOException &exception ) {
        return wrong(java::String("can not read ") + fileName);
    }
    jackson::databind::ObjectMapper mapper;
    outTree = mapper.readTree(text);
    return outTree.isObject() ? SketchpadResult::success() :
        wrong(java::String("it is not a JSON object: ") + mapper.getReadProblem());
}

SketchpadResult
SketchpadPersistence::saveDocument(SketchpadDocument &document, const java::String &fileName)
{
    const SketchpadResult result = writeFile(fileName, JsonWriter::toString(writeDocument(document)) + "\n");
    if ( result.isOk() ) {
        document.setSaved();
    }
    return result;
}

SketchpadResult
SketchpadPersistence::loadDocument(const java::String &fileName, SketchpadDocument &outDocument)
{
    JsonNode tree;
    const SketchpadResult result = readTree(fileName, tree);
    return result.isOk() ? readDocument(tree, outDocument) : result;
}

java::String
SketchpadPersistence::toSvg(const SketchpadDisplayFile &file)
{
    java::StringBuilder svg;
    svg.append("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"7in\" height=\"7in\" viewBox=\"-1 -1 2 2\">\n"
        "<rect x=\"-1\" y=\"-1\" width=\"2\" height=\"2\" fill=\"white\"/>\n");
    char line[200];
    for ( int strokeClass = 0; strokeClass < SketchpadStrokeClass::COUNT; strokeClass++ ) {
        bool opened = false;
        for ( long i = 0; i < file.getStrokes().size(); i++ ) {
            const SketchpadStroke &stroke = file.getStrokes().get(i);
            if ( stroke.getStrokeClass() != strokeClass || strokeClass == SketchpadStrokeClass::TRACKING ) {
                continue;
            }
            if ( !opened ) {
                snprintf(line, sizeof(line), "<g id=\"%s\" stroke=\"black\" stroke-opacity=\"%.2f\" "
                    "stroke-width=\"0.004\" stroke-linecap=\"round\" fill=\"none\">\n",
                    SketchpadStrokeClass::getName(stroke.getStrokeClass()), stroke.getIntensity());
                svg.append(line);
                opened = true;
            }
            snprintf(line, sizeof(line), "<path data-entity=\"%d\" d=\"M%.5f %.5fL%.5f %.5f\"/>\n",
                file.getPickedEntity(stroke), stroke.getStartX(), -stroke.getStartY(), stroke.getEndX(), -stroke.getEndY());
            svg.append(line);
        }
        if ( opened ) {
            svg.append("</g>\n");
        }
    }
    svg.append("</svg>\n");
    return svg.toString();
}
