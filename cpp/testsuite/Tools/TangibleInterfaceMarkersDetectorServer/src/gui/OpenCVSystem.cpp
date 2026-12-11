#include <opencv2/highgui.hpp>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"
#include "gui/OpenCVSystem.hpp"

void
OpenCVSystem::createWindow(const WindowSystemOptions &options) {
    const java::String &name = options.getTitle();
    if ( options.isDisplayGiven() ) {
        Logger::reportMessage("OpenCVSystem", Logger::WARNING, "createWindow",
            "option '-display' is not supported by OpenCV windows, ignored");
    }
    if ( options.isIconic() ) {
        Logger::reportMessage("OpenCVSystem", Logger::WARNING, "createWindow",
            "option '-iconic' is not supported by OpenCV windows, ignored");
    }

    const int width = options.getWindowWidth();
    const int height = options.getWindowHeight();
    if ( width > 0 && height > 0 ) {
        cv::namedWindow(name.c_str(), cv::WINDOW_NORMAL);
        cv::resizeWindow(name.c_str(), width, height);
    }
    else {
        cv::namedWindow(name.c_str(), cv::WINDOW_AUTOSIZE);
    }

    const WindowGeometry &geometry = options.getGeometry();
    if ( geometry.isPositionGiven() ) {
        if ( geometry.isXNegative() || geometry.isYNegative() ) {
            Logger::reportMessage("OpenCVSystem", Logger::WARNING, "createWindow",
                "OpenCV windows cannot be placed from the right or bottom edge of the screen: the offset of "
                "option '-geometry' is ignored");
        }
        else {
            cv::moveWindow(name.c_str(), geometry.getX(), geometry.getY());
        }
    }
}
