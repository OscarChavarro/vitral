#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/FileReader.h"
#include "java/io/FileNotFoundException.h"
#include "java/io/FileOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "vsdk/toolkit/io/image/RGBColorPalettePersistence.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "model/ApplicationModel.h"
#include "model/DrawingArea.h"
#include "model/InteractionMode.h"
#include "model/Scene.h"
#include "model/history/EditHistory.h"
#include "model/history/SceneHistory.h"
#include "application/commands/GuiEventExecutor.h"
#include "io/FileSuffixFilter.h"

GuiEventExecutor::GuiEventExecutor(ApplicationModel* model,
                                   Presenter* presenter)
    : model(model), presenter(presenter),
      geometryCreationCommands(model, presenter)
{
}

Scene* GuiEventExecutor::scene() const
{
    return model->getScene();
}

String GuiEventExecutor::message(const char* id) const
{
    // Without I18N context the identifier itself is shown, as
    // `Widget::getMessage` does for unknown messages
    Widget* context = model->getI18nContext();
    return context != NULL ? context->getMessage(id) : String(id);
}

BOOLEAN GuiEventExecutor::executeCommand(const String& label)
{
    return execute(label) == CommandResult::DONE;
}

CommandResult GuiEventExecutor::execute(
    const String& label)
{
    SceneHistory* history = model->getEditHistory()->getSceneHistory();
    CommandResult result;

    history->begin();
    try {
        result = executeModelCommand(label);
    }
    catch ( ... ) {
        history->end(label, FALSE);
        throw;
    }
    history->end(label, FALSE);
    return result;
}

CommandResult GuiEventExecutor::executeModelCommand(
    const String& label)
{
    Light* light;
    CommandResult result;

    //- CREATE --------------------------------------------------------
    result = geometryCreationCommands.execute(label);
    if ( result != CommandResult::NOT_HANDLED ) {
        return result;
    }

    if ( label.equals("IDC_CREATE_PROJECTED_VIEWS") ) {
        model->getDrawingArea()->setProjectedViewsDebugRequested(TRUE);
    }
    else if ( label.equals("IDC_CREATE_OMNILIGHT") ) {
        light = model->addNewLight();
        if ( light == NULL ) {
            Logger::reportMessage("GuiEventExecutor", Logger::WARNING,
                "execute", "No visible viewport where to create the light");
            return CommandResult::FAILED;
        }
    }
    //- RENDERING -----------------------------------------------------
    else if ( label.equals("IDC_RENDERING_OBTAINZBUFFERIMAGE") ) {
        presenter->showStatusMessage(message("IDM_PENDING_ZBUFFER_COLOR_IMAGE"));
        model->getDrawingArea()->setColorCaptureRequested(TRUE);
    }
    else if ( label.equals("IDC_RENDERING_OBTAINZBUFFERDEPTHMAP") ) {
        presenter->showStatusMessage(message("IDM_PENDING_ZBUFFER_DEPTH"));
        model->getDrawingArea()->setDepthCaptureRequested(TRUE);
    }
    else if ( label.equals("IDC_RENDERING_OBTAINCONTOURNS") ) {
        presenter->showStatusMessage(message("IDM_PENDING_CONTOURNS"));
        model->getDrawingArea()->setDepthCaptureRequested(TRUE);
        model->getDrawingArea()->setContoursRequested(TRUE);
    }
    //-----------------------------------------------------------------
    else if ( label.equals("IDC_OTHERS_CYCLE_BACKGROUND") ) {
        scene()->rotateBackground();
    }
    else if ( label.equals("IDC_OTHERS_TOGGLE_TEST_CORRIDOR") ) {
        scene()->showCorridor = !scene()->showCorridor;
    }
    else if ( label.equals("IDC_OTHERS_TOGGLE_GRID") ) {
        model->getDrawingArea()->toggleSelectedViewportGrid();
    }
    else if ( label.equals("IDC_OTHERS_PRINT_SCENE_ON_CONSOLE") ) {
        scene()->print();
    }
    //-----------------------------------------------------------------
    else if ( label.equals("IDC_TOOLS_CAMERA") ) {
        presenter->showStatusMessage(message("IDM_CAMERA_MODE"));
        model->getDrawingArea()->setInteractionMode(InteractionMode::CAMERA);
    }
    else if ( label.equals("IDC_TOOLS_SELECT") ) {
        presenter->showStatusMessage(message("IDM_SELECTION_MODE"));
        model->getDrawingArea()->setInteractionMode(InteractionMode::SELECT);
    }
    else if ( label.equals("IDC_TOOLS_TRANSLATE") ) {
        presenter->showStatusMessage(message("IDM_TRANSLATION_MODE"));
        model->getDrawingArea()->setInteractionMode(InteractionMode::TRANSLATE);
    }
    else if ( label.equals("IDC_TOOLS_ROTATE") ) {
        presenter->showStatusMessage(message("IDM_ROTATION_MODE"));
        model->getDrawingArea()->setInteractionMode(InteractionMode::ROTATE);
    }
    else if ( label.equals("IDC_TOOLS_SCALE") ) {
        presenter->showStatusMessage(message("IDM_SCALE_MODE"));
        model->getDrawingArea()->setInteractionMode(InteractionMode::SCALE);
    }
    else if ( label.equals("IDC_TOOLS_RAY") ) {
        model->setWithVisualDebugRay(!model->isWithVisualDebugRay());
    }
    else if ( label.equals("IDC_NEW_VIEW") ) {
        model->getDrawingArea()->addViewport();
    }
    else if ( label.equals("IDC_DEL_VIEW") ) {
        model->getDrawingArea()->removeLastViewport();
    }
    else {
        return CommandResult::NOT_HANDLED;
    }
    return CommandResult::DONE;
}

String GuiEventExecutor::importSummary(const File& file,
    const ArrayList<String>& warnings)
{
    if ( warnings.size() == 0 ) {
        return file.getName() + " imported";
    }
    // The warnings start with the name of the file
    const char* count = " warnings, the first: ";
    if ( warnings.size() == 1 ) {
        count = " warning: ";
    }
    return String("Imported with ") +
        String::valueOf((long)warnings.size()) + count + warnings.get(0);
}

BOOLEAN GuiEventExecutor::importObjects(const File& file,
                                     ArrayList<String>* messages)
{
    if ( !file.canRead() ) {
        if ( messages != NULL ) {
            messages->add(file.getName() + " can not be read");
        }
        return FALSE;
    }
    if ( FileSuffixFilter::getSuffix(file.getName()).equals("ray") ) {
        scene()->importMitScene(file);
        model->getEditHistory()->getSceneHistory()->clear();
        model->useImportedSceneCameraInViewports();
        model->setWithVisualDebugRay(FALSE);
        return TRUE;
    }
    SceneHistory* history = model->getEditHistory()->getSceneHistory();

    ArrayList<String> warnings;
    String problem;
    BOOLEAN withCamera = FALSE;
    history->begin();
    try {
        withCamera = scene()->importEnvironment(file, &warnings, &problem);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        history->end(String("Import of ") + file.getName(), FALSE);
        throw;
    }
#endif
    history->end(String("Import of ") + file.getName(), FALSE);
    if ( !problem.isEmpty() ) {
        // The scene is as it was: nothing was recorded (where Java and the
        // C++ port catch an IOException)
        presenter->showStatusMessage(problem);
        if ( messages != NULL ) {
            messages->add(problem);
        }
        return FALSE;
    }
    if ( withCamera ) {
        model->useImportedSceneCameraInViewports();
    }
    long i;
    for ( i = 0; i < warnings.size(); i++ ) {
        Logger::reportMessage("GuiEventExecutor", Logger::WARNING, "importObjects", warnings.get(i));
        if ( messages != NULL ) {
            messages->add(warnings.get(i));
        }
    }
    presenter->showStatusMessage(importSummary(file, warnings));
    return TRUE;
}

BOOLEAN GuiEventExecutor::exportObjects(const File& file,
                                     ExportFormat format)
{
    try {
        FileOutputStream fos(file.getPath().c_str());
        if ( !file.canWrite() ) {
            return FALSE;
        }

        switch ( format ) {
          case ExportFormat::OBJ:
            EnvironmentPersistence::exportEnvironmentObj(fos, scene()->scene);
            break;
          case ExportFormat::GTS:
            EnvironmentPersistence::exportEnvironmentGts(fos, scene()->scene);
            break;
          default:
            EnvironmentPersistence::exportEnvironmentVtk(fos, scene()->scene);
            break;
        }

        fos.close();
        return TRUE;
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const FileNotFoundException & ) {
        return FALSE;
    }
#endif
}

BOOLEAN GuiEventExecutor::loadPalette(const File& file)
{
    if ( !file.canRead() ) {
        return FALSE;
    }
    FileReader source(file);
    model->setPalette(RGBColorPalettePersistence::importGimpPalette(source));
    source.close();
    return TRUE;
}

const Class GuiEventExecutor::CLASS = { "GuiEventExecutor", &CommandListener::CLASS };

const Class *
GuiEventExecutor::getClass() const
{
    return &CLASS;
}
