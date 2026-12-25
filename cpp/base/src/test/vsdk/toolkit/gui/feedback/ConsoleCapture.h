#ifndef __CONSOLE_CAPTURE__
#define __CONSOLE_CAPTURE__

#include <cstdio>
#include <functional>
#include <string>
#include <gtest/gtest.h>

/**
Port of Java's `ConsoleCapture` of the tests.
@return what `action` writes to the standard output
*/
inline std::string outputOf(const std::function<void()> &action)
{
    testing::internal::CaptureStdout();
    action();
    std::fflush(stdout);
    return testing::internal::GetCapturedStdout();
}

#endif
