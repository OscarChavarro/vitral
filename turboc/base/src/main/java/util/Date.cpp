#include "java/lang/System.h"
#include "java/util/Date.h"

Date::Date() : time(System::currentTimeMillis()) {
}
