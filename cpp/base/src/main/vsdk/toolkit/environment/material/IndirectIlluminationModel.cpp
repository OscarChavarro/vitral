#include <cstring>

#include "vsdk/toolkit/environment/material/IndirectIlluminationModel.h"

const int IndirectIlluminationModelUtil::COUNT;
const int IndirectIlluminationModelUtil::NONE;
const int IndirectIlluminationModelUtil::DEFAULT_MODELS;

IndirectIlluminationModel IndirectIlluminationModelUtil::fromCode(int code)
{
    switch ( code ) {
        case 0: return IndirectIlluminationModel::CONSTANT_AMBIENT;
        default: return IndirectIlluminationModel::CONSTANT_AMBIENT;
    }
}

int IndirectIlluminationModelUtil::bit(IndirectIlluminationModel value)
{
    return 1 << static_cast<int>(value);
}

const char *IndirectIlluminationModelUtil::name(IndirectIlluminationModel value)
{
    switch ( value ) {
        case IndirectIlluminationModel::CONSTANT_AMBIENT: return "constantAmbient";
        default: return "constantAmbient";
    }
}

bool IndirectIlluminationModelUtil::fromName(const char *name, IndirectIlluminationModel &outValue)
{
    if ( name == 0 ) {
        return false;
    }
    for ( int i = 0; i < COUNT; i++ ) {
        IndirectIlluminationModel candidate = fromCode(i);
        if ( std::strcmp(name, IndirectIlluminationModelUtil::name(candidate)) == 0 ) {
            outValue = candidate;
            return true;
        }
    }
    return false;
}
