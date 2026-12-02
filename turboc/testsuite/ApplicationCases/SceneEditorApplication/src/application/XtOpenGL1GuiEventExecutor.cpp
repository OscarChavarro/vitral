#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include <unistd.h>

#include "java/io/File.h"
#include "application/commands/GuiEventExecutor.h"
#include "application/XtOpenGL1GuiEventExecutor.h"
#include "gui/xt/XtApplicationHost.h"
#include "gui/xt/XtUiFactory.h"
#include "io/FileSuffixFilter.h"
#include "model/GuiState.h"
#include "render/opengl1/XtOpenGL1SceneBridge.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/XtWidgetSet.h"


static String parentFolderOf(const String& path)
{
    int separator = path.lastIndexOf('/');
    if ( separator < 0 ) {
        return ".";
    }
    return separator == 0 ? String("/") : path.substring(0, separator);
}

static String currentFolder()
{
    char buffer[4096];
    return getcwd(buffer, sizeof(buffer)) != NULL ? buffer : ".";
}


XtOpenGL1GuiEventExecutor::XtOpenGL1GuiEventExecutor(XtApplicationHost* parent)
    : parent(parent)
{
}

BOOLEAN XtOpenGL1GuiEventExecutor::executeCommand(const String& command)
{
    String label(command.c_str());
    CommandResult result =
        parent->getSceneBridge()->executeCommand(label);

    if ( result == CommandResult::FAILED ) {
        return FALSE;
    }
    if ( result == CommandResult::NOT_HANDLED &&
         !executeXtCommand(label) ) {
        return FALSE;
    }

    //-----------------------------------------------------------------
    parent->repaintDrawingArea();
    return TRUE;
}

/**
Executes the commands that need Xt.
@return false if the command failed
*/
BOOLEAN XtOpenGL1GuiEventExecutor::executeXtCommand(const String& label)
{
    XtOpenGL1SceneBridge* bridge = parent->getSceneBridge();
    GuiEventExecutor* commands = bridge->getCommands();
    GuiState* guiState = bridge->getGuiState();
    String path;

    //- FILE ----------------------------------------------------------
    if ( label.equals("IDC_TOOLS_TANGIBLE_INTERFACE_CLIENT") ) {
        parent->showTangibleInterfaceDialog();
    }
    else if ( label.equals("IDC_FILE_QUIT") ) {
        parent->closeApplication();
    }
    else if ( label.equals("IDC_IMPORT_OBJECTS_FROM_FILE") ) {
        // The filters of the scene.import dialog of etc/gui/dialogs.json
        ArrayList<FileSuffixFilter> filters =
            FileSuffixFilter::fromDialog(bridge->getDialogById("scene.import"));

        if ( parent->getUiFactory()->showFileDialog(parent, "Open",
                 guiState->getReadFolder().c_str(), filters, path) ) {
            if ( !commands->importObjects(File(path.c_str())) ) {
                Logger::reportMessage("XtOpenGL1GuiEventExecutor",
                    Logger::WARNING, "executeCommand",
                    String("Failed to read file...\n") + path.c_str());
                return FALSE;
            }
            guiState->setReadFolder(parentFolderOf(path).c_str());
        }
    }
    else if ( label.equals("IDC_EXPORT_OBJECTS_TO_OBJ") ||
              label.equals("IDC_EXPORT_OBJECTS_TO_GTS") ||
              label.equals("IDC_EXPORT_OBJECTS_TO_VTK") ) {
        ExportFormat format =
            label.equals("IDC_EXPORT_OBJECTS_TO_OBJ") ? ExportFormat::OBJ :
            label.equals("IDC_EXPORT_OBJECTS_TO_GTS") ? ExportFormat::GTS :
            ExportFormat::VTK;

        if ( parent->getUiFactory()->showFileDialog(parent, "Save",
                 guiState->getWriteFolder().c_str(),
                 ArrayList<FileSuffixFilter>(), path) ) {
            if ( !commands->exportObjects(File(path.c_str()), format) ) {
                Logger::reportMessage("XtOpenGL1GuiEventExecutor",
                    Logger::WARNING, "execute",
                    String("Failed to write file...\n") + path.c_str());
                return FALSE;
            }
            guiState->setWriteFolder(parentFolderOf(path).c_str());
        }
    }
    //- RENDERING -----------------------------------------------------
    else if ( label.equals("Select palette for depthmap display") ||
              label.equals("IDC_RENDERING_SELECTPALETTEDEPTH") ) {
        ArrayList<FileSuffixFilter> filters;
        filters.add(FileSuffixFilter("gpl", "gpl Gimp Palettes"));
        if ( parent->getUiFactory()->showFileDialog(parent, "Open",
                 currentFolder() + "/../../../../etc/palettes", filters,
                 path) ) {
            if ( !commands->loadPalette(File(path.c_str())) ) {
                Logger::reportMessage("XtOpenGL1GuiEventExecutor",
                    Logger::WARNING, "execute", "Failed to read file");
                return FALSE;
            }
        }
    }
    else if ( label.equals("IDC_RENDERING_RAYTRACING") ) {
        parent->showStatusMessage(parent->getMessage("IDM_COMPUTING_RAYTRACING"));
        parent->doRaytracingImage();
        parent->showImage(bridge->getRaytracedImage());
    }
    //- CUSTOMIZE -----------------------------------------------------
    else if ( label.equals("IDC_CUSTOMIZE_LAF_MOTIF") ||
              label.equals("IDC_CUSTOMIZE_LAF_JAVA") ||
              label.equals("IDC_CUSTOMIZE_LAF_GTK") ||
              label.equals("IDC_CUSTOMIZE_LAF_WINDOWS") ) {
        // Swing look and feels: the widget set of the Xt GUI (and so its
        // look) is chosen when building the application
        parent->showStatusMessage(
            String("Look and feel changes are not available: this Xt GUI "
                        "is built with ") +
            parent->getUiFactory()->getWidgetSet()->getName());
    }
    else if ( label.equals("IDC_CUSTOMIZE_LANGUAGE_ENGLISH") ) {
        parent->setGuiLanguage("english");
    }
    else if ( label.equals("IDC_CUSTOMIZE_LANGUAGE_SPANISH") ) {
        parent->setGuiLanguage("spanish");
    }
    return TRUE;
}

const Class XtOpenGL1GuiEventExecutor::CLASS = { "XtOpenGL1GuiEventExecutor", &CommandListener::CLASS };

const Class *
XtOpenGL1GuiEventExecutor::getClass() const
{
    return &CLASS;
}
