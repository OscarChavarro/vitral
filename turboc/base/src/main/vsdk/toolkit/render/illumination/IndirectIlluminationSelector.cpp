#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/material/IndirectIlluminationModel.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/illumination/ConstantAmbientProvider.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationSelector.h"
#include "vsdk/toolkit/render/illumination/NoIndirectIlluminationProvider.h"

IndirectIlluminationComposition IndirectIlluminationSelector::select(const RendererConfiguration* configurationRef)
{
    if ( configurationRef == 0 ) {
        return select((int)IndirectIlluminationModelUtil::DEFAULT_MODELS);
    }
    return select(configurationRef->getIndirectIlluminationModels());
}

IndirectIlluminationComposition IndirectIlluminationSelector::select(int models)
{
    IndirectIlluminationComposition composition;
    for ( int i = 0; i < IndirectIlluminationModelUtil::COUNT; i++ ) {
        IndirectIlluminationModel::Value model = IndirectIlluminationModelUtil::fromCode(i);
        if ( (models & IndirectIlluminationModelUtil::bit(model)) == 0 ) {
            continue;
        }
        switch ( model ) {
            case IndirectIlluminationModel::CONSTANT_AMBIENT:
                composition.add(new ConstantAmbientProvider());
                break;
        }
    }
    if ( composition.size() == 0 ) {
        composition.add(new NoIndirectIlluminationProvider());
    }
    return composition;
}
