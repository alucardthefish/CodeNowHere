// ****************************************************************************
// File: LowerCaseTest.cpp
// Author: Sergio Ortiz Paz
// Created: Sat Dec 19 2026
// Description: Unit tests for lower-casing text that may hold non-ASCII bytes
//              (CNH-19): they are negative chars on most platforms, which
//              std::tolower does not accept (MSVC debug builds assert).
// ****************************************************************************

#include <optional>
#include <sstream>
#include <string>

#include "../headers/Helper.h"

#include "gtest/gtest.h"

namespace {

// "\xC3\x89" is E with an acute accent in UTF-8.

TEST(LowerCase, AsciiLettersOnly) {
    EXPECT_EQ("", Helper::toLowerAscii(""));
    EXPECT_EQ("abcxyz", Helper::toLowerAscii("ABCXYZ"));
    EXPECT_EQ("abcxyz", Helper::toLowerAscii("abcxyz"));
    EXPECT_EQ(".py_3-@[`{", Helper::toLowerAscii(".PY_3-@[`{"));  // neighbours of A-Z and a-z
}

TEST(LowerCase, NonAsciiBytesAreUnchanged) {
    EXPECT_EQ("caf\xC3\x89.py", Helper::toLowerAscii("CAF\xC3\x89.PY"));

    for (int byte = 0x80; byte <= 0xFF; ++byte) {
        const std::string text(1, static_cast<char>(byte));
        EXPECT_EQ(text, Helper::toLowerAscii(text)) << "byte " << byte;
    }
}

// The callers that get text typed by the user.
TEST(LowerCase, CallersAcceptNonAsciiText) {
    EXPECT_EQ("p\xC3\x89y", Helper::getExtension("File.P\xC3\x89Y"));

    EXPECT_FALSE(Helper::isYes("Y\xC3\x89S"));
    std::istringstream in("\xC3\x89\nYES\n");
    EXPECT_EQ(std::optional<bool>(false), Helper::questionReceptor("y", in));
    EXPECT_EQ(std::optional<bool>(true), Helper::questionReceptor("n", in));
}

} // namespace
