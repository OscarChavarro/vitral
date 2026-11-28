import type { InputStream } from "@vitral/base/java/io/InputStream";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { PersistenceElement } from "../PersistenceElement.js";

/** Java's package-private `_Reader3dsMaterialMapping`. */
export class _Reader3dsMaterialMapping extends PersistenceElement {
    public materialName: string | null = null;
    public textureFilename: string | null = null;
    public associatedTriangles: Int32Array | null = null;
}

/**
Java's package-private `_Reader3dsChunk`: a chunk header. As in Java, the id is
read with \`readSignedShortLE\`, so an id at or above 0x8000 is negative and
never equals the constant that names it.
*/
export class _Reader3dsChunk extends PersistenceElement {
    //=======================================================================
    public id: number;
    public length: number;
    public static readonly ID_MAIN = 0x4d4d;
    public static readonly ID_MESH = 0x3d3d;
    public static readonly ID_BACKGROUND_COLOR = 0x1200;
    public static readonly ID_AMBIENT_COLOR = 0x2100;
    public static readonly ID_MATERIAL = 0xafff;
    public static readonly ID_MATERIAL_NAME = 0xa000;
    public static readonly ID_MATERIAL_AMBIENT = 0xa010;
    public static readonly ID_MATERIAL_DIFFUSE = 0xa020;
    public static readonly ID_MATERIAL_SPECULAR = 0xa030;
    public static readonly ID_MATERIAL_SHININESS_EXP = 0xa040;
    public static readonly ID_MATERIAL_SHININESS_KTE = 0xa041;
    public static readonly ID_MATERIAL_TRANSPARENCY = 0xa050;
    public static readonly ID_MATERIAL_TRANSPARENCY_F = 0xa052;
    public static readonly ID_MATERIAL_TRANSPARENCYADD = 0xa083;
    public static readonly ID_MATERIAL_FACEMAP = 0xa088;
    public static readonly ID_MATERIAL_TRANSPARENCY_FI = 0xa08a;
    public static readonly ID_MATERIAL_WIRETHICKNESS = 0xa08e;
    public static readonly ID_MATERIAL_REFLECT_BLUR = 0xa053;
    public static readonly ID_MATERIAL_TWOSIDED = 0xa081;
    public static readonly ID_MATERIAL_WIREON = 0xa085;
    public static readonly ID_MATERIAL_WIRE_THICKNESS = 0xa087;
    public static readonly ID_MATERIAL_SOFTEN = 0xa08c;
    public static readonly ID_MATERIAL_TYPE = 0xa100;
    public static readonly ID_MATERIAL_TEXTURE1 = 0xa200;
    public static readonly ID_MATERIAL_TEXTURE1MASK = 0xa33e;
    public static readonly ID_MATERIAL_TEXTURE2 = 0xa33a;
    public static readonly ID_MATERIAL_TEXTURE2MASK = 0xa340;
    public static readonly ID_MATERIAL_MAPREFLECTION = 0xa220;
    public static readonly ID_MATERIAL_MAPREFLECTIONM = 0xa34c;
    public static readonly ID_MATERIAL_MAPSELFIL = 0xa33d;
    public static readonly ID_MATERIAL_MAPSELFILMASK = 0xa34a;
    public static readonly ID_MATERIAL_AUTOREFLECTION = 0xa310;
    public static readonly ID_MATERIAL_BUMPMAP = 0xa230;
    public static readonly ID_MATERIAL_BUMPMAPMASK = 0xa344;
    public static readonly ID_MATERIAL_MAPOPACITY = 0xa210;
    public static readonly ID_MATERIAL_MAPOPACITYMASK = 0xa342;
    public static readonly ID_MATERIAL_MAPSPECULAR = 0xa204;
    public static readonly ID_MATERIAL_MAPSPECULARMASK = 0xa348;
    public static readonly ID_MATERIAL_MAPSHINE = 0xa33c;
    public static readonly ID_MATERIAL_MAPSHINEMASK = 0xa346;
    public static readonly ID_MATERIAL_MAPFILENAME = 0xa300;
    public static readonly ID_MATERIAL_MAPOPTIONS = 0xa351;
    public static readonly ID_MATERIAL_MAPFILTERBLUR = 0xa353;
    public static readonly ID_MATERIAL_MAP1USCALE = 0xa354;
    public static readonly ID_MATERIAL_MAP1VSCALE = 0xa356;
    public static readonly ID_MATERIAL_MAPUOFFSET = 0xa358;
    public static readonly ID_MATERIAL_MAPVOFFSET = 0xa35a;
    public static readonly ID_MATERIAL_MAPROTANGLE = 0xa35c;
    public static readonly ID_MATERIAL_MAPTINT1A = 0xa360;
    public static readonly ID_MATERIAL_MAPTINT2A = 0xa362;
    public static readonly ID_MATERIAL_MAPTINT1R = 0xa364;
    public static readonly ID_MATERIAL_MAPTINT1G = 0xa366;
    public static readonly ID_MATERIAL_MAPTINT1B = 0xa368;
    public static readonly ID_OBJECT_BLOCK = 0x4000;
    public static readonly ID_TRIANGLE_MESH = 0x4100;
    public static readonly ID_VERTEX_LIST = 0x4110;
    public static readonly ID_TRIANGLE_LIST = 0x4120;
    public static readonly ID_MATERIAL_MAPPING_TABLE = 0x4130;
    public static readonly ID_SMOOTH_LIST = 0x4150;
    public static readonly ID_MAP_LIST = 0x4140;
    public static readonly ID_MATRIX = 0x4160;
    public static readonly ID_TRI_MAPPING_STANDARD = 0x4170;
    public static readonly ID_OBJECT_IS_VISIBLE = 0x4165;
    public static readonly ID_TRI_VERTEX_OPTIONS = 0x4111;
    public static readonly ID_LIGHT = 0x4600;
    public static readonly ID_SPOTLIGHT = 0x4610;
    public static readonly ID_LIT_OFF = 0x4620;
    public static readonly ID_LIT_UNKNOWN_01 = 0x465a;
    public static readonly ID_CAMERA = 0x4700;
    public static readonly ID_OBJECT_UNKNOWN_01 = 0x4710;
    public static readonly ID_OBJECT_UNKNOWN_02 = 0x4720;
    public static readonly ID_EDIT_CONFIG1 = 0x0100;
    public static readonly ID_EDIT_CONFIG2 = 0x3e3d;
    public static readonly ID_EDIT_VIEW_P1 = 0x7012;
    public static readonly ID_EDIT_VIEW_P2 = 0x7011;
    public static readonly ID_EDIT_VIEW_P3 = 0x7020;
    public static readonly ID_TOP = 0x0001;
    public static readonly ID_BOTTOM = 0x0002;
    public static readonly ID_LEFT = 0x0003;
    public static readonly ID_RIGHT = 0x0004;
    public static readonly ID_FRONT = 0x0005;
    public static readonly ID_BACK = 0x0006;
    public static readonly ID_USER = 0x0007;
    public static readonly ID_CAMERA_VIEW = 0xffff;
    public static readonly ID_LIGHT_VIEW = 0x0009;
    public static readonly ID_COLOR_RGB1 = 0x0010;
    public static readonly ID_COLOR_RGB2 = 0x0011;
    public static readonly ID_COLOR_RGB3 = 0x0012;
    public static readonly ID_AMOUNT = 0x0030;
    public static readonly ID_VIEWPORT = 0x7001;
    public static readonly ID_EDIT_UNKNOWN_01 = 0x1100;
    public static readonly ID_EDIT_UNKNOWN_02 = 0x1201;
    public static readonly ID_EDIT_UNKNOWN_03 = 0x1300;
    public static readonly ID_EDIT_UNKNOWN_04 = 0x1400;
    public static readonly ID_EDIT_UNKNOWN_05 = 0x1420;
    public static readonly ID_EDIT_UNKNOWN_06 = 0x1450;
    public static readonly ID_EDIT_UNKNOWN_07 = 0x1500;
    public static readonly ID_EDIT_UNKNOWN_08 = 0x2200;
    public static readonly ID_EDIT_UNKNOWN_09 = 0x2201;
    public static readonly ID_EDIT_UNKNOWN_10 = 0x2210;
    public static readonly ID_EDIT_UNKNOWN_11 = 0x2300;
    public static readonly ID_EDIT_UNKNOWN_12 = 0x2302;
    public static readonly ID_EDIT_UNKNOWN_13 = 0x2000;
    public static readonly ID_EDIT_UNKNOWN_14 = 0x3000;
    public static readonly ID_KEYFRAMER = 0xb000;
    public static readonly ID_KEYFRAMER_FRAMES = 0xb008;
    public static readonly ID_KEYFRAMER_UNKNOWN_01 = 0xb00a;
    public static readonly ID_KEYFRAMER_UNKNOWN_02 = 0xb009;
    public static readonly ID_KEYFRAMER_OBJDES = 0xb002;
    public static readonly ID_KEYFRAMER_OBJHIERARCH = 0xb010;
    public static readonly ID_KEYFRAMER_OBJDUMMYNAME = 0xb011;
    public static readonly ID_KEYFRAMER_OBJUNKNOWN_01 = 0xb013;
    public static readonly ID_KEYFRAMER_OBJUNKNOWN_02 = 0xb014;
    public static readonly ID_KEYFRAMER_OBJUNKNOWN_03 = 0xb015;
    public static readonly ID_KEYFRAMER_OBJPIVOT = 0xb020;
    public static readonly ID_KEYFRAMER_OBJUNKNOWN_04 = 0xb021;
    public static readonly ID_KEYFRAMER_OBJUNKNOWN_05 = 0xb022;
    public static readonly ID_UNKNOWN_01 = 0x0000;
    public static readonly ID_UNKNOWN_02 = 0x000e;
    public static readonly ID_UNKNOWN_03 = 0x0031;
    public static readonly ID_UNKNOWN_04 = 0x003c;
    public static readonly ID_UNKNOWN_05 = 0x003f;
    public static readonly ID_UNKNOWN_06 = 0x0040;
    public static readonly ID_UNKNOWN_07 = 0x0068;
    public static readonly ID_UNKNOWN_08 = 0x0074;
    public static readonly ID_UNKNOWN_09 = 0x00be;
    public static readonly ID_UNKNOWN_10 = 0x00c0;
    public static readonly ID_UNKNOWN_11 = 0x00d3;
    public static readonly ID_UNKNOWN_12 = 0x0182;
    public static readonly ID_UNKNOWN_13 = 0x0402;
    public static readonly ID_UNKNOWN_14 = 0x042c;
    public static readonly ID_UNKNOWN_15 = 0x0500;
    public static readonly ID_UNKNOWN_16 = 0x0800;
    public static readonly ID_UNKNOWN_17 = 0x0a46;
    public static readonly ID_UNKNOWN_18 = 0x0b00;
    public static readonly ID_UNKNOWN_19 = 0x0e70;
    public static readonly ID_UNKNOWN_20 = 0x1101;
    public static readonly ID_UNKNOWN_21 = 0x1301;
    public static readonly ID_UNKNOWN_22 = 0x1410;
    public static readonly ID_UNKNOWN_23 = 0x1430;
    public static readonly ID_UNKNOWN_24 = 0x1440;
    public static readonly ID_UNKNOWN_25 = 0x1460;
    public static readonly ID_UNKNOWN_26 = 0x1470;
    public static readonly ID_UNKNOWN_27 = 0x1734;
    public static readonly ID_UNKNOWN_28 = 0x2301;
    public static readonly ID_UNKNOWN_29 = 0x2303;
    public static readonly ID_UNKNOWN_30 = 0x3238;
    public static readonly ID_UNKNOWN_31 = 0x334b;
    public static readonly ID_UNKNOWN_32 = 0x3d3e;
    public static readonly ID_UNKNOWN_33 = 0x3ecc;
    public static readonly ID_UNKNOWN_34 = 0x3f19;
    public static readonly ID_UNKNOWN_35 = 0x3f80;
    public static readonly ID_UNKNOWN_36 = 0x4010;
    public static readonly ID_UNKNOWN_37 = 0x4011;
    public static readonly ID_UNKNOWN_38 = 0x4012;
    public static readonly ID_UNKNOWN_39 = 0x4014;
    public static readonly ID_UNKNOWN_40 = 0x4015;
    public static readonly ID_UNKNOWN_41 = 0x4016;
    public static readonly ID_UNKNOWN_42 = 0x4017;
    public static readonly ID_UNKNOWN_43 = 0x4181;
    public static readonly ID_UNKNOWN_44 = 0x4182;
    public static readonly ID_UNKNOWN_45 = 0x4190;
    public static readonly ID_UNKNOWN_46 = 0x41fa;
    public static readonly ID_UNKNOWN_47 = 0x434e;
    public static readonly ID_UNKNOWN_48 = 0x4650;
    public static readonly ID_UNKNOWN_49 = 0x5ddc;
    public static readonly ID_UNKNOWN_50 = 0x6769;
    public static readonly ID_UNKNOWN_51 = 0x8000;
    public static readonly ID_UNKNOWN_52 = 0xa080;
    public static readonly ID_UNKNOWN_53 = 0xa082;
    public static readonly ID_UNKNOWN_54 = 0xa084;
    public static readonly ID_UNKNOWN_55 = 0xa240;
    public static readonly ID_UNKNOWN_56 = 0xa250;
    public static readonly ID_UNKNOWN_57 = 0xa320;
    public static readonly ID_UNKNOWN_58 = 0xa321;
    public static readonly ID_UNKNOWN_59 = 0xa322;
    public static readonly ID_UNKNOWN_60 = 0xa324;
    public static readonly ID_UNKNOWN_61 = 0xa325;
    public static readonly ID_UNKNOWN_62 = 0xa326;
    public static readonly ID_UNKNOWN_63 = 0xa328;
    public static readonly ID_UNKNOWN_64 = 0xa32a;
    public static readonly ID_UNKNOWN_65 = 0xa32c;
    public static readonly ID_UNKNOWN_66 = 0xa32d;
    public static readonly ID_UNKNOWN_67 = 0xae6c;
    public static readonly ID_UNKNOWN_68 = 0xc82a;
    public static readonly ID_UNKNOWN_69 = 0xd567;
    public static readonly ID_UNKNOWN_70 = 0xde49;
    public static readonly ID_UNKNOWN_71 = 0xe759;
    public static readonly ID_UNKNOWN_72 = 0xec04;

    //=======================================================================
    public static chunkToString(chunkid: number): string {
        let chunkname: string;

        switch (chunkid) {
            case _Reader3dsChunk.ID_MAIN:
                chunkname = "ID_MAIN";
                break;
            case _Reader3dsChunk.ID_MESH:
                chunkname = "ID_MESH";
                break;
            case _Reader3dsChunk.ID_BACKGROUND_COLOR:
                chunkname = "ID_BACKGROUND_COLOR";
                break;
            case _Reader3dsChunk.ID_AMBIENT_COLOR:
                chunkname = "ID_AMBIENT_COLOR";
                break;
            case _Reader3dsChunk.ID_MATERIAL:
                chunkname = "ID_MATERIAL";
                break;
            case _Reader3dsChunk.ID_MATERIAL_NAME:
                chunkname = "ID_MATERIAL_NAME";
                break;
            case _Reader3dsChunk.ID_MATERIAL_AMBIENT:
                chunkname = "ID_MATERIAL_AMBIENT";
                break;
            case _Reader3dsChunk.ID_MATERIAL_DIFFUSE:
                chunkname = "ID_MATERIAL_DIFFUSE";
                break;
            case _Reader3dsChunk.ID_MATERIAL_SPECULAR:
                chunkname = "ID_MATERIAL_SPECULAR";
                break;
            case _Reader3dsChunk.ID_MATERIAL_SHININESS_EXP:
                chunkname = "ID_MATERIAL_SHININESS_EXP";
                break;
            case _Reader3dsChunk.ID_MATERIAL_SHININESS_KTE:
                chunkname = "ID_MATERIAL_SHININESS_KTE";
                break;
            case _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY:
                chunkname = "ID_MATERIAL_TRANSPARENCY";
                break;
            case _Reader3dsChunk.ID_MATERIAL_TRANSPARENCYADD:
                chunkname = "ID_MATERIAL_TRANSPARENCYADD";
                break;
            case _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY_F:
                chunkname = "ID_MATERIAL_TRANSPARENCY_F";
                break;
            case _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY_FI:
                chunkname = "ID_MATERIAL_TRANSPARENCY_FI";
                break;
            case _Reader3dsChunk.ID_MATERIAL_REFLECT_BLUR:
                chunkname = "ID_MATERIAL_REFLECT_BLUR";
                break;
            case _Reader3dsChunk.ID_MATERIAL_WIRETHICKNESS:
                chunkname = "ID_MATERIAL_WIRETHICKNESS";
                break;
            case _Reader3dsChunk.ID_MATERIAL_FACEMAP:
                chunkname = "ID_MATERIAL_FACEMAP";
                break;
            case _Reader3dsChunk.ID_MATERIAL_TWOSIDED:
                chunkname = "ID_MATERIAL_TWOSIDED";
                break;
            case _Reader3dsChunk.ID_MATERIAL_WIREON:
                chunkname = "ID_MATERIAL_WIREON";
                break;
            case _Reader3dsChunk.ID_MATERIAL_WIRE_THICKNESS:
                chunkname = "ID_MATERIAL_WIRE_THICKNESS";
                break;
            case _Reader3dsChunk.ID_MATERIAL_SOFTEN:
                chunkname = "ID_MATERIAL_SOFTEN";
                break;
            case _Reader3dsChunk.ID_MATERIAL_TYPE:
                chunkname = "ID_MATERIAL_TYPE";
                break;
            case _Reader3dsChunk.ID_MATERIAL_TEXTURE1:
                chunkname = "ID_MATERIAL_TEXTURE1";
                break;
            case _Reader3dsChunk.ID_MATERIAL_TEXTURE1MASK:
                chunkname = "ID_MATERIAL_TEXTURE1MASK";
                break;
            case _Reader3dsChunk.ID_MATERIAL_TEXTURE2:
                chunkname = "ID_MATERIAL_TEXTURE2";
                break;
            case _Reader3dsChunk.ID_MATERIAL_TEXTURE2MASK:
                chunkname = "ID_MATERIAL_TEXTURE2MASK";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPREFLECTION:
                chunkname = "ID_MATERIAL_MAPREFLECTION";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPREFLECTIONM:
                chunkname = "ID_MATERIAL_MAPREFLECTIONM";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPSELFIL:
                chunkname = "ID_MATERIAL_MAPSELFIL";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPSELFILMASK:
                chunkname = "ID_MATERIAL_MAPSELFILMASK";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPFILENAME:
                chunkname = "ID_MATERIAL_MAPFILENAME";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPOPTIONS:
                chunkname = "ID_MATERIAL_MAPOPTIONS";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPFILTERBLUR:
                chunkname = "ID_MATERIAL_MAPFILTERBLUR";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPUOFFSET:
                chunkname = "ID_MATERIAL_MAPUOFFSET";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPVOFFSET:
                chunkname = "ID_MATERIAL_MAPVOFFSET";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAP1USCALE:
                chunkname = "ID_MATERIAL_MAP1USCALE";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAP1VSCALE:
                chunkname = "ID_MATERIAL_MAP1VSCALE";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPROTANGLE:
                chunkname = "ID_MATERIAL_MAPROTANGLE";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPTINT1A:
                chunkname = "ID_MATERIAL_MAPTINT1A";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPTINT2A:
                chunkname = "ID_MATERIAL_MAPTINT2A";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPTINT1R:
                chunkname = "ID_MATERIAL_MAPTINT1R";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPTINT1G:
                chunkname = "ID_MATERIAL_MAPTINT1G";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPTINT1B:
                chunkname = "ID_MATERIAL_MAPTINT1B";
                break;
            case _Reader3dsChunk.ID_OBJECT_BLOCK:
                chunkname = "ID_OBJECT_BLOCK";
                break;
            case _Reader3dsChunk.ID_TRIANGLE_MESH:
                chunkname = "ID_TRIANGLE_MESH";
                break;
            case _Reader3dsChunk.ID_VERTEX_LIST:
                chunkname = "ID_VERTEX_LIST";
                break;
            case _Reader3dsChunk.ID_TRIANGLE_LIST:
                chunkname = "ID_TRIANGLE_LIST";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPPING_TABLE:
                chunkname = "ID_MATERIAL_MAPPING_TABLE";
                break;
            case _Reader3dsChunk.ID_SMOOTH_LIST:
                chunkname = "ID_SMOOTH_LIST";
                break;
            case _Reader3dsChunk.ID_MAP_LIST:
                chunkname = "ID_MAP_LIST";
                break;
            case _Reader3dsChunk.ID_MATRIX:
                chunkname = "ID_MATRIX";
                break;
            case _Reader3dsChunk.ID_TRI_MAPPING_STANDARD:
                chunkname = "ID_TRI_MAPPING_STANDARD";
                break;
            case _Reader3dsChunk.ID_OBJECT_IS_VISIBLE:
                chunkname = "ID_OBJECT_IS_VISIBLE";
                break;
            case _Reader3dsChunk.ID_TRI_VERTEX_OPTIONS:
                chunkname = "ID_TRI_VERTEX_OPTIONS";
                break;
            case _Reader3dsChunk.ID_LIGHT:
                chunkname = "ID_LIGHT";
                break;
            case _Reader3dsChunk.ID_SPOTLIGHT:
                chunkname = "ID_SPOTLIGHT";
                break;
            case _Reader3dsChunk.ID_LIT_OFF:
                chunkname = "ID_LIT_OFF";
                break;
            case _Reader3dsChunk.ID_LIT_UNKNOWN_01:
                chunkname = "ID_LIT_UNKNOWN_01";
                break;
            case _Reader3dsChunk.ID_CAMERA:
                chunkname = "ID_CAMERA";
                break;
            case _Reader3dsChunk.ID_OBJECT_UNKNOWN_01:
                chunkname = "ID_OBJECT_UNKNOWN_01";
                break;
            case _Reader3dsChunk.ID_OBJECT_UNKNOWN_02:
                chunkname = "ID_OBJECT_UNKNOWN_02";
                break;
            case _Reader3dsChunk.ID_EDIT_CONFIG1:
                chunkname = "ID_EDIT_CONFIG1";
                break;
            case _Reader3dsChunk.ID_EDIT_CONFIG2:
                chunkname = "ID_EDIT_CONFIG2";
                break;
            case _Reader3dsChunk.ID_EDIT_VIEW_P1:
                chunkname = "ID_EDIT_VIEW_P1";
                break;
            case _Reader3dsChunk.ID_EDIT_VIEW_P2:
                chunkname = "ID_EDIT_VIEW_P2";
                break;
            case _Reader3dsChunk.ID_EDIT_VIEW_P3:
                chunkname = "ID_EDIT_VIEW_P3";
                break;
            case _Reader3dsChunk.ID_TOP:
                chunkname = "ID_TOP";
                break;
            case _Reader3dsChunk.ID_BOTTOM:
                chunkname = "ID_BOTTOM";
                break;
            case _Reader3dsChunk.ID_LEFT:
                chunkname = "ID_LEFT";
                break;
            case _Reader3dsChunk.ID_RIGHT:
                chunkname = "ID_RIGHT";
                break;
            case _Reader3dsChunk.ID_FRONT:
                chunkname = "ID_FRONT";
                break;
            case _Reader3dsChunk.ID_BACK:
                chunkname = "ID_BACK";
                break;
            case _Reader3dsChunk.ID_USER:
                chunkname = "ID_USER";
                break;
            case _Reader3dsChunk.ID_CAMERA_VIEW:
                chunkname = "ID_CAMERA_VIEW";
                break;
            case _Reader3dsChunk.ID_LIGHT_VIEW:
                chunkname = "ID_LIGHT_VIEW";
                break;
            case _Reader3dsChunk.ID_COLOR_RGB1:
                chunkname = "ID_COLOR_RGB1";
                break;
            case _Reader3dsChunk.ID_COLOR_RGB2:
                chunkname = "ID_COLOR_RGB2";
                break;
            case _Reader3dsChunk.ID_COLOR_RGB3:
                chunkname = "ID_COLOR_RGB3";
                break;
            case _Reader3dsChunk.ID_AMOUNT:
                chunkname = "ID_AMOUNT";
                break;
            case _Reader3dsChunk.ID_VIEWPORT:
                chunkname = "ID_VIEWPORT";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_01:
                chunkname = "ID_EDIT_UNKNOWN_01";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_02:
                chunkname = "ID_EDIT_UNKNOWN_02";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_03:
                chunkname = "ID_EDIT_UNKNOWN_03";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_04:
                chunkname = "ID_EDIT_UNKNOWN_04";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_05:
                chunkname = "ID_EDIT_UNKNOWN_05";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_06:
                chunkname = "ID_EDIT_UNKNOWN_06";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_07:
                chunkname = "ID_EDIT_UNKNOWN_07";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_08:
                chunkname = "ID_EDIT_UNKNOWN_08";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_09:
                chunkname = "ID_EDIT_UNKNOWN_09";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_10:
                chunkname = "ID_EDIT_UNKNOWN_10";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_11:
                chunkname = "ID_EDIT_UNKNOWN_11";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_12:
                chunkname = "ID_EDIT_UNKNOWN_12";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_13:
                chunkname = "ID_EDIT_UNKNOWN_13";
                break;
            case _Reader3dsChunk.ID_EDIT_UNKNOWN_14:
                chunkname = "ID_EDIT_UNKNOWN_14";
                break;
            case _Reader3dsChunk.ID_KEYFRAMER:
                chunkname = "ID_KEYFRAMER";
                break;
            case _Reader3dsChunk.ID_KEYFRAMER_FRAMES:
                chunkname = "ID_KEYFRAMER_FRAMES";
                break;
            case _Reader3dsChunk.ID_KEYFRAMER_UNKNOWN_01:
                chunkname = "ID_KEYFRAMER_UNKNOWN_01";
                break;
            case _Reader3dsChunk.ID_KEYFRAMER_UNKNOWN_02:
                chunkname = "ID_KEYFRAMER_UNKNOWN_02";
                break;
            case _Reader3dsChunk.ID_KEYFRAMER_OBJDES:
                chunkname = "ID_KEYFRAMER_OBJDES";
                break;
            case _Reader3dsChunk.ID_KEYFRAMER_OBJHIERARCH:
                chunkname = "ID_KEYFRAMER_OBJHIERARCH";
                break;
            case _Reader3dsChunk.ID_KEYFRAMER_OBJDUMMYNAME:
                chunkname = "ID_KEYFRAMER_OBJDUMMYNAME";
                break;
            case _Reader3dsChunk.ID_KEYFRAMER_OBJUNKNOWN_01:
                chunkname = "ID_KEYFRAMER_OBJUNKNOWN_01";
                break;
            case _Reader3dsChunk.ID_KEYFRAMER_OBJUNKNOWN_02:
                chunkname = "ID_KEYFRAMER_OBJUNKNOWN_02";
                break;
            case _Reader3dsChunk.ID_KEYFRAMER_OBJUNKNOWN_03:
                chunkname = "ID_KEYFRAMER_OBJUNKNOWN_03";
                break;
            case _Reader3dsChunk.ID_KEYFRAMER_OBJPIVOT:
                chunkname = "ID_KEYFRAMER_OBJPIVOT";
                break;
            case _Reader3dsChunk.ID_KEYFRAMER_OBJUNKNOWN_04:
                chunkname = "ID_KEYFRAMER_OBJUNKNOWN_04";
                break;
            case _Reader3dsChunk.ID_KEYFRAMER_OBJUNKNOWN_05:
                chunkname = "ID_KEYFRAMER_OBJUNKNOWN_05";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPSHINE:
                chunkname = "ID_MATERIAL_MAPSHINE";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPSHINEMASK:
                chunkname = "ID_MATERIAL_MAPSHINEMASK";
                break;
            case _Reader3dsChunk.ID_MATERIAL_AUTOREFLECTION:
                chunkname = "ID_MATERIAL_AUTOREFLECTION";
                break;
            case _Reader3dsChunk.ID_MATERIAL_BUMPMAP:
                chunkname = "ID_MATERIAL_BUMPMAP";
                break;
            case _Reader3dsChunk.ID_MATERIAL_BUMPMAPMASK:
                chunkname = "ID_MATERIAL_BUMPMAPMASK";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPOPACITY:
                chunkname = "ID_MATERIAL_MAPOPACITY";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPOPACITYMASK:
                chunkname = "ID_MATERIAL_MAPOPACITYMASK";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPSPECULAR:
                chunkname = "ID_MATERIAL_MAPSPECULAR";
                break;
            case _Reader3dsChunk.ID_MATERIAL_MAPSPECULARMASK:
                chunkname = "ID_MATERIAL_MAPSPECULARMASK";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_01:
                chunkname = "ID_UNKNOWN_01";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_02:
                chunkname = "ID_UNKNOWN_02";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_03:
                chunkname = "ID_UNKNOWN_03";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_04:
                chunkname = "ID_UNKNOWN_04";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_05:
                chunkname = "ID_UNKNOWN_05";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_06:
                chunkname = "ID_UNKNOWN_06";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_07:
                chunkname = "ID_UNKNOWN_07";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_08:
                chunkname = "ID_UNKNOWN_08";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_09:
                chunkname = "ID_UNKNOWN_09";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_10:
                chunkname = "ID_UNKNOWN_10";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_11:
                chunkname = "ID_UNKNOWN_11";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_12:
                chunkname = "ID_UNKNOWN_12";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_13:
                chunkname = "ID_UNKNOWN_13";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_14:
                chunkname = "ID_UNKNOWN_14";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_15:
                chunkname = "ID_UNKNOWN_15";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_16:
                chunkname = "ID_UNKNOWN_16";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_17:
                chunkname = "ID_UNKNOWN_17";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_18:
                chunkname = "ID_UNKNOWN_18";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_19:
                chunkname = "ID_UNKNOWN_19";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_20:
                chunkname = "ID_UNKNOWN_20";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_21:
                chunkname = "ID_UNKNOWN_21";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_22:
                chunkname = "ID_UNKNOWN_22";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_23:
                chunkname = "ID_UNKNOWN_23";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_24:
                chunkname = "ID_UNKNOWN_24";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_25:
                chunkname = "ID_UNKNOWN_25";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_26:
                chunkname = "ID_UNKNOWN_26";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_27:
                chunkname = "ID_UNKNOWN_27";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_28:
                chunkname = "ID_UNKNOWN_28";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_29:
                chunkname = "ID_UNKNOWN_29";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_30:
                chunkname = "ID_UNKNOWN_30";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_31:
                chunkname = "ID_UNKNOWN_31";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_32:
                chunkname = "ID_UNKNOWN_32";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_33:
                chunkname = "ID_UNKNOWN_33";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_34:
                chunkname = "ID_UNKNOWN_34";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_35:
                chunkname = "ID_UNKNOWN_35";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_36:
                chunkname = "ID_UNKNOWN_36";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_37:
                chunkname = "ID_UNKNOWN_37";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_38:
                chunkname = "ID_UNKNOWN_38";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_39:
                chunkname = "ID_UNKNOWN_39";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_40:
                chunkname = "ID_UNKNOWN_40";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_41:
                chunkname = "ID_UNKNOWN_41";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_42:
                chunkname = "ID_UNKNOWN_42";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_43:
                chunkname = "ID_UNKNOWN_43";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_44:
                chunkname = "ID_UNKNOWN_44";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_45:
                chunkname = "ID_UNKNOWN_45";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_46:
                chunkname = "ID_UNKNOWN_46";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_47:
                chunkname = "ID_UNKNOWN_47";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_48:
                chunkname = "ID_UNKNOWN_48";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_49:
                chunkname = "ID_UNKNOWN_49";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_50:
                chunkname = "ID_UNKNOWN_50";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_51:
                chunkname = "ID_UNKNOWN_51";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_52:
                chunkname = "ID_UNKNOWN_52";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_53:
                chunkname = "ID_UNKNOWN_53";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_54:
                chunkname = "ID_UNKNOWN_54";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_55:
                chunkname = "ID_UNKNOWN_55";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_56:
                chunkname = "ID_UNKNOWN_56";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_57:
                chunkname = "ID_UNKNOWN_57";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_58:
                chunkname = "ID_UNKNOWN_58";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_59:
                chunkname = "ID_UNKNOWN_59";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_60:
                chunkname = "ID_UNKNOWN_60";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_61:
                chunkname = "ID_UNKNOWN_61";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_62:
                chunkname = "ID_UNKNOWN_62";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_63:
                chunkname = "ID_UNKNOWN_63";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_64:
                chunkname = "ID_UNKNOWN_64";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_65:
                chunkname = "ID_UNKNOWN_65";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_66:
                chunkname = "ID_UNKNOWN_66";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_67:
                chunkname = "ID_UNKNOWN_67";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_68:
                chunkname = "ID_UNKNOWN_68";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_69:
                chunkname = "ID_UNKNOWN_69";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_70:
                chunkname = "ID_UNKNOWN_70";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_71:
                chunkname = "ID_UNKNOWN_71";
                break;
            case _Reader3dsChunk.ID_UNKNOWN_72:
                chunkname = "ID_UNKNOWN_72";
                break;
            default: {
                let a: number;
                let b: number;
                a = (((chunkid & 0xff00) >> 8) << 24) >> 24;
                b = ((chunkid & 0x00ff) << 24) >> 24;
                chunkname = "<Unknown id 0x" + VSDK.formatByteAsHex(a) + VSDK.formatByteAsHex(b) + ">";
            }
        }
        return chunkname;
    }

    public constructor() {
        super();
        this.id = 0x0000;
        this.length = 0;
    }

    public override toString(): string {
        let msg: string;
        msg = "CHUNK3DS type [" + _Reader3dsChunk.chunkToString(this.id) + "], length [" + this.length + "]";
        return msg;
    }

    public readHeader(is: InputStream): void {
        this.id = PersistenceElement.readSignedShortLE(is);
        this.length = PersistenceElement.readLongLE(is);
    }

    /** The hierarchy rule of Java's \`Reader3ds.checkChunkHierarchy\` (its two conditions). */
    public static acceptedUnder(son: _Reader3dsChunk, father: _Reader3dsChunk | null): boolean {
        if (
            father === null ||
            (father!.id === _Reader3dsChunk.ID_MAIN && son.id === _Reader3dsChunk.ID_MESH) ||
            (father!.id === _Reader3dsChunk.ID_MAIN && son.id === _Reader3dsChunk.ID_BOTTOM) ||
            (father!.id === _Reader3dsChunk.ID_MAIN && son.id === _Reader3dsChunk.ID_KEYFRAMER) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_TOP) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_MATERIAL) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_OBJECT_BLOCK) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_CONFIG1) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_VIEWPORT) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_01) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_02) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_03) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_04) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_05) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_06) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_07) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_08) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_09) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_10) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_11) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_12) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_13) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_EDIT_UNKNOWN_14) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_AMBIENT_COLOR) ||
            (father!.id === _Reader3dsChunk.ID_MESH && son.id === _Reader3dsChunk.ID_BACKGROUND_COLOR) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_NAME) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_AMBIENT) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_DIFFUSE) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_SPECULAR) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_TYPE) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_SHININESS_EXP) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_SHININESS_KTE) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY_F) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY_FI) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_REFLECT_BLUR) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_TWOSIDED) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_WIREON) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_WIRE_THICKNESS) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_SOFTEN) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_TEXTURE1) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_TEXTURE2) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL && son.id === _Reader3dsChunk.ID_MATERIAL_BUMPMAP) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_TEXTURE1 && son.id === _Reader3dsChunk.ID_AMOUNT) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_TEXTURE1 &&
                son.id === _Reader3dsChunk.ID_MATERIAL_MAPOPTIONS) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_TEXTURE1 &&
                son.id === _Reader3dsChunk.ID_MATERIAL_MAPFILTERBLUR) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_TEXTURE1 &&
                son.id === _Reader3dsChunk.ID_MATERIAL_MAPUOFFSET) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_TEXTURE1 &&
                son.id === _Reader3dsChunk.ID_MATERIAL_MAPVOFFSET) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_TEXTURE1 &&
                son.id === _Reader3dsChunk.ID_MATERIAL_MAP1USCALE) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_TEXTURE1 &&
                son.id === _Reader3dsChunk.ID_MATERIAL_MAP1VSCALE) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_TEXTURE1 &&
                son.id === _Reader3dsChunk.ID_MATERIAL_MAPFILENAME) ||
            (father!.id === _Reader3dsChunk.ID_TRIANGLE_LIST && son.id === _Reader3dsChunk.ID_MATERIAL_MAPPING_TABLE) ||
            (father!.id === _Reader3dsChunk.ID_TRIANGLE_LIST && son.id === _Reader3dsChunk.ID_SMOOTH_LIST) ||
            (father!.id === _Reader3dsChunk.ID_OBJECT_BLOCK && son.id === _Reader3dsChunk.ID_TRIANGLE_MESH) ||
            (father!.id === _Reader3dsChunk.ID_OBJECT_BLOCK && son.id === _Reader3dsChunk.ID_LIGHT) ||
            (father!.id === _Reader3dsChunk.ID_OBJECT_BLOCK && son.id === _Reader3dsChunk.ID_CAMERA) ||
            (father!.id === _Reader3dsChunk.ID_TRIANGLE_MESH && son.id === _Reader3dsChunk.ID_VERTEX_LIST) ||
            (father!.id === _Reader3dsChunk.ID_TRIANGLE_MESH && son.id === _Reader3dsChunk.ID_TRIANGLE_LIST) ||
            (father!.id === _Reader3dsChunk.ID_TRIANGLE_MESH && son.id === _Reader3dsChunk.ID_MAP_LIST) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_SHININESS_KTE && son.id === _Reader3dsChunk.ID_AMOUNT) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_SHININESS_EXP && son.id === _Reader3dsChunk.ID_AMOUNT) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY && son.id === _Reader3dsChunk.ID_AMOUNT) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY_F && son.id === _Reader3dsChunk.ID_AMOUNT) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY_FI && son.id === _Reader3dsChunk.ID_AMOUNT) ||
            (father!.id === _Reader3dsChunk.ID_MATERIAL_REFLECT_BLUR && son.id === _Reader3dsChunk.ID_AMOUNT) ||
            (father!.id === _Reader3dsChunk.ID_TRIANGLE_MESH && son.id === _Reader3dsChunk.ID_OBJECT_IS_VISIBLE) ||
            (father!.id === _Reader3dsChunk.ID_TRIANGLE_MESH && son.id === _Reader3dsChunk.ID_TRI_VERTEX_OPTIONS) ||
            (father!.id === _Reader3dsChunk.ID_TRIANGLE_MESH && son.id === _Reader3dsChunk.ID_MATRIX) ||
            ((father!.id === _Reader3dsChunk.ID_MATERIAL_AMBIENT ||
                father!.id === _Reader3dsChunk.ID_MATERIAL_DIFFUSE ||
                father!.id === _Reader3dsChunk.ID_MATERIAL_SPECULAR) &&
                son.id === _Reader3dsChunk.ID_COLOR_RGB1) ||
            ((father!.id === _Reader3dsChunk.ID_MATERIAL_AMBIENT ||
                father!.id === _Reader3dsChunk.ID_MATERIAL_DIFFUSE ||
                father!.id === _Reader3dsChunk.ID_MATERIAL_SPECULAR) &&
                son.id === _Reader3dsChunk.ID_COLOR_RGB2) ||
            ((father!.id === _Reader3dsChunk.ID_MATERIAL_AMBIENT ||
                father!.id === _Reader3dsChunk.ID_MATERIAL_DIFFUSE ||
                father!.id === _Reader3dsChunk.ID_MATERIAL_SPECULAR) &&
                son.id === _Reader3dsChunk.ID_COLOR_RGB3)
        ) {
            return true;
        }

        if (
            son.id === _Reader3dsChunk.ID_UNKNOWN_01 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_02 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_03 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_04 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_05 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_06 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_07 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_08 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_09 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_10 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_11 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_12 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_13 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_14 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_15 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_16 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_17 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_18 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_19 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_20 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_21 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_22 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_23 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_24 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_25 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_26 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_27 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_28 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_29 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_30 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_31 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_32 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_33 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_34 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_35 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_36 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_37 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_38 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_39 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_40 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_41 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_42 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_43 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_44 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_45 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_46 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_47 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_48 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_49 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_50 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_51 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_52 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_53 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_54 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_55 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_56 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_57 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_58 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_59 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_60 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_61 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_62 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_63 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_64 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_65 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_66 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_67 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_67 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_68 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_69 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_70 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_71 ||
            son.id === _Reader3dsChunk.ID_UNKNOWN_72
        ) {
            // WARNING: Not implemented features!
            return true;
        }
        return false;
    }
}
