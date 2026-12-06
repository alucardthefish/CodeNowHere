// **************************************************************************** 
// File: AllTests.cpp 
// Author: alucardthefish 
// Created: Mon Mar 16 21:18:51 2020 
// Description: Main Program for running unit tests 
// **************************************************************************** 


#include <cstdlib>
#include <iostream>

#include "gtest/gtest.h"

// Tests
#include "ICommandBehaviorTest.h"

namespace {
// Point the tests at the source tree when the caller has not set the variable,
// so running AllTests by hand works from any directory without cnh installed.
void setEnvIfUnset(const char* name, const char* value) {
    const char* current = std::getenv(name);
    if (current != nullptr && current[0] != '\0') {
        return;
    }
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}
} // namespace

int main(int argc, char * argv[]) {
    std::cout << "Test Runner (Start)" << std::endl;
#if defined(CNH_TEST_TEMPLATES_DIR) && defined(CNH_TEST_EXTDATA_DIR)
    setEnvIfUnset("CNH_TEMPLATES", CNH_TEST_TEMPLATES_DIR);
    setEnvIfUnset("CNH_EXTDATA", CNH_TEST_EXTDATA_DIR);
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

