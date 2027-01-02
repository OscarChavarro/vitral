#include "jackson/databind/ObjectMapper.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/io/acoustics/AcousticMaterialReader.h"

using jackson::databind::JsonNode;

java::ArrayList<AcousticMaterial>
AcousticMaterialReader::read(java::InputStream *inputRef)
{
    jackson::databind::ObjectMapper mapper;
    const JsonNode root = mapper.readTree(inputRef);
    const JsonNode &list = root.path("materials");
    if ( !list.isArray() ) {
        throw java::IOException(java::String("It is not a list of acoustic materials. ").concat(
            mapper.getReadProblem()));
    }
    java::ArrayList<AcousticMaterial> materials;
    for ( long i = 0; i < list.size(); i++ ) {
        const JsonNode &material = list.path(i);
        const long count = material.path("absorption").size();
        try {
            materials.add(AcousticMaterial(material.path("name").asText(), readBands(material, "absorption", count),
                readBands(material, "scattering", count), readBands(material, "transmission", count)));
        }
        catch ( java::IllegalArgumentException &e ) {
            throw java::IOException(e.getMessage());
        }
    }
    return materials;
}

/** Zeros for a field that is not there */
java::ArrayList<double>
AcousticMaterialReader::readBands(const JsonNode &material, const java::String &field, long count)
{
    const JsonNode &list = material.path(field);
    java::ArrayList<double> values;
    for ( long i = 0; i < (list.isMissingNode() ? count : list.size()); i++ ) {
        if ( !list.isMissingNode() && !list.path(i).isNumber() ) {
            throw java::IOException(java::String::format("The %s of the material '%s' is not a list of numbers",
                field.c_str(), material.path("name").asText().c_str()));
        }
        values.add(list.path(i).asDouble());
    }
    return values;
}
