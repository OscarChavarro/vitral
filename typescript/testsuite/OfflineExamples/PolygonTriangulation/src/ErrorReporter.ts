// VSDK classes
import { Logger, VSDKFatalException } from "@vitral/base";

export class ErrorReporter {
    /** Logs the message and throws it in a VSDKFatalException. */
    public static fail(method: string, message: string): never {
        Logger.reportMessage(null, Logger.ERROR, method, message);
        throw new VSDKFatalException(message);
    }
}
