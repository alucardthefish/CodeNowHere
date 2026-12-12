// ****************************************************************************
// File: ICommandBehaviorTest.h
// Author: alucardthefish
// Created: Mon Mar 16 23:35:50 2020
// Description:
// ****************************************************************************

#include <filesystem>
#include <fstream>
#include <string>

#include "../headers/ICommandBehavior.h"
#include "../headers/OnlyFileBehavior.h"
#include "../headers/cnh_structs.h"
#include "../headers/cnhengine.h"

#include "gtest/gtest.h"

class TestBehavior : public ICommandBehavior
{
    public:
    TestBehavior() {}
    int CreateCode() {
        std::cout << "In TestBehavior CreateCode" << std::endl;
        return 0;
    }
};

namespace {

using ::testing::TestWithParam;
using ::testing::Values;


typedef ICommandBehavior* CreateICommandBehaviorFunc();

ICommandBehavior* CreateOnlyFile() {
    return new OnlyFileBehavior();
}

ICommandBehavior* CreateTestBehavior() {
    return new TestBehavior();
}

class ICommandBehaviorTest : public TestWithParam<CreateICommandBehaviorFunc*> {
    public:
        ~ICommandBehaviorTest() override { delete behavior_; }
        void SetUp() override { behavior_ = (*GetParam())(); }
        void TearDown() override {
            delete behavior_;
            behavior_ = nullptr;
        }

    protected:
        ICommandBehavior* behavior_;
};


TEST_P(ICommandBehaviorTest, ReturnsNameOfLanguage) {
    EXPECT_EQ("java", behavior_->getLang("file.java"));
    EXPECT_EQ("java", behavior_->getLang("file.j"));
    EXPECT_EQ("python", behavior_->getLang("file.py"));
    EXPECT_EQ("picat", behavior_->getLang("file.pi"));
}


TEST_P(ICommandBehaviorTest, ReturnsTrueIfUnknowFileNameExtension) {
    EXPECT_TRUE(behavior_->getLang("file.javancer").empty());
    EXPECT_TRUE(behavior_->getLang("file.pythoniza").empty());
}

TEST_P(ICommandBehaviorTest, OptionThisTestFeeding) {
    // Simulating a feeding data from CLI option this
    cnh::arguments testArgs = cnh::initForOptionThis("sample.test", "Joe", "No desc", false);
    behavior_->feed(testArgs);
    EXPECT_EQ("sample.test", behavior_->fileName);
    EXPECT_EQ("Joe", behavior_->author);
    EXPECT_EQ("No desc", behavior_->description);
    EXPECT_EQ(false, behavior_->hasCopyRight);
}

TEST_P(ICommandBehaviorTest, OptionTheseTestFeeding) {
    // Simulating a feeding data from CLI option these
    std::vector<std::string> testFiles = {"samp1.test", "samp2.test", "samp3.test"};
    cnh::arguments testArgs = cnh::initForOptionThese(testFiles, "Mike", true);
    behavior_->feed(testArgs);
    EXPECT_EQ(testFiles, behavior_->fileNames);
    EXPECT_EQ("Mike", behavior_->author);
    EXPECT_EQ(true, behavior_->hasCopyRight);
}

TEST_P(ICommandBehaviorTest, OptionBunchTestFeeding) {
    // Simulating a feeding data from CLI option bunchof
    cnh::arguments testArgs = cnh::initForOptionBunch(4, ".php", "Donald", false);
    behavior_->feed(testArgs);
    EXPECT_EQ(4, behavior_->numOfFiles);
    EXPECT_EQ("Donald", behavior_->author);
    EXPECT_EQ(".php", behavior_->bunchExt);
    EXPECT_EQ(false, behavior_->hasCopyRight);
}

TEST_P(ICommandBehaviorTest, ReturnTrueIfFoundComment) {
    behavior_->blowCommentByExtensions(".cpp");
    EXPECT_TRUE(!behavior_->comment.empty());
    EXPECT_EQ("//", behavior_->comment);
    behavior_->blowCommentByExtensions(".go");
    EXPECT_TRUE(!behavior_->comment.empty());
    EXPECT_EQ("//", behavior_->comment);
    behavior_->blowCommentByExtensions(".py");
    EXPECT_TRUE(!behavior_->comment.empty());
    EXPECT_EQ("#", behavior_->comment);
    behavior_->blowCommentByExtensions(".css");
    EXPECT_TRUE(!behavior_->comment.empty());
    EXPECT_EQ("/*", behavior_->comment);
    behavior_->blowCommentByExtensions(".java");
    EXPECT_TRUE(!behavior_->comment.empty());
    EXPECT_EQ("//", behavior_->comment);
    behavior_->blowCommentByExtensions(".cs");
    EXPECT_TRUE(!behavior_->comment.empty());
    EXPECT_EQ("//", behavior_->comment);
}

TEST_P(ICommandBehaviorTest, LoadArgsToCNHEngine) {
    // Set up the necessary data
    behavior_->fileName = "testfile.txt";
    behavior_->author = "Test Author";
    behavior_->description = "Test Description";
    behavior_->hasCopyRight = true;
    behavior_->year = 2025;
    behavior_->comment = "//";
    behavior_->commentClosureOpt = "*/";

    // Call the method
    behavior_->loadArgsToCNHEngine();
    behavior_->engine.LoadDataValue("cnh_date", "2025-03-09"); // Avoid using dateOfCreation to avoid time issues

    // Verify that the data has been correctly loaded into the CnhEngine instance
    EXPECT_EQ(behavior_->engine.GetValue("cnh_file"), "testfile.txt");
    EXPECT_EQ(behavior_->engine.GetValue("cnh_name"), "Test Author");
    EXPECT_EQ(behavior_->engine.GetValue("cnh_date"), "2025-03-09");
    EXPECT_EQ(behavior_->engine.GetValue("cnh_description"), "Test Description");
    // year is refreshed from the clock by loadArgsToCNHEngine, so build the expectation from it
    EXPECT_EQ(behavior_->engine.GetValue("cnh_has_copyright"),
              "Copyright (C) " + std::to_string(behavior_->year) + " Test Author. All rights reserved.");
    EXPECT_EQ(behavior_->engine.GetValue("cnh_comment"), "//");
    EXPECT_EQ(behavior_->engine.GetValue("cnh_comment_closure"), "*/");
}

// Creates a unique, empty directory under the system temp directory and removes it
// (with everything in it) on destruction, so tests never write into the CWD.
class TempDir {
    public:
    TempDir() {
        const ::testing::TestInfo* info = ::testing::UnitTest::GetInstance()->current_test_info();
        std::string name = std::string("cnh_test_") + info->test_suite_name() + "_" + info->name();
        for (char& c : name) {
            if (c == '/' || c == '\\') c = '_';
        }
        path_ = std::filesystem::temp_directory_path() / name;
        std::filesystem::remove_all(path_);
        std::filesystem::create_directories(path_);
    }
    ~TempDir() {
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
    }
    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;
    const std::filesystem::path& path() const { return path_; }

    private:
    std::filesystem::path path_;
};

TEST_P(ICommandBehaviorTest, WriteFile) {
    // Write into a per-test temporary directory instead of the current directory
    TempDir tempDir;
    std::string fileName = (tempDir.path() / "testfile.py").generic_string();
    behavior_->fileName = fileName;
    behavior_->author = "Anderson";
    behavior_->description = "Test Description 2";
    behavior_->hasCopyRight = true;
    behavior_->year = 2025;

    // Call the WriteFile method
    behavior_->WriteFile();

    // Verify the contents of the file
    std::ifstream file(fileName);
    ASSERT_TRUE(file.is_open());

    std::string py_comment_decorator = "# **************************************************************************************************************";
    std::string py_filename = "# File: " + fileName;
    std::string py_author = "# Author: Anderson";
    std::string py_created = "# Created: ";
    std::string py_description = "# Description: Test Description 2";
    // year is refreshed from the clock by WriteFile, so build the expectation from it
    std::string py_copyright = "# Copyright (C) " + std::to_string(behavior_->year) + " Anderson. All rights reserved.";
    std::string py_main_1 = "def main():";
    std::string py_main_2 = "    print(\"Hello World!\")";
    std::string py_main_3 = "if __name__ == \"__main__\":";
    std::string py_main_4 = "    main()";

    std::string line;
    std::getline(file, line);
    EXPECT_EQ(line, py_comment_decorator);

    std::getline(file, line);
    EXPECT_EQ(line, py_filename);

    std::getline(file, line);
    EXPECT_EQ(line, py_author);

    // Created line skiped
    std::getline(file, line);

    std::getline(file, line);
    EXPECT_EQ(line, py_copyright);

    std::getline(file, line);
    EXPECT_EQ(line, py_description);

    std::getline(file, line);
    EXPECT_EQ(line, py_comment_decorator);

    // 2 new lines
    std::getline(file, line);
    std::getline(file, line);

    std::getline(file, line);
    EXPECT_EQ(line, py_main_1);

    std::getline(file, line);
    EXPECT_EQ(line, py_main_2);

    // 2 new lines
    std::getline(file, line);
    std::getline(file, line);

    std::getline(file, line);
    EXPECT_EQ(line, py_main_3);

    std::getline(file, line);
    EXPECT_EQ(line, py_main_4);

    file.close();
    // tempDir removes the generated file when it goes out of scope
}

// Portable helpers to set/unset the CNH_COPYRIGHT environment variable in tests
void setCopyrightEnv(const char* value) {
#ifdef _WIN32
    _putenv_s("CNH_COPYRIGHT", value);
#else
    setenv("CNH_COPYRIGHT", value, 1);
#endif
}

void unsetCopyrightEnv() {
#ifdef _WIN32
    _putenv_s("CNH_COPYRIGHT", "");
#else
    unsetenv("CNH_COPYRIGHT");
#endif
}

TEST_P(ICommandBehaviorTest, OptionThisWithCustomCopyrightHolder) {
    unsetCopyrightEnv();
    cnh::arguments testArgs = cnh::initForOptionThis("sample.test", "Joe", "No desc", false, "Acme Corp");
    behavior_->feed(testArgs);
    EXPECT_TRUE(behavior_->hasCopyRight);
    EXPECT_EQ("Acme Corp", behavior_->copyRightHolder);
}

TEST_P(ICommandBehaviorTest, CopyrightHolderDefaultsToAuthor) {
    unsetCopyrightEnv();
    cnh::arguments testArgs = cnh::initForOptionThese({"a.py"}, "Mike", true);
    behavior_->feed(testArgs);
    EXPECT_TRUE(behavior_->hasCopyRight);
    EXPECT_EQ("Mike", behavior_->copyRightHolder);
}

TEST_P(ICommandBehaviorTest, CopyrightHolderFromEnvVar) {
    setCopyrightEnv("Env Corp");
    cnh::arguments crArgs = cnh::initForOptionBunch(2, ".py", "Donald", true);
    behavior_->feed(crArgs);
    EXPECT_TRUE(behavior_->hasCopyRight);
    EXPECT_EQ("Env Corp", behavior_->copyRightHolder);

    // --crs overrides the environment variable
    cnh::arguments crsArgs = cnh::initForOptionBunch(2, ".py", "Donald", false, "Cli Corp");
    behavior_->feed(crsArgs);
    EXPECT_EQ("Cli Corp", behavior_->copyRightHolder);

    // The environment variable alone does not enable the copyright line
    cnh::arguments noCrArgs = cnh::initForOptionBunch(2, ".py", "Donald", false);
    behavior_->feed(noCrArgs);
    EXPECT_FALSE(behavior_->hasCopyRight);
    unsetCopyrightEnv();
}

TEST_P(ICommandBehaviorTest, LoadArgsToCNHEngineWithCustomHolder) {
    behavior_->fileName = "testfile.txt";
    behavior_->author = "Test Author";
    behavior_->hasCopyRight = true;
    behavior_->copyRightHolder = "Acme Corp";
    behavior_->loadArgsToCNHEngine();
    // loadArgsToCNHEngine sets year from the clock, so compare against that year
    std::string expected = "Copyright (C) " + std::to_string(behavior_->year) + " Acme Corp. All rights reserved.";
    EXPECT_EQ(behavior_->engine.GetValue("cnh_has_copyright"), expected);
}

TEST(CopyrightLineTest, BuildsLineFromHolder) {
    EXPECT_EQ("Copyright (C) 2026 Acme Corp. All rights reserved.", Helper::buildCopyrightLine(2026, "Acme Corp"));
}

TEST(CopyrightLineTest, AvoidsDoubledPeriod) {
    EXPECT_EQ("Copyright (C) 2026 Acme Inc. All rights reserved.", Helper::buildCopyrightLine(2026, "Acme Inc."));
}

TEST(CopyrightLineTest, UsesYearTemplateVerbatim) {
    EXPECT_EQ("Copyright (C) 2026 Acme. Confidential.",
              Helper::buildCopyrightLine(2026, "Copyright (C) {year} Acme. Confidential."));
    EXPECT_EQ("(C) 2020-2026 Acme 2026",
              Helper::buildCopyrightLine(2026, "(C) 2020-{year} Acme {year}"));
}

TEST(CopyrightLineTest, SanitizesLineBreaksAndWhitespace) {
    EXPECT_EQ("Copyright (C) 2026 Acme  Corp. All rights reserved.",
              Helper::buildCopyrightLine(2026, "  Acme\r\nCorp  "));
}

INSTANTIATE_TEST_SUITE_P(CommandBehavior, ICommandBehaviorTest, Values(&CreateOnlyFile, &CreateTestBehavior));


} //namespace
