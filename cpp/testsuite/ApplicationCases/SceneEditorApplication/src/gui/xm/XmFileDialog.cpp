#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include <X11/Shell.h>
#include <Xm/Xm.h>
#include <Xm/FileSB.h>

#include "gui/xm/XmFileDialog.h"
#include "gui/xt/XtApplicationHost.h"
#include "gui/xt/XtUiFactory.h"
#include "io/FolderListing.h"
#include "vsdk/toolkit/gui/XmWidgetSupport.h"
#include "vsdk/toolkit/gui/XtWidgetSet.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

namespace {
const int DIALOG_WIDTH = 520;
const int DIALOG_HEIGHT = 420;

java::String withoutTrailingSlash(const java::String& folder)
{
    if ( folder.length() > 1 && folder.charAt(folder.length() - 1) == '/' ) {
        return folder.substring(0, folder.length() - 1);
    }
    return folder;
}
}

XmFileDialog::XmFileDialog(const java::ArrayList<FileSuffixFilter>& filters)
    : filters(filters), shell(nullptr), box(nullptr), done(false),
      approved(false), listedFolder(".")
{
}

XmFileDialog::~XmFileDialog()
{
    if ( shell != nullptr ) {
        XtDestroyWidget(shell);
    }
}

XmFileDialog* XmFileDialog::openDialog = nullptr;

bool XmFileDialog::chooseInOpenDialog(const java::String& chosen)
{
    if ( openDialog == nullptr ) {
        return false;
    }
    openDialog->approved = !chosen.isEmpty();
    if ( openDialog->approved ) {
        openDialog->path = chosen;
    }
    openDialog->done = true;
    return true;
}

bool XmFileDialog::showDialog(XtApplicationHost* host,
                              const java::String& title,
                              const java::String& folder,
                              const java::ArrayList<FileSuffixFilter>& filters,
                              java::String& outPath)
{
    XmFileDialog dialog(filters);
    dialog.create(host, title, FolderListing::isFolder(folder) ? folder :
                  java::String("."));

    XtPopup(dialog.shell, XtGrabExclusive);
    XmProcessTraversal(XmFileSelectionBoxGetChild(dialog.box, XmDIALOG_TEXT),
                       XmTRAVERSE_CURRENT);

    XtAppContext appContext = XtWidgetToApplicationContext(dialog.shell);
    XmFileDialog* previous = openDialog;
    openDialog = &dialog;
    while ( !dialog.done ) {
        XtAppProcessEvent(appContext, XtIMAll);
    }
    openDialog = previous;
    XtPopdown(dialog.shell);

    if ( dialog.approved ) {
        outPath = dialog.path;
    }
    return dialog.approved;
}

void XmFileDialog::create(XtApplicationHost* host, const java::String& title,
                          const java::String& folder)
{
    shell = host->createDialogShell("fileDialog", transientShellWidgetClass,
                                    title.c_str());
    host->getUiFactory()->getWidgetSet()->setWindowCloseHandler(
        shell, &XmFileDialog::closeRequested, this);

    XmString directory = XmWidgetSupport::createString(
        FolderListing::normalizeFolder(folder));
    XmString okLabel = XmWidgetSupport::createString(title);
    XmRenderTable fonts = XmWidgetSupport::createRenderTable(
        shell, host->getPanelFontSet());
    Arg args[12]; Cardinal n = 0;
    XtSetArg(args[n], XmNwidth, DIALOG_WIDTH); ++n;
    XtSetArg(args[n], XmNheight, DIALOG_HEIGHT); ++n;
    XtSetArg(args[n], XmNdirectory, directory); ++n;
    XtSetArg(args[n], XmNokLabelString, okLabel); ++n;
    XtSetArg(args[n], XmNfileSearchProc, &XmFileDialog::searchFiles); ++n;
    // The search procedure finds the dialog here
    XtSetArg(args[n], XmNuserData, this); ++n;
    XtSetArg(args[n], XmNfileFilterStyle, XmFILTER_HIDDEN_FILES); ++n;
    XtSetArg(args[n], XmNpathMode, XmPATH_MODE_RELATIVE); ++n;
    if ( fonts != nullptr ) {
        XtSetArg(args[n], XmNbuttonRenderTable, fonts); ++n;
        XtSetArg(args[n], XmNlabelRenderTable, fonts); ++n;
        XtSetArg(args[n], XmNtextRenderTable, fonts); ++n;
    }
    box = XmCreateFileSelectionBox(shell, const_cast<char*>("fileSelection"),
                                   args, n);
    XmStringFree(directory);
    XmStringFree(okLabel);
    if ( fonts != nullptr ) {
        XmRenderTableFree(fonts);
    }
    XtUnmanageChild(XmFileSelectionBoxGetChild(box, XmDIALOG_HELP_BUTTON));
    // The filters are the ones of the application, not a pattern to edit
    XtUnmanageChild(XmFileSelectionBoxGetChild(box, XmDIALOG_FILTER_LABEL));
    XtUnmanageChild(XmFileSelectionBoxGetChild(box, XmDIALOG_FILTER_TEXT));
    XtAddCallback(box, XmNokCallback, &XmFileDialog::approve, this);
    XtAddCallback(box, XmNcancelCallback, &XmFileDialog::cancel, this);
    XtManageChild(box);
}

/**
Lists the files of the folder being shown that the filters accept: the
file list of the box, as its default procedure does with its pattern.
*/
void XmFileDialog::searchFiles(Widget box, XtPointer callData)
{
    XmFileSelectionBoxCallbackStruct* search =
        static_cast<XmFileSelectionBoxCallbackStruct*>(callData);
    XtPointer userData = nullptr;
    XtVaGetValues(box, XmNuserData, &userData, nullptr);
    XmFileDialog* self = static_cast<XmFileDialog*>(userData);

    java::String folder = withoutTrailingSlash(
        XmWidgetSupport::toText(search->dir));
    if ( self != nullptr ) {
        self->listedFolder = folder;
    }
    java::ArrayList<java::String> folders;
    java::ArrayList<java::String> files;
    FolderListing::list(folder, self != nullptr ? self->filters :
                        java::ArrayList<FileSuffixFilter>(), folders, files);

    java::ArrayList<XmString> items;
    for ( size_t i = 0; i < files.size(); i++ ) {
        // Relative to the folder, as the path mode of the box asks
        items.add(XmWidgetSupport::createString(files.get(i)));
    }
    XtVaSetValues(box,
                  XmNfileListItems, items.isEmpty() ? nullptr : ArrayListStorage::data(items),
                  XmNfileListItemCount, static_cast<int>(items.size()),
                  XmNlistUpdated, True, nullptr);
    for ( size_t i = 0; i < items.size(); i++ ) {
        XmStringFree(items.get(i));
    }
}

void XmFileDialog::approve(Widget, XtPointer clientData, XtPointer callData)
{
    XmFileDialog* self = static_cast<XmFileDialog*>(clientData);
    XmFileSelectionBoxCallbackStruct* selection =
        static_cast<XmFileSelectionBoxCallbackStruct*>(callData);
    java::String chosen = XmWidgetSupport::toText(selection->value);
    if ( chosen.isEmpty() ) {
        return;
    }
    // Relative to the folder being listed. Not to the dir of the callback
    // data: LessTif (i.e. 0.76 on Debian 1.1) calls the OK callback with the
    // data of a selection box, without the fields of a file selection box
    if ( chosen.charAt(0) != '/' ) {
        chosen = self->listedFolder + "/" + chosen;
    }
    // A folder typed in the field is opened, as JFileChooser does
    if ( FolderListing::isFolder(chosen) ) {
        XmString directory = XmWidgetSupport::createString(
            FolderListing::normalizeFolder(chosen));
        XtVaSetValues(self->box, XmNdirectory, directory, nullptr);
        XmStringFree(directory);
        return;
    }
    self->path = chosen;
    self->approved = true;
    self->done = true;
}

void XmFileDialog::cancel(Widget, XtPointer clientData, XtPointer)
{
    XmFileDialog* self = static_cast<XmFileDialog*>(clientData);
    self->approved = false;
    self->done = true;
}

void XmFileDialog::closeRequested(void* clientData)
{
    XmFileDialog* self = static_cast<XmFileDialog*>(clientData);
    self->approved = false;
    self->done = true;
}
