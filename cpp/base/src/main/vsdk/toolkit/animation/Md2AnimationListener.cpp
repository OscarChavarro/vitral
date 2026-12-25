#include "vsdk/toolkit/animation/Md2AnimationListener.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"

Md2AnimationListener::Md2AnimationListener(Md2Mesh* md2MeshRef)
    : md2MeshRef(md2MeshRef)
{
}

void Md2AnimationListener::tick(const AnimationEvent& e)
{
    if ( md2MeshRef != nullptr ) {
        md2MeshRef->setElapsedTimeSeg((float)e.getTime());
    }
}
