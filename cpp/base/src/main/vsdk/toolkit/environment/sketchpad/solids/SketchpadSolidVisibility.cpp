#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadTransform3D.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidScene.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidVisibility.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadVisibilityWorker.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadSegment3.h"

typedef SketchpadEntityKind K;

static void
mix(unsigned long &hash, double value)
{
    // FNV-1a over the bytes of the number
    const unsigned char *bytesRef = reinterpret_cast<const unsigned char *>(&value);
    for ( unsigned int i = 0; i < sizeof(value); i++ ) {
        hash = (hash ^ bytesRef[i]) * 16777619UL;
    }
}

static void
mix(unsigned long &hash, const Vector3Dd &value)
{
    mix(hash, value.x());
    mix(hash, value.y());
    mix(hash, value.z());
}

SketchpadSolidVisibility::SketchpadSolidVisibility(bool inAsynchronous) : asynchronous(inAsynchronous)
{
    for ( int i = 0; i < SketchpadView3::COUNT; i++ ) {
        workers[i] = nullptr;
        keys[i] = -1;
        pictureIds[i] = 0;
    }
}

SketchpadSolidVisibility::~SketchpadSolidVisibility()
{
    for ( int i = 0; i < SketchpadView3::COUNT; i++ ) {
        delete workers[i];
    }
}

// @return a number that is other when the solids or the view change; not negative
long
SketchpadSolidVisibility::computeKey(const SketchpadSolidScene &scene, const SketchpadView3 &view)
{
    unsigned long hash = 2166136261UL;
    for ( long i = 0; i < scene.getSolids().size(); i++ ) {
        const SketchpadPolyhedron &solid = scene.getSolids().get(i);
        mix(hash, static_cast<double>(solid.getSolidId()));
        for ( long j = 0; j < solid.getInstancePath().size(); j++ ) {
            mix(hash, static_cast<double>(solid.getInstancePath().get(j)));
        }
        for ( long j = 0; j < solid.getPositions().size(); j++ ) {
            mix(hash, solid.getPositions().get(j));
        }
        for ( long j = 0; j < solid.getEdges().size(); j++ ) {
            mix(hash, static_cast<double>(solid.getEdges().get(j).getLineId()));
        }
    }
    mix(hash, view.getCenterU());
    mix(hash, view.getCenterV());
    mix(hash, view.getHalfSize());
    mix(hash, view.getTarget());
    mix(hash, view.getAzimuth());
    mix(hash, view.getElevation());
    mix(hash, view.getDistance());
    mix(hash, view.getHalfAperture());
    return static_cast<long>(hash >> 1);
}

java::String
SketchpadSolidVisibility::toPlace(const java::ArrayList<int> &path, int entityId)
{
    java::String place = java::String::valueOf(entityId);
    for ( long i = 0; i < path.size(); i++ ) {
        place = place + "/" + java::String::valueOf(path.get(i));
    }
    return place;
}

// Lines and faces that are not of the solids, with those of the instances
void
SketchpadSolidVisibility::addLoose(const SketchpadModel &model, int pictureId, java::ArrayList<int> &pictures,
    java::ArrayList<int> &path, const java::HashMap<java::String, bool> &known,
    java::ArrayList<SketchpadSegment3> &outSegments)
{
    if ( model.getPicture(pictureId) == nullptr || pictures.contains(pictureId) ) {
        return;
    }
    pictures.add(pictureId);
    SketchpadTransform3D transform;
    for ( long i = 0; i < path.size(); i++ ) {
        transform = transform.compose(SketchpadTransform3D(*model.get(path.get(i))));
    }
    const java::ArrayList<int> &own = model.getPicture(pictureId)->getEntities();
    for ( long i = 0; i < own.size(); i++ ) {
        const SketchpadEntity &entity = *model.get(own.get(i));
        if ( entity.getKind() == K::INSTANCE3 ) {
            path.add(entity.getId());
            addLoose(model, entity.getMasterPictureId(), pictures, path, known, outSegments);
            path.remove(path.size() - 1);
        }
        else if ( (entity.getKind() == K::LINE3 || entity.getKind() == K::FACE3) &&
            !known.containsKey(toPlace(path, entity.getId())) ) {
            const int count = static_cast<int>(entity.getReferences().size());
            for ( int j = 0; j < (entity.getKind() == K::LINE3 ? 1 : count); j++ ) {
                const SketchpadEntity &start = *model.get(entity.getReference(j));
                const SketchpadEntity &end = *model.get(entity.getReference((j + 1) % count));
                outSegments.add(SketchpadSegment3(
                    transform.transform(start.getValue(0), start.getValue(1), start.getValue(2)),
                    transform.transform(end.getValue(0), end.getValue(1), end.getValue(2)), entity.getId(), path,
                    true));
            }
        }
    }
    pictures.remove(pictures.size() - 1);
}

bool
SketchpadSolidVisibility::classify(const SketchpadModel &model, int pictureId, const SketchpadView3 &view,
    java::ArrayList<SketchpadSegment3> &outSegments)
{
    const int kind = view.getKind();
    SketchpadSolidScene scene;
    scene.addPicture(model, pictureId);
    const long key = computeKey(scene, view);
    if ( key != keys[kind] || pictureId != pictureIds[kind] ) {
        if ( pictureId != pictureIds[kind] ) {
            drawings[kind] = SketchpadSolidDrawing();
        }
        keys[kind] = key;
        pictureIds[kind] = pictureId;
        if ( !asynchronous || scene.getSolids().isEmpty() ) {
            drawings[kind].build(scene, view, backend, true);
            drawings[kind].setRevision(key);
        }
    }
    if ( asynchronous && drawings[kind].getRevision() != key ) {
        if ( workers[kind] == nullptr ) {
            workers[kind] = new SketchpadVisibilityWorker();
        }
        workers[kind]->request(scene, view, true, key);
    }
    if ( drawings[kind].getRevision() < 0 || drawings[kind].getProblem().length() > 0 ) {
        return false;
    }

    const java::ArrayList<SketchpadSolidSegment> &lines = drawings[kind].getSegments();
    for ( long i = 0; i < lines.size(); i++ ) {
        const SketchpadSolidSegment &line = lines.get(i);
        outSegments.add(SketchpadSegment3(line.getStartPosition(), line.getEndPosition(), line.getEntityId(),
            line.getInstancePath(), line.getLineClass() != SketchpadSolidLineClass::HIDDEN));
    }
    java::HashMap<java::String, bool> known;
    for ( long i = 0; i < scene.getSolids().size(); i++ ) {
        const SketchpadPolyhedron &solid = scene.getSolids().get(i);
        for ( long j = 0; j < solid.getFaceIds().size(); j++ ) {
            known.put(toPlace(solid.getInstancePath(), solid.getFaceIds().get(j)), true);
        }
        for ( long j = 0; j < solid.getEdges().size(); j++ ) {
            known.put(toPlace(solid.getInstancePath(), solid.getEdges().get(j).getLineId()), true);
        }
    }
    java::ArrayList<int> pictures;
    java::ArrayList<int> path;
    addLoose(model, pictureId, pictures, path, known, outSegments);
    return true;
}

bool
SketchpadSolidVisibility::update()
{
    bool changed = false;
    for ( int i = 0; i < SketchpadView3::COUNT; i++ ) {
        // What was asked for other picture is of no use
        if ( workers[i] != nullptr && workers[i]->update() ) {
            if ( workers[i]->getFront().getRevision() == keys[i] || drawings[i].getRevision() >= 0 ) {
                drawings[i] = workers[i]->getFront();
                changed = true;
            }
        }
    }
    return changed;
}

bool
SketchpadSolidVisibility::isBusy()
{
    for ( int i = 0; i < SketchpadView3::COUNT; i++ ) {
        if ( workers[i] != nullptr && workers[i]->isBusy() ) {
            return true;
        }
    }
    return false;
}
