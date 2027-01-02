#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/environment/acoustics/PreparedAcousticScene.h"

PreparedAcousticScene::PreparedAcousticScene(AcousticSpace *space, const java::ArrayList<AcousticMaterial> &materials,
    const java::ArrayList<AcousticSource> &sources, const java::ArrayList<AcousticReceiverSet> &receiverSets):
    space(space), materials(materials), sources(sources), receiverSets(receiverSets)
{
    for ( int i = 0; i < materials.size(); i++ ) {
        if ( materials.get(i).getBandCount() != materials.get(0).getBandCount() ) {
            throw java::IllegalArgumentException(java::String::format(
                "The material '%s' has other bands than the first one", materials.get(i).getName().c_str()));
        }
    }
    for ( int i = 0; i < space->getPolygonCount(); i++ ) {
        const java::String &name = space->getPolygon(i).getMaterial();
        int found = 0;
        while ( found < materials.size() && !materials.get(found).getName().equals(name) ) {
            found++;
        }
        if ( found == materials.size() ) {
            throw java::IllegalArgumentException(java::String::format(
                "There is no acoustic material '%s'", name.c_str()));
        }
        polygonMaterials.add(found);
    }
    for ( int i = 0; i < sources.size(); i++ ) {
        checkPlace(sources.get(i).getId(), sources.get(i).getPose());
    }
    for ( int i = 0; i < receiverSets.size(); i++ ) {
        for ( int j = 0; j < receiverSets.get(i).getReceiverCount(); j++ ) {
            checkPlace(receiverSets.get(i).getReceiver(j).getId(), receiverSets.get(i).getReceiver(j).getPose());
        }
    }
}

void
PreparedAcousticScene::checkPlace(const java::String &id, const AcousticPose &pose) const
{
    int cell;
    try {
        cell = space->findCell(pose.getPosition());
    }
    catch ( java::IllegalArgumentException &e ) {
        throw java::IllegalArgumentException(java::String::format("%s: %s", id.c_str(), e.getMessage().c_str()));
    }
    if ( space->isSolid(cell) ) {
        throw java::IllegalArgumentException(java::String::format(
            "%s: it is inside a wall or a piece of furniture", id.c_str()));
    }
}
