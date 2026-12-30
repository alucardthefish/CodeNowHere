// ****************************************************************************
// File: LegacyGeneratorTest.cpp
// Author: alucardthefish
// Created: Mon Mar 16 23:35:50 2020
// Description: Tests for the frozen legacy generator and its extdata/ files
// ****************************************************************************

#include "../headers/LegacyGenerator.h"

#include "gtest/gtest.h"

namespace {

TEST(LegacyGeneratorTest, ReturnsNameOfLanguage) {
    LegacyGenerator legacy;
    EXPECT_EQ("java", legacy.getLang("file.java"));
    EXPECT_EQ("java", legacy.getLang("file.j"));
    EXPECT_EQ("python", legacy.getLang("file.py"));
    EXPECT_EQ("picat", legacy.getLang("file.pi"));
}

TEST(LegacyGeneratorTest, ReturnsTrueIfUnknowFileNameExtension) {
    LegacyGenerator legacy;
    EXPECT_TRUE(legacy.getLang("file.javancer").empty());
    EXPECT_TRUE(legacy.getLang("file.pythoniza").empty());
}

TEST(LegacyGeneratorTest, ReturnTrueIfFoundComment) {
    LegacyGenerator legacy;
    legacy.blowCommentByExtensions(".cpp");
    EXPECT_EQ("//", legacy.comment);
    legacy.blowCommentByExtensions(".go");
    EXPECT_EQ("//", legacy.comment);
    legacy.blowCommentByExtensions(".py");
    EXPECT_EQ("#", legacy.comment);
    legacy.blowCommentByExtensions(".css");
    EXPECT_EQ("/*", legacy.comment);
    legacy.blowCommentByExtensions(".java");
    EXPECT_EQ("//", legacy.comment);
    legacy.blowCommentByExtensions(".cs");
    EXPECT_EQ("//", legacy.comment);
}

} // namespace
