// ****************************************************************************
// File: CreateFileTest.cpp
// Author: Sergio Ortiz Paz
// Created: Mon Dec 28 2026
// Description: Unit tests for the create-file flow (CNH-38): the options of a
//              run, every outcome of FileCreator::createFile with a scripted
//              prompter, the prompters of --force and --no-prompt, and the
//              copyright line. Nothing here reads stdin.
// ****************************************************************************

#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "../headers/BunchFileBehavior.h"
#include "../headers/FileCreator.h"
#include "../headers/Helper.h"
#include "../headers/Prompter.h"
#include "../headers/RunReport.h"
#include "../headers/cnh_structs.h"

#include "gtest/gtest.h"

namespace {

namespace fs = std::filesystem;
using Status = cnh::CreateResult::Status;

void setEnv(const char* name, const std::optional<std::string>& value) {
#ifdef _WIN32
    _putenv_s(name, value ? value->c_str() : ""); // "" removes the variable
#else
    if (value) {
        setenv(name, value->c_str(), 1);
    } else {
        unsetenv(name);
    }
#endif
}

// Sets an environment variable while in scope.
class ScopedEnv {
public:
    ScopedEnv(const char* name, const std::optional<std::string>& value) : name_(name) {
        if (const char* current = std::getenv(name)) {
            previous_ = current;
        }
        setEnv(name, value);
    }
    ~ScopedEnv() { setEnv(name_, previous_); }
    ScopedEnv(const ScopedEnv&) = delete;
    ScopedEnv& operator=(const ScopedEnv&) = delete;

private:
    const char* name_;
    std::optional<std::string> previous_;
};

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

std::string readFile(const fs::path& file) {
    std::ifstream in(file);
    std::stringstream content;
    content << in.rdbuf();
    return content.str();
}

// Gives the scripted answers and records each question.
class ScriptedPrompter : public cnh::Prompter {
public:
    explicit ScriptedPrompter(bool overwrite = false, std::optional<cnh::CommentStyle> style = std::nullopt)
        : overwrite_(overwrite), style_(std::move(style)) {}

    bool confirmOverwrite(const std::string& fileName) override {
        questions.push_back("overwrite " + fileName);
        return overwrite_;
    }
    std::optional<cnh::CommentStyle> askCommentStyle(const std::string& fileName) override {
        questions.push_back("style " + fileName);
        return style_;
    }

    std::vector<std::string> questions;

private:
    bool overwrite_;
    std::optional<cnh::CommentStyle> style_;
};

using Questions = std::vector<std::string>;

// ------------------------------------------------------------- makeRunOptions

TEST(RunOptionsTest, TakesAuthorAndDescriptionFromTheArguments) {
    const auto options = cnh::makeRunOptions(cnh::initForOptionThis("sample.test", "Joe", "No desc", false));
    EXPECT_EQ("Joe", options.author);
    EXPECT_EQ("No desc", options.description);
    EXPECT_EQ(std::nullopt, options.copyrightHolder);
}

TEST(RunOptionsTest, AuthorDefaultsToTheUserOfTheEnvironment) {
    const cnh::arguments args = cnh::initForOptionThis("a.py", "", "", false);
    const ScopedEnv username("USERNAME", "windows_user");
    {
        const ScopedEnv user("USER", "unix_user");
        EXPECT_EQ("unix_user", cnh::makeRunOptions(args).author);
    }
    const ScopedEnv user("USER", std::nullopt);
    EXPECT_EQ("windows_user", cnh::makeRunOptions(args).author);
    const ScopedEnv noUsername("USERNAME", std::nullopt);
    EXPECT_EQ("Unknown User", cnh::makeRunOptions(args).author);
}

TEST(RunOptionsTest, CustomCopyrightHolderTurnsTheLineOn) {
    const ScopedEnv env("CNH_COPYRIGHT", std::nullopt);
    const auto options = cnh::makeRunOptions(cnh::initForOptionThis("a.py", "Joe", "", false, "Acme Corp"));
    EXPECT_EQ(std::optional<std::string>("Acme Corp"), options.copyrightHolder);
}

TEST(RunOptionsTest, CopyrightHolderDefaultsToAuthor) {
    const ScopedEnv env("CNH_COPYRIGHT", std::nullopt);
    const auto options = cnh::makeRunOptions(cnh::initForOptionThese({"a.py"}, "Mike", true));
    EXPECT_EQ(std::optional<std::string>("Mike"), options.copyrightHolder);
}

TEST(RunOptionsTest, CopyrightHolderFromEnvVar) {
    const ScopedEnv env("CNH_COPYRIGHT", "Env Corp");
    const auto holder = [](bool copyRight, const std::string& custom) {
        return cnh::makeRunOptions(cnh::initForOptionBunch(2, ".py", "Donald", copyRight, custom)).copyrightHolder;
    };
    EXPECT_EQ(std::optional<std::string>("Env Corp"), holder(true, ""));
    // --crs overrides the environment variable
    EXPECT_EQ(std::optional<std::string>("Cli Corp"), holder(false, "Cli Corp"));
    // The environment variable alone does not enable the copyright line
    EXPECT_EQ(std::nullopt, holder(false, ""));
}

// ----------------------------------------------------------------- createFile

// Shows every value a template can use, except the date.
const char kBody[] =
    "File: {{ cnh_file }}\nAuthor: {{ cnh_name }}\nDescription: {{ cnh_description }}\n"
    "{% if exists(\"cnh_comment\") %}\nOpen: {{ cnh_comment }}\n{% endif %}\n"
    "{% if exists(\"cnh_comment_closure\") %}\nClose: {{ cnh_comment_closure }}\n{% endif %}\n"
    "{% if exists(\"cnh_has_copyright\") %}\n{{ cnh_has_copyright }}\n{% endif %}\n";

// Runs in a fresh work directory, with three templates: known (py), the one for
// unknown types, and one that does not render (brk).
class CreateFileTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        root_ = fs::temp_directory_path() / (std::string("cnh_create_") + info->name());
        std::error_code ec;
        fs::remove_all(root_, ec);
        fs::create_directories(root_ / "templates");
        fs::create_directories(root_ / "work");
        std::ofstream(root_ / "templates" / "known.tpl") << "!!cnh {\"suffix\":\"py\"}\n"
                                                         << kBody;
        std::ofstream(root_ / "templates" / "unknown.tpl") << "!!cnh {\"suffix\":\"unknown_ext_type\"}\n"
                                                           << kBody;
        std::ofstream(root_ / "templates" / "broken.tpl") << "!!cnh {\"suffix\":\"brk\"}\n{{ cnh_file \n";
        env_ = std::make_unique<ScopedEnv>("CNH_TEMPLATES", (root_ / "templates").string());
        previousCwd_ = fs::current_path();
        fs::current_path(root_ / "work");
    }

    void TearDown() override {
        std::error_code ec;
        fs::current_path(previousCwd_, ec);
        env_.reset();
        fs::remove_all(root_, ec);
    }

    cnh::FileCreator creator_{cnh::RunOptions{"Joe", "Some desc", std::nullopt}};
    fs::path root_;
    fs::path previousCwd_;
    std::unique_ptr<ScopedEnv> env_;
};

TEST_F(CreateFileTest, NewFileIsCreatedWithoutAQuestion) {
    ScriptedPrompter prompter;
    const auto result = creator_.createFile({"a.py"}, prompter);
    EXPECT_EQ(Status::Created, result.status);
    EXPECT_EQ("", result.error);
    EXPECT_EQ("File: a.py\nAuthor: Joe\nDescription: Some desc\n", readFile("a.py"));
    EXPECT_EQ(Questions{}, prompter.questions);
}

// Known, unknown and failing types, and the lookups of isKnownType, share one scan (CNH-39).
TEST_F(CreateFileTest, EachTemplateHeaderIsReadOnceForManyFiles) {
    std::map<std::string, int> reads;
    cnh::FileCreator creator({"Joe", "", std::nullopt}, [&reads](const fs::path& file) {
        ++reads[file.filename().string()];
        return CnhEngine::ReadHeaderLine(file);
    });
    EXPECT_TRUE(reads.empty()); // the scan waits for the first use

    ScriptedPrompter prompter;
    EXPECT_TRUE(creator.isKnownType(".py"));
    for (int i = 1; i <= 50; ++i) {
        const std::string name = "f" + std::to_string(i);
        EXPECT_EQ(Status::Created, creator.createFile({name + ".py"}, prompter).status);
        EXPECT_EQ(Status::Created, creator.createFile({name + ".xyz"}, prompter).status);
        EXPECT_EQ(Status::Failed, creator.createFile({name + ".brk"}, prompter).status);
    }

    EXPECT_EQ((std::map<std::string, int>{{"broken.tpl", 1}, {"known.tpl", 1}, {"unknown.tpl", 1}}), reads);
}

TEST_F(CreateFileTest, ExistingFileIsKeptWhenDeclined) {
    std::ofstream("a.py") << "old\n";
    ScriptedPrompter prompter(false);
    EXPECT_EQ(Status::Skipped, creator_.createFile({"a.py"}, prompter).status);
    EXPECT_EQ("old\n", readFile("a.py"));
    EXPECT_EQ(Questions{"overwrite a.py"}, prompter.questions);
}

TEST_F(CreateFileTest, ExistingFileIsReplacedWhenAccepted) {
    std::ofstream("a.py") << "old\nold\nold\nold\nold\nold\nold\nold\nold\nold\nold\nold\nold\nold\nold\n";
    ScriptedPrompter prompter(true);
    EXPECT_EQ(Status::Created, creator_.createFile({"a.py"}, prompter).status);
    EXPECT_EQ("File: a.py\nAuthor: Joe\nDescription: Some desc\n", readFile("a.py"));
    EXPECT_EQ(Questions{"overwrite a.py"}, prompter.questions);
}

TEST_F(CreateFileTest, UnknownExtensionWithHeader) {
    ScriptedPrompter pair(false, cnh::CommentStyle{"<!--", "-->"});
    EXPECT_EQ(Status::Created, creator_.createFile({"a.xyz"}, pair).status);
    EXPECT_TRUE(readFile("a.xyz").ends_with("Open: <!--\nClose: -->\n")) << readFile("a.xyz");
    EXPECT_EQ(Questions{"style a.xyz"}, pair.questions);

    ScriptedPrompter inlineOnly(false, cnh::CommentStyle{"#", ""});
    EXPECT_EQ(Status::Created, creator_.createFile({"b.xyz"}, inlineOnly).status);
    EXPECT_TRUE(readFile("b.xyz").ends_with("Open: #\n")) << readFile("b.xyz");
}

TEST_F(CreateFileTest, UnknownExtensionWithoutHeader) {
    ScriptedPrompter prompter(false, std::nullopt);
    EXPECT_EQ(Status::Created, creator_.createFile({"a.xyz"}, prompter).status);
    EXPECT_EQ("File: a.xyz\nAuthor: Joe\nDescription: Some desc\n", readFile("a.xyz"));
    EXPECT_EQ(Questions{"style a.xyz"}, prompter.questions);
}

TEST_F(CreateFileTest, DeclinedFileOfUnknownTypeIsNotAskedAboutItsHeader) {
    std::ofstream("a.xyz") << "old\n";
    ScriptedPrompter prompter(false);
    EXPECT_EQ(Status::Skipped, creator_.createFile({"a.xyz"}, prompter).status);
    EXPECT_EQ(Questions{"overwrite a.xyz"}, prompter.questions);
}

TEST_F(CreateFileTest, WriteFailureIsReported) {
    ScriptedPrompter prompter;
    const auto result = creator_.createFile({"no_such_dir/a.py", false}, prompter);
    EXPECT_EQ(Status::Failed, result.status);
    EXPECT_TRUE(contains(result.error, "cannot open for writing")) << result.error;
    EXPECT_FALSE(fs::exists("no_such_dir"));
}

TEST_F(CreateFileTest, RenderFailureLeavesAnExistingFileUnchanged) {
    std::ofstream("a.brk") << "old\n";
    ScriptedPrompter prompter(true);
    const auto result = creator_.createFile({"a.brk"}, prompter);
    EXPECT_EQ(Status::Failed, result.status);
    EXPECT_TRUE(contains(result.error, "broken.tpl")) << result.error;
    EXPECT_EQ("old\n", readFile("a.brk"));
}

TEST_F(CreateFileTest, InvalidNameIsRejectedBeforeAnyQuestion) {
    std::ofstream(root_ / "x.py") << "old\n";
    ScriptedPrompter prompter(true);
    const auto result = creator_.createFile({"../x.py"}, prompter);
    EXPECT_EQ(Status::InvalidName, result.status);
    EXPECT_TRUE(contains(result.error, "path separators")) << result.error;
    EXPECT_EQ("old\n", readFile(root_ / "x.py"));
    EXPECT_EQ(Questions{}, prompter.questions);
}

TEST_F(CreateFileTest, CopyrightLineHasTheHolderAndTheCurrentYear) {
    cnh::FileCreator creator(cnh::RunOptions{"Joe", "", "Acme Corp"});
    ScriptedPrompter prompter;
    const std::time_t now = std::time(nullptr);
    const int year = 1900 + std::localtime(&now)->tm_year;
    EXPECT_EQ(Status::Created, creator.createFile({"a.py"}, prompter).status);
    EXPECT_TRUE(contains(readFile("a.py"), Helper::buildCopyrightLine(year, "Acme Corp"))) << readFile("a.py");
}

// The header question of bunchof comes once, and an existing file is never asked about.
TEST_F(CreateFileTest, BunchAsksOnlyForTheCommentStyleAndOnce) {
    std::ofstream("File1.xyz") << "old\n";
    ScriptedPrompter prompter(true, cnh::CommentStyle{"#", ""});
    BunchFileBehavior behavior;
    ::testing::internal::CaptureStdout();
    ::testing::internal::CaptureStderr();
    EXPECT_EQ(cnh::EXIT_OK, behavior.CreateCode(cnh::initForOptionBunch(3, ".XYZ", "Joe", false), prompter));
    EXPECT_EQ("cnh: skipped File1.xyz (exists)\n", ::testing::internal::GetCapturedStderr());
    EXPECT_EQ("File2.xyz created!\nFile3.xyz created!\n", ::testing::internal::GetCapturedStdout());
    EXPECT_EQ(1u, prompter.questions.size());
    EXPECT_EQ("old\n", readFile("File1.xyz"));
    EXPECT_TRUE(contains(readFile("File3.xyz"), "Open: #"));
}

// The shipped templates, as CTest and AllTests.cpp set them up
TEST(CreateFileShippedTemplates, PythonFile) {
    const fs::path file = fs::temp_directory_path() / "cnh_create_shipped.py";
    const std::string name = file.generic_string();
    fs::remove(file);
    cnh::FileCreator creator(cnh::RunOptions{"Anderson", "Test Description 2", "{year} Anderson"});
    ScriptedPrompter prompter;
    ASSERT_EQ(Status::Created, creator.createFile({name, false}, prompter).status);

    std::vector<std::string> lines;
    std::ifstream in(file);
    for (std::string line; std::getline(in, line);) {
        lines.push_back(line);
    }
    in.close();
    fs::remove(file);

    const std::string rule = "# " + std::string(110, '*');
    ASSERT_EQ(15u, lines.size());
    EXPECT_EQ(rule, lines[0]);
    EXPECT_EQ("# File: " + name, lines[1]);
    EXPECT_EQ("# Author: Anderson", lines[2]);
    EXPECT_TRUE(lines[3].starts_with("# Created: ")) << lines[3];
    EXPECT_TRUE(lines[4].ends_with(" Anderson")) << lines[4];
    EXPECT_EQ("# Description: Test Description 2", lines[5]);
    EXPECT_EQ(rule, lines[6]);
    EXPECT_EQ("def main():", lines[9]);
    EXPECT_EQ("    print(\"Hello World!\")", lines[10]);
    EXPECT_EQ("if __name__ == \"__main__\":", lines[13]);
    EXPECT_EQ("    main()", lines[14]);
}

// ------------------------------------------------------------------ prompters

TEST(MakePrompterTest, AnswersForEveryCombinationOfForceAndNoPrompt) {
    struct Case {
        bool force;
        bool noPrompt;
        bool overwrites;
        bool reads;
    };
    // The user answers no to the overwrite question, then gives "#" as the comment syntax
    for (const Case& c : {Case{false, false, false, true}, Case{true, false, true, true},
                          Case{false, true, false, false}, Case{true, true, true, false}}) {
        SCOPED_TRACE("force " + std::to_string(c.force) + ", noPrompt " + std::to_string(c.noPrompt));
        std::istringstream in(c.force ? "y\n#\nn\n" : "n\ny\n#\nn\n");
        std::ostringstream out;
        const auto prompter = cnh::makePrompter(c.force, c.noPrompt, in, out);
        EXPECT_EQ(c.overwrites, prompter->confirmOverwrite("a.xyz"));
        const auto style = prompter->askCommentStyle("a.xyz");
        ASSERT_EQ(c.reads, style.has_value());
        if (style) {
            EXPECT_EQ("#", style->opening);
            EXPECT_EQ("", style->closing);
        }
        EXPECT_EQ(c.reads, !out.str().empty()) << out.str();
        if (!c.reads) {
            EXPECT_EQ(0, static_cast<int>(in.tellg())); // the input is left alone
        }
    }
}

// ------------------------------------------------------------------ RunReport

TEST(RunReportTest, ExitCodeAndCount) {
    ::testing::internal::CaptureStdout();
    ::testing::internal::CaptureStderr();
    cnh::RunReport report;
    EXPECT_EQ(cnh::EXIT_OK, report.exitCode());
    report.add("a.py", {Status::Created, ""});
    report.add("b.py", {Status::Skipped, ""});
    EXPECT_EQ(cnh::EXIT_OK, report.exitCode());
    report.add("c.py", {Status::InvalidName, "bad name"});
    EXPECT_EQ(cnh::EXIT_USAGE, report.exitCode());
    report.add("d.py", {Status::Failed, "disk full"});
    EXPECT_EQ(cnh::EXIT_USAGE, report.exitCode());
    EXPECT_EQ(1, report.created());
    EXPECT_EQ("cnh: skipped b.py (exists)\ncnh: c.py: bad name\ncnh: d.py: disk full\n",
              ::testing::internal::GetCapturedStderr());
    EXPECT_EQ("a.py created!\n", ::testing::internal::GetCapturedStdout());
}

// ------------------------------------------------------------- copyright line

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

} // namespace
