#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Boolean.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationTrace.h"

/// BORROW: string constant; never deleted.
static const char* const TRACE_PIPELINE_SUMMARY_PROPERTY =
    "vsdk.setop.tracePipelineSummary";

BOOLEAN _SetOperationTrace::isPipelineSummaryTraceEnabled()
{
    return Boolean::getBoolean(TRACE_PIPELINE_SUMMARY_PROPERTY);
}

void _SetOperationTrace::tracePipelineSummary(const String& message)
{
    if ( !isPipelineSummaryTraceEnabled() ) {
        return;
    }
    printf("[SetOpPipelineTrace] %s\n", message.c_str());
}
