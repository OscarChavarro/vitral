#include <stdio.h>

#include "vsdk/toolkit/gui/controllers/GuiViewerRequestFileWriter.h"

#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerRequest.h"

GuiViewerRequestFileWriter::GuiViewerRequestFileWriter(const String &fileName):
    fileName(fileName)
{
}

const String &
GuiViewerRequestFileWriter::getFileName() const
{
    return fileName;
}

void
GuiViewerRequestFileWriter::write(const GuiViewerRequest &request)
{
    String line = request.toJson();
    String message;
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE *outRef;
    size_t written;
    int closed;

    line += "\n";
    outRef = fopen(fileName.c_str(), "ab");
    if ( outRef == NULL ) {
        message = "Cannot open \"";
        message += fileName;
        message += "\" to append a request";
        Logger::reportMessage("GuiViewerRequestFileWriter", Logger::WARNING, "write", message);
        return;
    }
    written = fwrite(line.c_str(), 1, (size_t)line.length(), outRef);
    closed = fclose(outRef);
    if ( written != (size_t)line.length() || closed != 0 ) {
        message = "Cannot append a request to \"";
        message += fileName;
        message += "\"";
        Logger::reportMessage("GuiViewerRequestFileWriter", Logger::WARNING, "write", message);
    }
}

void
GuiViewerRequestFileWriter::unselectAllElementsRequested()
{
    write(GuiViewerRequest::unselectAllElementsRequested());
}

void
GuiViewerRequestFileWriter::selectElementRequested(const String &elementName, const String &type)
{
    write(GuiViewerRequest::selectElementRequested(elementName, type));
}
