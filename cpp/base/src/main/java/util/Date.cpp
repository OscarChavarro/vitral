#include "java/lang/System.h"
#include "java/util/Date.h"

namespace java {

Date::Date() : time(System::currentTimeMillis()) {
}

}
