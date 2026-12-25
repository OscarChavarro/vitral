#ifndef __OBJ_DESC__
#define __OBJ_DESC__

#include <stdint.h>

class ObjDesc {
  public:
    int txtOffset{0};
    uint64_t vertexAddress{0};
    uint64_t indexAddress{0};
    uint64_t materialAddress{0};
    uint64_t materialIndexAddress{0};
};

#endif
