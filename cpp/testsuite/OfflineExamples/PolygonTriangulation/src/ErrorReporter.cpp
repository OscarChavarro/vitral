#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "ErrorReporter.h"

void
ErrorReporter::fail(const char* method, const java::String& message)
{
    Logger::reportMessage("PolygonTriangulation", Logger::ERROR, method, message);
    throw VSDKFatalException(message);
}
