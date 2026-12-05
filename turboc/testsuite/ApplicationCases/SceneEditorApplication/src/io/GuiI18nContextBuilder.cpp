#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/ByteArrayInputStream.h"
#include "java/lang/Exception.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/nio/file/Files.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/gui/widget/ExceptionWidgetBadName.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/io/gui/DialogPersistence.h"
#include "vsdk/toolkit/io/gui/GuiPersistence.h"
#include "io/GuiI18nContextBuilder.h"

Widget* GuiI18nContextBuilder::build(const String& json,
                                     const String& globalDataPath)
{
    ByteArrayInputStream source((const unsigned char*)json.c_str(),
                                (int)strlen(json.c_str()));
    Widget* context = NULL;
    try {
        context = GuiPersistence::importAquynzaGui(&source, globalDataPath);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const ExceptionWidgetBadName& e ) {
        throw VSDKFatalException(
            ("Could not read the GUI definition: " + e.toString()).c_str());
    }
    catch ( const Exception& e ) {
        throw VSDKFatalException(
            ("Could not read the GUI definition: " + e.getMessage()).c_str());
    }
#endif

    // The dialogs, shared by every language and port
    String dialogsPath = globalDataPath + "/etc/gui/dialogs.json";
    String dialogsJson;
    if ( !Files::readString(Path::of(dialogsPath), dialogsJson) ) {
        delete context;
        throw VSDKFatalException(
            ("Could not open dialog definitions: " + dialogsPath).c_str());
    }
    try {
        ByteArrayInputStream dialogs((const unsigned char*)dialogsJson.c_str(),
                                     (int)strlen(dialogsJson.c_str()));
        DialogPersistence::importDialogs(&dialogs, context);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IllegalArgumentException& e ) {
        delete context;
        throw VSDKFatalException(e.getMessage().c_str());
    }
#endif
    return context;
}
