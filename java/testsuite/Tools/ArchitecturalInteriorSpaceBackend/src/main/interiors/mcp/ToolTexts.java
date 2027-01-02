package interiors.mcp;

import java.util.HashMap;
import java.util.Map;

/** What the agents read: the guide, and what each tool and each argument is */
final class ToolTexts
{
    static final String INSTRUCTIONS = """
        Interiors of buildings of one floor: rooms, corridors, doors, windows, furniture, lights and sound. Each \
        environment is kept in the disk, and each accepted command is saved at once.

        - Units are meters and degrees. X goes to the right, Y up in the plan, Z up; the floor is at z = 0.
        - Begin with environment_create, or environment_describe of one that exists. Both give a `revision`. Each \
        command needs the last revision that you have seen and gives the next one, so send the commands of one \
        environment one after the other, or many of them in one `batch`. With `staleRevision` somebody else changed \
        it: look again at what you need, and repeat with the revision of the answer.
        - The sizes of a room are its inner air. Between two rooms there is one wall of 0.15 m: put the second room at \
        about that distance from the first one, and it goes to its place by itself. Everything goes to a grid of \
        0.05 m. Spaces do not overlap, unless `join` makes them one.
        - A room with a rectangle has wall-1 at the south (from the west to the east), wall-2 at the east (to the \
        north), wall-3 at the north (to the west) and wall-4 at the west (to the south). The distance of an opening \
        goes from the start of its wall to the nearest edge of the opening.
        - A door is put once, in the wall of one of its two rooms, and it crosses to the other one. It must fit in \
        both walls.
        - A corridor goes along its axis, and opens by itself to the rooms in front of its two ends. Rooms at its \
        sides need a door each one.
        - To see the result use view_plan, which has the ids of everything. environment_validate tells where the \
        openings lead to, and what has no door or no light.
        - The light is computed only when it is asked for: radiosity_start and then radiosity_status.
        - For the sound, bsp_build divides the space in convex cells, and bsp_describe tells what each one has.
        - What was refused changed nothing. `undo` takes back the last command.""";

    private static final String ENVIRONMENT = "Name of the environment";
    private static final String ELEMENT = "Id of the element, as room-1";
    private static final String NAME = "Name for people; without it, one is given";
    private static final String SNAP = "false to leave it out of the grid of 0.05 m, and where it was asked for. " +
        "Default: true";
    private static final String JOIN = "true to let it overlap other rooms or corridors, and be one air with them. " +
        "Default: false";
    private static final String HEIGHT = "Inner height. Default: the one of the environment, 2.7";
    private static final String MATERIAL = "Id of a material of material_list";
    private static final String POSITION = "Its place, in meters";
    private static final String DEVICE = "gpu (default) or cpu, which is much slower";

    private static final Map<String, ToolText> TEXTS = new HashMap<>();

    static {
        addEnvironments();
        addSpaces();
        addEdits();
        addMaterials();
        addContent();
        addSound();
        addViews();
    }

    private ToolTexts()
    {
    }

    static ToolText get(String tool)
    {
        ToolText text = TEXTS.get(tool);
        if ( text == null ) {
            throw new IllegalStateException("Nothing says what " + tool + " does");
        }
        return text;
    }

    private static ToolText add(String tool, String description)
    {
        ToolText text = ToolText.of(description);
        TEXTS.put(tool, text);
        return text;
    }

    private static void addEnvironments()
    {
        add("environment_list", "The environments that exist, with the files that were made from each one and " +
            "whether they are old (isStale).");
        add("environment_create", "Makes an environment without rooms, and gives its revision.")
            .needs("environment", "Its name: 1 to 64 letters, digits, - and _");
        add("environment_describe", "The whole description of an environment, or only some of its elements, with its " +
            "revision. It is long in a large building: ask for a kind or for some ids when that is enough.")
            .needs("environment", ENVIRONMENT)
            .field("elements", "Only the elements with these ids")
            .field("kind", "Only one kind: room, corridor, partition, opening, paint, furniture, light, source, " +
                "microphone or set");
        add("environment_validate", "Whether the building can be made, how many rooms, corridors and polygons it has " +
            "(only the building, for the sound: without furniture nor lights), where each opening leads to (to is " +
            "missing for the outside), which rooms nobody can arrive to (separated), which ones have no light " +
            "(dark), and the files made from it.")
            .needs("environment", ENVIRONMENT);
        add("undo", "Takes back the last command, of whoever did it.")
            .needs("environment", ENVIRONMENT)
            .field("revision", "The last revision that you have seen");
        add("redo", "Does again what was just undone.")
            .needs("environment", ENVIRONMENT)
            .field("revision", "The last revision that you have seen");
        add("environment_update", "Changes the values of the whole environment that are given.")
            .field("name", "Title for people. The name that the tools use does not change")
            .field("wallThickness", "Of all the walls. Default: 0.15")
            .field("floorThickness", "Default: 0.2")
            .field("ceilingThickness", "Default: 0.2")
            .field("defaultHeight", "Height of the next rooms. Default: 2.7");
        add("batch", "Several commands that are done, saved and undone as one: all of them, or none. The best way to " +
            "make a building: each one can use the ids that the ones before it make. The numbers of the ids follow " +
            "one count for all the kinds: with an empty environment, two rooms and a door are room-1, room-2 and " +
            "opening-3. A corridor takes one number, and one more for each end that opens.")
            .needs("commands", "Each one has `command`, the name of a tool that edits, and the arguments of that " +
                "tool without environment nor revision");
    }

    private static void addSpaces()
    {
        add("room_add", "Adds a rectangular room.")
            .field("x", "West side of its inner air")
            .field("y", "South side of its inner air")
            .field("sizeX", "Inner size from the west to the east")
            .field("sizeY", "Inner size from the south to the north")
            .field("height", HEIGHT).field("name", NAME).field("snap", SNAP).field("join", JOIN);
        add("room_add_polygon", "Adds a room with any outline, as an L.")
            .needs("outline", "Corners of its inner air, in order. wall-1 begins in the first one; when they are " +
                "clockwise, the order is turned")
            .field("height", HEIGHT).field("name", NAME).field("snap", SNAP).field("join", JOIN);
        add("corridor_add", "Adds a corridor along an axis, with one or more turns. Add it after the rooms of its " +
            "ends: an end that is near a wall goes to it and opens there. Its walls are right-1, left-1... at the " +
            "sides of each part, and start and end.")
            .needs("axis", "Points of its middle line, two at least")
            .field("width", "Inner width. Default: 1.6")
            .field("height", HEIGHT).field("name", NAME)
            .field("openStart", "Whether it opens to the room in front of its start. Default: true")
            .field("openEnd", "The same for its end. Default: true")
            .field("snap", SNAP).field("join", JOIN);
        add("partition_add", "Adds a wall inside a room, or a counter when it is low.")
            .needs("start", "Where its middle line begins").needs("end", "Where it ends. It can touch the walls")
            .field("thickness", "Default: 0.1")
            .field("height", "Default: until the ceiling")
            .field("name", NAME).field("snap", SNAP);
        add("opening_add", "Adds a door, a window or a passage without a door, in a wall. It crosses to the room at " +
            "the other side, or to the outside.")
            .needs("kind", "door (0.9 x 2.1), window (1.2 x 1.2, at 0.9 of the floor) or passage (1.2 x 2.1)")
            .needs("host", "Id of the room, corridor or partition that has the wall")
            .field("surface", "The wall, as wall-2. Not needed for a partition")
            .field("distance", "From the start of the wall to the opening, 0.05 at least")
            .field("width", "Default: the one of its kind").field("height", "Default: the one of its kind")
            .field("sill", "Height where a window begins. Default: 0.9")
            .field("open", "Whether a door is open. Default: true")
            .field("name", NAME).field("snap", SNAP);
        add("wall_move", "Moves a wall of a room with its openings, so the room grows or shrinks.")
            .needs("element", "Id of the room").needs("surface", "The wall, as wall-2")
            .field("distance", "To the outside of the room; negative to the inside").field("snap", SNAP);
        add("corner_move", "Moves a corner of a room, or a point of the axis of a corridor.")
            .needs("element", ELEMENT).field("corner", "Its number: wall-3 begins in the corner 3")
            .field("x", "New place").field("y", "New place").field("snap", SNAP);
        add("corner_insert", "Divides a wall of a room, or a part of a corridor, in two with a new corner.")
            .needs("element", ELEMENT).field("after", "Number of the corner where the wall begins")
            .field("distance", "From that corner to the new one");
        add("corner_remove", "Takes away a corner: its two walls become one.")
            .needs("element", ELEMENT).field("corner", "Its number");
    }

    private static void addEdits()
    {
        add("element_update", "Changes some properties of an element, with the names of environment_describe. Of a " +
            "room: name, height. Corridor: name, height, width. Partition: name, start, end, thickness, height. " +
            "Opening: name, kind, distance, width, height, sill, open. Paint: name, polygon, material. Furniture: " +
            "name, position, yaw, parameters, acoustic. Light: name, position, yaw, sizeX, sizeY, color, emittance. " +
            "Source: name, position, orientation, sound. Microphone: name, position, orientation. Set: name, members.")
            .needs("element", ELEMENT).needs("properties", "The new values, by their names");
        add("element_move", "Moves an element with what it has: a room with its content, a table with its lamp, a " +
            "set with its microphones. Not for openings, whose distance is changed with element_update.")
            .needs("element", ELEMENT).field("offsetX", "Movement").field("offsetY", "Movement")
            .field("offsetZ", "Movement; 0 for a room").field("snap", SNAP).field("join", JOIN);
        add("element_turn", "Turns a piece of furniture, a light, a source, a microphone or a set around its place.")
            .needs("element", ELEMENT).field("angle", "Degrees, counterclockwise from above")
            .field("axis", "Direction to turn around, only for sources, microphones and sets. Default: the vertical");
        add("element_remove", "Takes away an element, and what cannot be without it: a room with its doors.")
            .needs("element", ELEMENT);
    }

    private static void addMaterials()
    {
        add("material_list", "The materials of an environment, with their reflectance and their name for the sound, " +
            "and the one that each kind of surface has when nothing else is said.")
            .needs("environment", ENVIRONMENT);
        add("material_add", "Adds a material.")
            .needs("id", "Small letters, digits and hyphens").needs("name", "Name for people")
            .needs("reflectance", "Part of the light that it gives back, each color from 0 to 0.9 or a little less")
            .needs("acoustic", "What it is for the sound, as plaster, carpet, wood or glass");
        add("material_update", "Changes the values of a material that are given.")
            .needs("id", MATERIAL).field("name", "Name for people").field("reflectance", "Each color")
            .field("acoustic", "What it is for the sound");
        add("material_remove", "Takes away a material that nothing uses.").needs("id", MATERIAL);
        add("surface_list", "The surfaces of an element with the material that each one shows, and its walls with " +
            "their start, their end and their length.")
            .needs("environment", ENVIRONMENT).needs("element", ELEMENT);
        add("surface_set_material", "Gives a material to a surface or to a group of them.")
            .needs("element", ELEMENT)
            .needs("surface", "As floor, ceiling, wall-2, or the group walls; the ones of an element are in " +
                "surface_list")
            .needs("material", MATERIAL);
        add("surface_clear", "Gives back to a surface, or to a group, its usual material.")
            .needs("element", ELEMENT).needs("surface", "Its name, or the one of its group");
        add("surface_paint", "Gives a material to a part of a wall.")
            .needs("element", ELEMENT).needs("surface", "The wall, as wall-2")
            .needs("polygon", "Corners over the wall: the distance from its start, and the height")
            .needs("material", MATERIAL).field("name", NAME);
        add("default_set_material", "Changes the material of all the surfaces of a kind that have no other one.")
            .needs("kind", "Kind of surface").needs("material", MATERIAL);
    }

    private static void addContent()
    {
        add("catalog_list", "The furniture that there is: kind, place (floor or wall), sizes (usual, smallest and " +
            "largest), and surfaces with their usual material.");
        add("furniture_add", "Puts a piece of furniture. Pieces do not overlap, nor block a door.")
            .needs("kind", "As in catalog_list")
            .needs("position", "Middle of its rectangle in the floor. What is for a wall goes to the nearest one, at " +
                "less than 1 m, and z is the height of its lower side")
            .field("yaw", "Degrees. With 0 its front looks to the south (-Y). Default: 0")
            .field("parameters", "Sizes, in meters, that are not the usual ones")
            .field("materials", "Materials of its surfaces that are not the usual ones")
            .field("acoustic", "Whether the sound has it. Default: true")
            .field("name", NAME).field("snap", SNAP);
        add("light_add", "Adds a light. A ceilingPanel is for most rooms: one for each 10 to 15 square meters.")
            .needs("kind", "ceilingPanel and hangingLamp hang from the ceiling; lamp is in the air; deskLamp is over " +
                "the furniture or the floor; daylight is the light of a window")
            .field("window", "Id of the window, only for daylight, which has no position nor size")
            .field("position", "Its middle. The z of a ceilingPanel and of a deskLamp is found alone: give 0")
            .field("yaw", "Degrees. Default: 0")
            .field("sizeX", "Default: 0.6; 0.4 for a hangingLamp and 0.2 for a deskLamp").field("sizeY", "As sizeX")
            .field("color", "Each one from 0 to 1. Default: white")
            .field("emittance", "Watts for each square meter. Default: 100; 300 for a deskLamp")
            .field("name", NAME);
    }

    private static void addSound()
    {
        String orientation = "Degrees. With yaw 0 it looks to +X, and with 90 to +Y. Default: all 0";
        add("sound_list", "The files that a source can play. Without text, what is directly in a folder; with it, " +
            "all the files of that folder and of the ones inside whose path has the text, with the names of their " +
            "folders. At most 100.")
            .field("folder", "Path of a folder that this tool gave. Default: the whole collection")
            .field("text", "Part of the path to look for, as rain or voice");
        add("source_add", "Adds a source of sound.")
            .needs("position", POSITION + "; a person speaks at z = 1.5").field("orientation", orientation)
            .field("sound", "Path of its file, exactly as sound_list gives it in `sound`").field("name", NAME);
        add("source_set_sound", "Gives a file to a source.")
            .needs("element", "Id of the source")
            .field("sound", "Path of its file, exactly as sound_list gives it. Without it, the source has none");
        add("microphone_add", "Adds a microphone.")
            .needs("position", POSITION).field("orientation", orientation).field("name", NAME);
        add("head_add", "Adds a head with a microphone in each ear, to hear as a person.")
            .needs("position", "Between its ears; z = 1.6 for who stands")
            .field("yaw", "Where it looks to: 0 is +X, and 90 is +Y. Default: 0").field("name", NAME);
        add("microphone_set_add", "Joins microphones, to move them as one.")
            .field("members", "Ids of microphones that are in no set").field("name", NAME);
        add("microphone_set_ungroup", "Takes away a set, or a head, and leaves its microphones.")
            .needs("element", "Id of the set");
    }

    private static void addViews()
    {
        add("view_plan", "Image of the building from above, with the ids and sizes of its rooms, the numbers of the " +
            "openings (door in orange, window in blue) and a grid in meters. The names of the walls and the numbers " +
            "of the furniture (brown) and the lights (yellow) are there when they fit: ask for one room, or for a " +
            "larger image.")
            .needs("environment", ENVIRONMENT).field("space", "Id of the only room or corridor to see whole")
            .field("size", "Larger side of the image, in pixels, from 200 to 2000. Default: 1000");
        add("view_image", "Image of the environment with its light, computed for it: some seconds, or more in a " +
            "large building. Without position and target, the whole building is seen from above, without " +
            "ceilings; the lights of the ceiling are then thin lines. When the state " +
            "is running, ask again with the same arguments to receive it.")
            .needs("environment", ENVIRONMENT)
            .field("position", "Of the eye; z = 1.6 for who stands").field("target", "Point to look at")
            .field("fieldOfView", "Degrees of the shorter side of the image. Default: 60")
            .field("width", "Pixels, from 200 to 2000. Default: 1000").field("height", "The same. Default: 750")
            .field("quality", "draft (default) or final").field("device", DEVICE)
            .field("waitSeconds", "Waits for the image this long at most, from 0 to 50. Default: 45");
        add("mgf_export", "Writes scene.mgf, the model with its materials and lights, in the folder of the " +
            "environment. radiosity_start does it too.").needs("environment", ENVIRONMENT);
        add("radiosity_start", "Begins to compute all the light of an environment as it is now, and gives the job. " +
            "The result is saved as radiosity.wrl, which the page shows. Each room needs a light.")
            .needs("environment", ENVIRONMENT).field("quality", "draft (default) or final").field("device", DEVICE);
        add("radiosity_status", "How a calculation goes: queued, running, done, failed or canceled.")
            .needs("job", "The one that radiosity_start gave")
            .field("waitSeconds", "Waits for its end this long at most, from 0 to 50. Default: 0");
        add("bsp_build", "Divides the space of an environment as it is now in convex cells that no surface crosses, " +
            "for the model of its sound, and saves them in bsp.json. Pieces of furniture are boxes; lights, sources " +
            "and microphones do not enter.").needs("environment", ENVIRONMENT)
            .field("walls", "true to have also the outside of the walls. Default: false, only what looks to inner air")
            .field("furniture", "false to leave out all the furniture. Default: true, the pieces that are acoustic");
        add("bsp_describe", "What the last bsp_build gave: how many cells there are of each kind, and the cell where " +
            "each source and microphone is now. With `leaf` or `point`, that cell: its box, its volume and the " +
            "surfaces in its sides. When file.isStale is true, the environment changed after it.")
            .needs("environment", ENVIRONMENT).field("leaf", "Number of the cell, from 0")
            .field("point", "A place, to have the cell that it is in");
        add("radiosity_cancel", "Stops a calculation.").needs("job", "The one that radiosity_start gave");
    }
}
