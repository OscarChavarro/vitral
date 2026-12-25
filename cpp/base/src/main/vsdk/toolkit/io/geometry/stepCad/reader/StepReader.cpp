#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/stepCad/reader/StepReader.h"

#include "java/io/FileInputStream.h"
#include "java/lang/Exception.h"
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/io/geometry/stepCad/reader/_StepEntity.h"
#include "vsdk/toolkit/io/geometry/stepCad/reader/_StepSolidBuilder.h"
#include "vsdk/toolkit/io/geometry/stepCad/reader/_StepTokenizer.h"

PolyhedralBoundedSolid* StepReader::readSolid(const java::File* stepFileRef)
{
    if ( stepFileRef == nullptr ) {
        throw java::IllegalArgumentException("stepFile is null");
    }
    // Java's FileInputStream constructor throws FileNotFoundException
    if ( !stepFileRef->exists() || stepFileRef->isDirectory() ||
         !stepFileRef->canRead() ) {
        throw java::Exception(stepFileRef->getPath() +
            (stepFileRef->exists() ? " (Permission denied)"
                                : " (No such file or directory)"));
    }
    java::FileInputStream in(stepFileRef->getPath().c_str());
    /// OWN: returned to the caller.
    PolyhedralBoundedSolid* solid = readSolid(&in);
    in.close();
    return solid;
}

PolyhedralBoundedSolid* StepReader::readSolid(java::InputStream* inRef)
{
    if ( inRef == nullptr ) {
        throw java::IllegalArgumentException("input stream is null");
    }

    _StepEntityMap entities;
    _StepTokenizer::parse(inRef, entities);

    /// OWN: returned to the caller.
    PolyhedralBoundedSolid* solid = _StepSolidBuilder::build(entities);

    if ( !PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false) ) {
        Logger::reportMessage("StepReader", Logger::WARNING,
            "StepReader.readSolid",
            "The reconstructed solid failed validateIntermediate. "
            "The source STEP file may not satisfy manifold assumptions.");
    }

    return solid;
}
