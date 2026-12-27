#ifndef __JAVA_OBJECT_STREAM_CONSTANTS__
#define __JAVA_OBJECT_STREAM_CONSTANTS__


namespace java {

/**
Emulation of `java.io.ObjectStreamConstants`: the constants of the protocol of
the object streams.
*/
class ObjectStreamConstants {
  public:
    static const int STREAM_MAGIC = 0xACED;
    static const int STREAM_VERSION = 5;
    static const int TC_BASE = 0x70;
    static const int TC_NULL = 0x70;
    static const int TC_REFERENCE = 0x71;
    static const int TC_CLASSDESC = 0x72;
    static const int TC_OBJECT = 0x73;
    static const int TC_STRING = 0x74;
    static const int TC_ARRAY = 0x75;
    static const int TC_CLASS = 0x76;
    static const int TC_BLOCKDATA = 0x77;
    static const int TC_ENDBLOCKDATA = 0x78;
    static const int TC_RESET = 0x79;
    static const int TC_BLOCKDATALONG = 0x7A;
    static const int TC_EXCEPTION = 0x7B;
    static const int TC_LONGSTRING = 0x7C;
    static const int TC_PROXYCLASSDESC = 0x7D;
    static const int TC_ENUM = 0x7E;
    static const int TC_MAX = 0x7E;
    static const int baseWireHandle = 0x7E0000;
};

}

#endif
