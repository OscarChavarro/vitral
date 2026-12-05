import { Boolean as JavaBoolean } from "../../../../../../../java/lang/Boolean.js";

/**
Diagnostic trace of the boolean set-operation pipeline. It is off in normal
runs and is turned on with the JVM system property
{@code vsdk.setop.tracePipelineSummary}.
*/
export class _SetOperationTrace {
    private static readonly TRACE_PIPELINE_SUMMARY_PROPERTY = "vsdk.setop.tracePipelineSummary";

    public static isPipelineSummaryTraceEnabled(): boolean {
        return JavaBoolean.getBoolean(_SetOperationTrace.TRACE_PIPELINE_SUMMARY_PROPERTY);
    }

    public static tracePipelineSummary(message: string): void {
        if (!_SetOperationTrace.isPipelineSummaryTraceEnabled()) {
            return;
        }
        console.log("[SetOpPipelineTrace] " + message);
    }
}
