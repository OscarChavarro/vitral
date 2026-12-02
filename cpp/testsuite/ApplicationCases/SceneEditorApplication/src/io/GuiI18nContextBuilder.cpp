#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/TreeMap.txx"
#include <cstdio>
#include "java/io/IOException.h"
#include "java/nio/file/Files.h"

#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetButtonGroup.h"
#include "vsdk/toolkit/gui/widget/WidgetCommand.h"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuItem.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/io/gui/DialogPersistence.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "io/GuiJsonReader.h"
#include "io/GuiI18nContextBuilder.h"

namespace {

WidgetMenu* buildMenu(Widget* context, const GuiNode& definition,
                      bool registerChildPopups)
{
    WidgetMenu* menu = new WidgetMenu(context);
    menu->setName(definition.name.c_str());

    for ( long i = 0; i < definition.children.size(); i++ ) {
        const GuiNode& child = definition.children.get(i);
        if ( child.type.equals("menu") ) {
            WidgetMenu* childMenu =
                buildMenu(context, child, registerChildPopups);
            if ( registerChildPopups ) {
                context->addPopupMenu(childMenu);
            }
            menu->addChild(childMenu);
            continue;
        }
        WidgetMenuItem* item = new WidgetMenuItem(context);
        if ( !child.name.isEmpty() ) {
            item->setName(child.name.c_str());
        }
        for ( long j = 0; j < child.modifiers.size(); j++ ) {
            item->addModifier(child.modifiers.get(j).c_str());
        }
        menu->addChild(item);
    }
    return menu;
}

/**
@return the image of a file of the definition, or null if it can not be
read (reporting it, as Java)
*/
java::File imageFile(const java::String& globalDataPath,
                     const java::String& filename)
{
    return java::File((globalDataPath + "/" + filename).c_str());
}

void reportUnreadable(const java::String& filename)
{
    fprintf(stderr, "Warning: could not read the image file \"%s\".\n",
            filename.c_str());
}

RGBAImageUncompressed* loadIcon(const java::String& globalDataPath,
                                const GuiCommand& command, const char* field)
{
    if ( !command.has(field) ) {
        return nullptr;
    }
    java::String filename = command.get(field);
    java::File file = imageFile(globalDataPath, filename);
    RGBAImageUncompressed* image =
        file.canRead() ? ImagePersistence::importRGBA(file) : nullptr;
    if ( image == nullptr ) {
        reportUnreadable(filename);
    }
    return image;
}

RGBImageUncompressed* loadMask(const java::String& globalDataPath,
                               const GuiCommand& command, const char* field)
{
    if ( !command.has(field) ) {
        return nullptr;
    }
    java::String filename = command.get(field);
    java::File file = imageFile(globalDataPath, filename);
    RGBImageUncompressed* image =
        file.canRead() ? ImagePersistence::importRGB(file) : nullptr;
    if ( image == nullptr ) {
        reportUnreadable(filename);
    }
    return image;
}

void importCommands(Widget* context, const java::String& json,
                    const java::String& globalDataPath)
{
    const java::ArrayList<GuiCommand> commands = GuiJsonReader(json).readCommands();
    for ( long i = 0; i < commands.size(); i++ ) {
        const GuiCommand& definition = commands.get(i);
        WidgetCommand* command = new WidgetCommand();
        command->setId(definition.id.c_str());
        command->setName(definition.get("name").c_str());
        command->setBrief(definition.get("brief").c_str());
        for ( long j = 0; j < definition.help.size(); j++ ) {
            command->appendToHelp(definition.help.get(j).c_str());
        }

        command->setIcon(loadIcon(globalDataPath, definition, "icon"));
        command->setSecondaryIcon(
            loadIcon(globalDataPath, definition, "secondaryIcon"));
        command->setIconTransparency(
            loadMask(globalDataPath, definition, "iconTransparency"));
        command->setSecondaryIconTransparency(
            loadMask(globalDataPath, definition, "secondaryIconTransparency"));
        command->applyTransparency();
        command->applySecondTransparency();

        context->addCommand(command);
    }
}

void importButtonGroups(Widget* context, const java::String& json)
{
    const java::ArrayList<GuiButtonGroup> groups =
        GuiJsonReader(json).readButtonGroups();
    for ( long i = 0; i < groups.size(); i++ ) {
        WidgetButtonGroup* group = new WidgetButtonGroup(context);
        group->setName(groups.get(i).name.c_str());
        group->setShowIcons(groups.get(i).showIcons);
        group->setShowText(groups.get(i).showText);
        group->setTitle(groups.get(i).showTitle);
        group->setDirection(groups.get(i).horizontal ?
            WidgetButtonGroup::HORIZONTAL : WidgetButtonGroup::VERTICAL);
        for ( long j = 0; j < groups.get(i).commands.size(); j++ ) {
            group->addCommandByName(groups.get(i).commands.get(j).c_str());
        }
        context->addButtonGroup(group);
    }
}

}

Widget* GuiI18nContextBuilder::build(const java::String& json,
                                     const java::String& globalDataPath)
{
    Widget* context = new Widget();

    importCommands(context, json, globalDataPath);
    context->setMenubar(buildMenu(context, GuiJsonReader(json).readMenuBar(),
                                  true));

    const java::ArrayList<GuiNode> popups = GuiJsonReader(json).readPopups();
    for ( long i = 0; i < popups.size(); i++ ) {
        context->addPopupMenu(buildMenu(context, popups.get(i), true));
    }

    importButtonGroups(context, json);

    const java::TreeMap<java::String, java::String> messages =
        GuiJsonReader(json).readMessages();
    java::ArrayList<java::String > messagesKeys(messages.keySet());
    java::ArrayList<java::String > messagesValues = messages.values();
    for ( long message = 0; message < messagesKeys.size(); message++ ) {
        context->addMessage(messagesKeys.get(message).c_str(),
                            messagesValues.get(message).c_str());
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
        DialogPersistence::importDialogs(dialogsJson.c_str(), context);
    }
    catch ( const java::IllegalArgumentException& e ) {
        delete context;
        throw VSDKFatalException(e.getMessage().c_str());
    }
    return context;
}
