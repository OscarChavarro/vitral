#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"

const Class GuiViewerController::CLASS = { "GuiViewerController", &Controller::CLASS };

const Class *
GuiViewerController::getClass() const
{
    return &CLASS;
}

GuiViewerController::~GuiViewerController()
{
}

void
GuiViewerController::selectElement(const String & /*elementName*/, const String & /*type*/)
{
}

void
GuiViewerController::unselectAllElements()
{
}

void
GuiViewerController::setGuiViewerListener(GuiViewerListener * /*listener*/)
{
}
