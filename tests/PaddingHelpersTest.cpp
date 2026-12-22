// ****************************************************************************
// File: PaddingHelpersTest.cpp
// Author: Sergio Ortiz Paz
// Created: Sun Dec 20 2026
// Description: Unit tests for the rpad, lpad and center template helpers
//              (CNH-20): a text that is as long as the width or longer is
//              returned unchanged, and any other result is exactly as wide as
//              asked.
// ****************************************************************************

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "../headers/injawrap.h"

#include "gtest/gtest.h"

namespace {

namespace fs = std::filesystem;

struct PaddingCase {
    const char* name;
    std::string text;
    int width;
    std::string rpad;
    std::string lpad;
    std::string center;
};

const PaddingCase kCases[] = {
    // name             text      width  rpad      lpad      center
    {"ShorterEvenPad",  "ab",     6,     "ab    ", "    ab", "  ab  "},
    {"ShorterOddPad",   "ab",     5,     "ab   ",  "   ab",  " ab  "},
    {"ShorterByOne",    "ab",     3,     "ab ",    " ab",    "ab "},
    {"Equal",           "abcd",   4,     "abcd",   "abcd",   "abcd"},
    {"LongerByOne",     "abcde",  4,     "abcde",  "abcde",  "abcde"},
    {"LongerByMany",    "abcdef", 1,     "abcdef", "abcdef", "abcdef"},
    {"EmptyEvenPad",    "",       4,     "    ",   "    ",   "    "},
    {"EmptyOddPad",     "",       3,     "   ",    "   ",    "   "},
    {"EmptyWidthZero",  "",       0,     "",       "",       ""},
    {"EmptyNegative",   "",       -1,    "",       "",       ""},
    {"WidthZero",       "ab",     0,     "ab",     "ab",     "ab"},
    {"NegativeWidth",   "ab",     -5,    "ab",     "ab",     "ab"},
};

class PaddingHelpers : public ::testing::TestWithParam<PaddingCase> {
protected:
    void SetUp() override {
        file_ = fs::temp_directory_path() / (std::string("cnh_padding_") + GetParam().name + ".tpl");
    }

    void TearDown() override {
        std::error_code ec;
        fs::remove(file_, ec);
    }

    // Calls `helper` from a template, the only way to reach it.
    std::string render(const std::string& helper) {
        std::ofstream(file_) << "{{ " << helper << "(text, " << GetParam().width << ") }}";
        InjaWrap inja;
        inja.SetValue("text", GetParam().text);
        return inja.RenderFile(file_.string());
    }

    void check(const std::string& helper, const std::string& expected) {
        std::string result;
        ASSERT_NO_THROW(result = render(helper)) << helper;
        EXPECT_EQ(expected, result) << helper;

        const std::size_t width = static_cast<std::size_t>(std::max(GetParam().width, 0));
        EXPECT_EQ(std::max(GetParam().text.size(), width), result.size()) << helper;
    }

private:
    fs::path file_;
};

TEST_P(PaddingHelpers, PadToTheWidthAndNeverTruncate) {
    check("rpad", GetParam().rpad);
    check("lpad", GetParam().lpad);
    check("center", GetParam().center);
}

// A named function, not a lambda: the macro wraps it in a lambda whose parameter is
// also called info, which GCC reports with -Wshadow.
std::string caseName(const ::testing::TestParamInfo<PaddingCase>& paramInfo) {
    return paramInfo.param.name;
}

INSTANTIATE_TEST_SUITE_P(Table, PaddingHelpers, ::testing::ValuesIn(kCases), caseName);

} // namespace
