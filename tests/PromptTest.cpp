// ****************************************************************************
// File: PromptTest.cpp
// Author: Sergio Ortiz Paz
// Created: Tue Dec  8 2026
// Description: Unit tests for the interactive prompts (CNH-13): every prompt
//              ends when its input ends instead of looping forever.
// ****************************************************************************

#include <sstream>
#include <string>

#include "../headers/Helper.h"

#include "gtest/gtest.h"

namespace {

const std::string kRetry = "Input cannot be empty. Try again: ";

// ---------------------------------------------------------------- readNonEmpty

TEST(PromptReadNonEmpty, NormalAnswer) {
    std::istringstream in("//\n");
    std::ostringstream out;
    std::string value;
    EXPECT_TRUE(Helper::readNonEmpty(value, in, out));
    EXPECT_EQ("//", value);
    EXPECT_EQ("", out.str());
}

TEST(PromptReadNonEmpty, AnswerWithoutTrailingNewline) {
    std::istringstream in("#");
    std::ostringstream out;
    std::string value;
    EXPECT_TRUE(Helper::readNonEmpty(value, in, out));
    EXPECT_EQ("#", value);
}

TEST(PromptReadNonEmpty, EmptyThenAnswer) {
    std::istringstream in("\n\n--\n");
    std::ostringstream out;
    std::string value;
    EXPECT_TRUE(Helper::readNonEmpty(value, in, out));
    EXPECT_EQ("--", value);
    EXPECT_EQ(kRetry + kRetry, out.str());
}

TEST(PromptReadNonEmpty, ImmediateEof) {
    std::istringstream in("");
    std::ostringstream out;
    std::string value;
    EXPECT_FALSE(Helper::readNonEmpty(value, in, out));
    EXPECT_EQ("", out.str());
}

TEST(PromptReadNonEmpty, EofAfterEmptyLine) {
    std::istringstream in("\n");
    std::ostringstream out;
    std::string value;
    EXPECT_FALSE(Helper::readNonEmpty(value, in, out));
    EXPECT_EQ(kRetry, out.str());
}

TEST(PromptReadNonEmpty, StreamError) {
    std::istringstream in("ignored\n");
    in.setstate(std::ios::badbit);
    std::ostringstream out;
    std::string value;
    EXPECT_FALSE(Helper::readNonEmpty(value, in, out));
}

// ------------------------------------------------------------ questionReceptor

TEST(PromptIsYes, Answers) {
    EXPECT_TRUE(Helper::isYes("y"));
    EXPECT_TRUE(Helper::isYes("Y"));
    EXPECT_TRUE(Helper::isYes("yes"));
    EXPECT_TRUE(Helper::isYes("YeS"));
    EXPECT_FALSE(Helper::isYes("n"));
    EXPECT_FALSE(Helper::isYes("no"));
    EXPECT_FALSE(Helper::isYes("yep"));
    EXPECT_FALSE(Helper::isYes(""));
    EXPECT_TRUE(Helper::isYes("", "y"));
    EXPECT_FALSE(Helper::isYes("", "n"));
    EXPECT_FALSE(Helper::isYes("n", "y"));
}

TEST(PromptQuestionReceptor, ReadsOneAnswerPerCall) {
    std::istringstream in("y\nno\n\n");
    EXPECT_EQ(std::optional<bool>(true), Helper::questionReceptor("n", in));
    EXPECT_EQ(std::optional<bool>(false), Helper::questionReceptor("y", in));
    EXPECT_EQ(std::optional<bool>(true), Helper::questionReceptor("y", in));  // empty line: default
    EXPECT_EQ(std::nullopt, Helper::questionReceptor("y", in));               // input ended
}

TEST(PromptQuestionReceptor, EofIsNotTheDefault) {
    std::istringstream in("");
    EXPECT_EQ(std::nullopt, Helper::questionReceptor("y", in));
}

// ----------------------------------------------------- RequireHeaderAssistance

struct HeaderPrompt {
    bool result;
    std::string init = "UNTOUCHED";
    std::string closing = "UNTOUCHED";
    std::string output;
};

HeaderPrompt askHeader(const std::string& input) {
    std::istringstream in(input);
    std::ostringstream out;
    HeaderPrompt p{};
    p.result = Helper::RequireHeaderAssistance("notes.xyz", p.init, p.closing, in, out);
    p.output = out.str();
    return p;
}

TEST(PromptRequireHeader, InlineCommentWithoutClosing) {
    HeaderPrompt p = askHeader("y\n#\nn\n");
    EXPECT_TRUE(p.result);
    EXPECT_EQ("#", p.init);
    EXPECT_EQ("", p.closing);
}

TEST(PromptRequireHeader, CommentWithClosingUsingDefaults) {
    HeaderPrompt p = askHeader("\n/*\n\n*/\n");
    EXPECT_TRUE(p.result);
    EXPECT_EQ("/*", p.init);
    EXPECT_EQ("*/", p.closing);
}

TEST(PromptRequireHeader, EmptySyntaxIsAskedAgain) {
    HeaderPrompt p = askHeader("y\n\n;;\nn\n");
    EXPECT_TRUE(p.result);
    EXPECT_EQ(";;", p.init);
    EXPECT_NE(std::string::npos, p.output.find(kRetry));
}

TEST(PromptRequireHeader, AnsweredNo) {
    HeaderPrompt p = askHeader("n\n");
    EXPECT_FALSE(p.result);
    EXPECT_EQ("UNTOUCHED", p.init);
    EXPECT_EQ("UNTOUCHED", p.closing);
}

// Input ending at each prompt aborts the whole prompt: no header, outputs untouched.
TEST(PromptRequireHeader, EofAtEveryPromptMeansNoHeader) {
    for (const std::string input : {"", "y\n", "y\n\n", "y\n#\n", "y\n#\ny\n", "y\n#\ny\n\n"}) {
        SCOPED_TRACE("input: \"" + input + "\"");
        HeaderPrompt p = askHeader(input);
        EXPECT_FALSE(p.result);
        EXPECT_EQ("UNTOUCHED", p.init);
        EXPECT_EQ("UNTOUCHED", p.closing);
        EXPECT_EQ('\n', p.output.back()) << "the prompt line should be ended";
    }
}

} // namespace
