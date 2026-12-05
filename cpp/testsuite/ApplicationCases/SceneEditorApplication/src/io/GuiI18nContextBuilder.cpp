#include "java/io/ByteArrayInputStream.h"
#include "java/io/IOException.h"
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

Widget* GuiI18nContextBuilder::build(const java::String& json,
                                     const java::String& globalDataPath)
{
    java::ByteArrayInputStream source(
        reinterpret_cast<const unsigned char*>(json.c_str()), json.length());
    Widget* context;
    try {
        context = GuiPersistence::importAquynzaGui(&source, globalDataPath);
    }
    catch ( const ExceptionWidgetBadName& e ) {
        throw VSDKFatalException(
            ("Could not read the GUI definition: " + e.toString()).c_str());
    }
    catch ( const java::Exception& e ) {
        throw VSDKFatalException(
            ("Could not read the GUI definition: " + e.getMessage()).c_str());
    }

    // The dialogs, shared by every language and port
    java::String dialogsPath = globalDataPath + "/etc/gui/dialogs.json";
    java::String dialogsJson;
    try {
        dialogsJson = java::Files::readString(java::Path::of(dialogsPath));
    }
    catch ( const java::IOException& ) {
        delete context;
        throw VSDKFatalException(
            ("Could not open dialog definitions: " + dialogsPath).c_str());
    }
    try {
        java::ByteArrayInputStream dialogs(
            reinterpret_cast<const unsigned char*>(dialogsJson.c_str()),
            dialogsJson.length());
        DialogPersistence::importDialogs(&dialogs, context);
    }
    catch ( const java::IllegalArgumentException& e ) {
        delete context;
        throw VSDKFatalException(e.getMessage().c_str());
    }
    return context;
}
