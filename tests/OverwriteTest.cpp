// ****************************************************************************
// File: OverwriteTest.cpp
// Author: Sergio Ortiz Paz
// Created: Mon Dec 21 2026
// Description: Tests for the overwrite prompt (CNH-21): only an explicit yes
//              replaces an existing file, and it replaces all of its content.
// ****************************************************************************

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <system_error>

#include "../headers/BunchFileBehavior.h"
#include "../headers/ManyFileBehavior.h"
#include "../headers/OnlyFileBehavior.h"
#include "../headers/cnh_structs.h"

#include "gtest/gtest.h"

namespace {

namespace fs = std::filesystem;

const std::string kOld = "old\n";
const std::string kPrompt = "Do you want to continue [y/N]: ";

std::string readFile(const fs::path& file) {
    std::ifstream in(file);
    std::stringstream content;
    content << in.rdbuf();
    return content.str();
}

void writeFile(const fs::path& file, const std::string& content) {
    std::ofstream out(file);
    out << content;
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// Runs in a fresh work directory that holds a.py with the content "old". The
// templates are the shipped ones (see AllTests.cpp).
class OverwriteTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        work_ = fs::temp_directory_path() / (std::string("cnh_overwrite_") + info->name());
        std::error_code ec;
        makeWritable();     // left read-only by an interrupted run
        fs::remove_all(work_, ec);
        fs::create_directories(work_);
        previousCwd_ = fs::current_path();
        fs::current_path(work_);
        writeFile("a.py", kOld);
    }

    void TearDown() override {
        std::error_code ec;
        makeWritable();
        fs::current_path(previousCwd_, ec);
        fs::remove_all(work_, ec);
    }

    void makeWritable() {
        std::error_code ec;
        fs::permissions(work_ / "a.py", fs::perms::owner_write, fs::perm_options::add, ec);
    }

    // Runs CreateCode with `input` as stdin, capturing what it prints.
    int run(ICommandBehavior& behavior, const cnh::arguments& args, const std::string& input) {
        behavior.feed(args);
        std::istringstream in(input);
        std::streambuf* const previousIn = std::cin.rdbuf(in.rdbuf());
        std::cin.clear();
        ::testing::internal::CaptureStdout();
        ::testing::internal::CaptureStderr();
        const int rc = behavior.CreateCode();
        err_ = ::testing::internal::GetCapturedStderr();
        out_ = ::testing::internal::GetCapturedStdout();
        std::cin.rdbuf(previousIn);
        std::cin.clear();
        return rc;
    }

    int runThis(const std::string& input) {
        OnlyFileBehavior behavior;
        return run(behavior, cnh::initForOptionThis("a.py", "Joe", "", false), input);
    }

    fs::path work_;
    fs::path previousCwd_;
    std::string out_;
    std::string err_;
};

// "" is the end of the input, "\n" is pressing Enter.
TEST_F(OverwriteTest, ThisKeepsTheFileUnlessTheAnswerIsYes) {
    for (const std::string input : {"", "\n", "n\n", "no\n", "maybe\n"}) {
        SCOPED_TRACE("input: \"" + input + "\"");
        EXPECT_EQ(0, runThis(input));
        EXPECT_EQ(kOld, readFile("a.py"));
        EXPECT_TRUE(contains(err_, kPrompt)) << err_;
        EXPECT_TRUE(contains(err_, "cnh: skipped a.py (exists)\n")) << err_;
        EXPECT_EQ("", out_);
    }
}

TEST_F(OverwriteTest, TheSkippedMessageStartsALineAtEndOfInput) {
    EXPECT_EQ(0, runThis(""));
    EXPECT_TRUE(contains(err_, kPrompt + "\ncnh: skipped a.py (exists)\n")) << err_;
}

TEST_F(OverwriteTest, ThisReplacesAllTheContentWhenTheAnswerIsYes) {
    EXPECT_EQ(0, runThis("y\n"));
    const std::string content = readFile("a.py");
    EXPECT_TRUE(contains(content, "File: a.py")) << content;
    EXPECT_FALSE(contains(content, "old")) << content;
    EXPECT_TRUE(contains(out_, "a.py created!")) << out_;
    EXPECT_FALSE(contains(err_, "skipped")) << err_;
}

TEST_F(OverwriteTest, ThisDoesNotAskForANewFile) {
    OnlyFileBehavior behavior;
    EXPECT_EQ(0, run(behavior, cnh::initForOptionThis("new.py", "Joe", "", false), ""));
    EXPECT_FALSE(contains(err_, kPrompt)) << err_;
    EXPECT_TRUE(fs::exists("new.py"));
}

TEST_F(OverwriteTest, ThisReportsAReadOnlyFileAndLeavesItUnchanged) {
    fs::permissions("a.py", fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write,
                    fs::perm_options::remove);
    if (std::ofstream("a.py", std::ios::app)) {
        GTEST_SKIP() << "permissions are not enforced for this user (root?)";
    }
    EXPECT_EQ(1, runThis("y\n"));
    EXPECT_EQ(kOld, readFile("a.py"));
    EXPECT_TRUE(contains(err_, "cnh: a.py: cannot open for writing")) << err_;
    EXPECT_FALSE(contains(out_, "created")) << out_;
}

TEST_F(OverwriteTest, TheseDoesNotCountASkippedFileAndIsNotAnError) {
    ManyFileBehavior behavior;
    EXPECT_EQ(0, run(behavior, cnh::initForOptionThese({"a.py", "b.py"}, "Joe", false), "\n"));
    EXPECT_EQ(kOld, readFile("a.py"));
    EXPECT_TRUE(fs::exists("b.py"));
    EXPECT_TRUE(contains(err_, "cnh: skipped a.py (exists)\n")) << err_;
    EXPECT_TRUE(contains(out_, "Output: 1/2 files were created")) << out_;
    EXPECT_FALSE(contains(out_, "skipped")) << out_;
}

TEST_F(OverwriteTest, TheseAsksForEveryExistingFile) {
    writeFile("b.py", kOld);
    ManyFileBehavior behavior;
    EXPECT_EQ(0, run(behavior, cnh::initForOptionThese({"a.py", "b.py"}, "Joe", false), "y\n"));
    EXPECT_FALSE(contains(readFile("a.py"), "old"));
    EXPECT_EQ(kOld, readFile("b.py"));     // the input ended: no
    EXPECT_TRUE(contains(out_, "Output: 1/2 files were created")) << out_;
}

TEST_F(OverwriteTest, BunchKeepsExistingFilesWithoutAsking) {
    writeFile("File1.py", kOld);
    BunchFileBehavior behavior;
    EXPECT_EQ(0, run(behavior, cnh::initForOptionBunch(2, ".py", "Joe", false), "y\n"));
    EXPECT_EQ(kOld, readFile("File1.py"));
    EXPECT_TRUE(fs::exists("File2.py"));
    EXPECT_EQ("cnh: skipped File1.py (exists)\n", err_);
    EXPECT_FALSE(contains(err_, kPrompt)) << err_;
}

// ------------------------------------------------ --force and --no-prompt (CNH-30)

const std::string kUnread = "y\n#\nn\n";    // answers that must stay unread

TEST_F(OverwriteTest, ForceReplacesInEveryModeWithoutAsking) {
    writeFile("File1.py", kOld);
    for (const bool noPrompt : {false, true}) {
        SCOPED_TRACE(noPrompt);
        cnh::arguments args = cnh::initForOptionThis("a.py", "Joe", "", false);
        args.force = true;
        args.noPrompt = noPrompt;
        writeFile("a.py", kOld);
        OnlyFileBehavior only;
        EXPECT_EQ(0, run(only, args, "n\n"));
        EXPECT_FALSE(contains(readFile("a.py"), "old"));
        EXPECT_EQ("", err_);

        args.fileNames = {"a.py"};
        writeFile("a.py", kOld);
        ManyFileBehavior many;
        EXPECT_EQ(0, run(many, args, "n\n"));
        EXPECT_FALSE(contains(readFile("a.py"), "old"));
        EXPECT_EQ("", err_);

        args.numFiles = 1;
        args.bunchExt = ".py";
        writeFile("File1.py", kOld);
        BunchFileBehavior bunch;
        EXPECT_EQ(0, run(bunch, args, "n\n"));
        EXPECT_FALSE(contains(readFile("File1.py"), "old"));
        EXPECT_EQ("", err_);
    }
}

TEST_F(OverwriteTest, NoPromptSkipsAnExistingFile) {
    cnh::arguments args = cnh::initForOptionThis("a.py", "Joe", "", false);
    args.noPrompt = true;
    OnlyFileBehavior behavior;
    EXPECT_EQ(0, run(behavior, args, kUnread));
    EXPECT_EQ(kOld, readFile("a.py"));
    EXPECT_EQ("", out_);
    EXPECT_EQ("cnh: skipped a.py (exists)\n", err_);
}

TEST_F(OverwriteTest, NoPromptLeavesOutTheHeaderOfAnUnknownType) {
    cnh::arguments args = cnh::initForOptionThis("new.xyz", "Joe", "", false);
    args.noPrompt = true;
    args.numFiles = 1;
    args.bunchExt = ".xyz";
    OnlyFileBehavior only;
    EXPECT_EQ(0, run(only, args, kUnread));
    EXPECT_EQ("", err_);
    EXPECT_TRUE(fs::exists("new.xyz"));
    EXPECT_FALSE(contains(readFile("new.xyz"), "Joe"));

    BunchFileBehavior bunch;
    EXPECT_EQ(0, run(bunch, args, kUnread));
    EXPECT_EQ("", err_);
    EXPECT_TRUE(fs::exists("File1.xyz"));
    EXPECT_FALSE(contains(readFile("File1.xyz"), "Joe"));
}

} // namespace
