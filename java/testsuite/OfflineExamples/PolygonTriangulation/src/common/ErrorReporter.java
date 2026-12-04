package common;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.logging.Logger;

public class ErrorReporter
{
    /**
    Logs the message and throws it in a VSDKFatalException.
    */
    public static void fail(String method, String message)
    {
        Logger.reportMessage(null, Logger.ERROR, "PolygonTriangulation." + method, message);
        throw new VSDKFatalException(message);
    }
}
