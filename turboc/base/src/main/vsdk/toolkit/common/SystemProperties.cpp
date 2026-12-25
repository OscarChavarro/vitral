#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/common/SystemProperties.h"

void
SystemProperties::setFromArguments(int argc, char* argvRef[])
{
    for ( int i = 1; i < argc; i++ ) {
        if ( argvRef[i] == NULL || strncmp(argvRef[i], "-D", 2) != 0 ) {
            continue;
        }
        String definition(argvRef[i] + 2);
        int equals = definition.indexOf('=');
        if ( equals == -1 ) {
            System::setProperty(definition, "true");
        }
        else {
            System::setProperty(definition.substring(0, equals),
                                definition.substring(equals + 1));
        }
    }
}
