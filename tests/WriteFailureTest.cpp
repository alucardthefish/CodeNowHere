// ****************************************************************************
// File: WriteFailureTest.cpp
// Author: Sergio Ortiz Paz
// Created: Tue Dec  8 2026
// Description: Unit tests for failed file creation (CNH-16): render and write
//              errors propagate, no empty file is left behind, only files that
//              were really written are counted, and CreateCode returns 1 (2 for
//              an invalid name).
//              Also checks that a written file ends with one newline (CNH-23).
// ****************************************************************************

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "../headers/BunchFileBehavior.h"
#include "../headers/ICommandBehavior.h"
#include "../headers/ManyFileBehavior.h"
#include "../headers/OnlyFileBehavior.h"
#include "../headers/cnh_structs.h"
#include "../headers/cnhengine.h"

#include "gtest/gtest.h"

namespace {

namespace fs = std::filesystem;

// Renders every file it is given: the template only uses values that are always set.
const char kGoodTemplate[] = "!!cnh {\"suffix\":[\"py\",\"js\"]}\nFile: {{ cnh_file }}\nAuthor: {{ cnh_name }}\n";
// The expression is never closed: inja fails to parse the body.
const char kBrokenTemplate[] = "!!cnh {\"suffix\":\"brk\"}\nFile: {{ cnh_file \n";
// Ends with blank lines, some of them only spaces, a form feed or a vertical tab, and a final
// block that renders to nothing.
const char kTrailingTemplate[] =
    "!!cnh {\"suffix\":\"trl\"}\nFile: {{ cnh_file }}\n\n  \n\f\n \v\t\n{% if false %}\nnever\n{% endif %}\n\n";
// The last line has no newline.
const char kNoEolTemplate[] = "!!cnh {\"suffix\":\"noeol\"}\nFile: {{ cnh_file }}";
// CRLF line endings and a blank CRLF line at the end.
const char kCrlfTemplate[] = "!!cnh {\"suffix\":\"crlf\"}\r\nFile: {{ cnh_file }}\r\nAuthor: {{ cnh_name }}\r\n\r\n";
// Converted to CRLF twice: lines end with "\r\r\n".
const char kDoubleCrlfTemplate[] = "!!cnh {\"suffix\":\"crlf2\"}\r\r\nFile: {{ cnh_file }}\r\r\nAuthor: {{ cnh_name }}\r\r\n";
// Renders to blank lines only.
const char kBlankTemplate[] = "!!cnh {\"suffix\":\"blank\"}\n\n  \n{% if false %}\nnever\n{% endif %}\n";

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

// Reads in text mode: on Windows "\r\n" reads back as "\n".
std::string readFile(const fs::path& file) {
    std::ifstream in(file);
    std::stringstream content;
    content << in.rdbuf();
    return content.str();
}

// Reads the bytes on disk, with no line-ending translation.
std::string readBytes(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    std::stringstream content;
    content << in.rdbuf();
    return content.str();
}

// Writes the bytes given, with no line-ending translation, so a CRLF fixture is CRLF on every OS.
void writeFile(const fs::path& file, const std::string& content) {
    std::ofstream out(file, std::ios::binary);
    out << content;
}

// `text` as WriteFile puts it on disk: lines end with "\r\n" on Windows, "\n" elsewhere.
std::string withNativeLineEndings(const std::string& text) {
#ifdef _WIN32
    std::string native;
    for (char c : text) {
        if (c == '\n') {
            native += '\r';
        }
        native += c;
    }
    return native;
#else
    return text;
#endif
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// Only to reach WriteFile directly
class WriteOnlyBehavior : public ICommandBehavior {
public:
    int CreateCode() override { return 0; }
};

// Runs in a fresh work directory, with CNH_TEMPLATES pointing at the fixture
// templates: good.tpl (py, js), broken.tpl (brk, does not render) and the
// end-of-file cases trailing.tpl, noeol.tpl, crlf.tpl, crlf2.tpl and blank.tpl.
class WriteFailureTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        root_ = fs::temp_directory_path() / (std::string("cnh_write_") + info->name());
        std::error_code ec;
        fs::remove_all(root_, ec);
        templates_ = root_ / "templates";
        work_ = root_ / "work";
        fs::create_directories(templates_);
        fs::create_directories(work_);
        writeFile(templates_ / "good.tpl", kGoodTemplate);
        writeFile(templates_ / "broken.tpl", kBrokenTemplate);
        writeFile(templates_ / "trailing.tpl", kTrailingTemplate);
        writeFile(templates_ / "noeol.tpl", kNoEolTemplate);
        writeFile(templates_ / "crlf.tpl", kCrlfTemplate);
        writeFile(templates_ / "crlf2.tpl", kDoubleCrlfTemplate);
        writeFile(templates_ / "blank.tpl", kBlankTemplate);

        const char* current = std::getenv("CNH_TEMPLATES");
        if (current != nullptr) {
            previousTemplates_ = current;
        }
        setEnv("CNH_TEMPLATES", templates_.string());
        previousCwd_ = fs::current_path();
        fs::current_path(work_);
    }

    void TearDown() override {
        std::error_code ec;
        fs::current_path(previousCwd_, ec);
        setEnv("CNH_TEMPLATES", previousTemplates_);
        fs::remove_all(root_, ec);
    }

    // Runs CreateCode, capturing what it prints.
    int run(ICommandBehavior& behavior, const cnh::arguments& args) {
        behavior.feed(args);
        ::testing::internal::CaptureStdout();
        ::testing::internal::CaptureStderr();
        const int rc = behavior.CreateCode();
        err_ = ::testing::internal::GetCapturedStderr();
        out_ = ::testing::internal::GetCapturedStdout();
        return rc;
    }

    fs::path root_;
    fs::path templates_;
    fs::path work_;
    fs::path previousCwd_;
    std::optional<std::string> previousTemplates_;
    std::string out_;
    std::string err_;
};

// ------------------------------------------------------------------ RenderFile

TEST_F(WriteFailureTest, RenderFailurePropagatesAndNamesTheTemplate) {
    CnhEngine engine;
    engine.LoadDataValue("cnh_file", "bad.brk");
    try {
        engine.RenderFile((templates_ / "broken.tpl").string());
        FAIL() << "expected std::runtime_error";
    } catch (const std::runtime_error& e) {
        EXPECT_TRUE(contains(e.what(), "broken.tpl")) << e.what();
    }
}

TEST_F(WriteFailureTest, RenderingAMissingTemplateThrows) {
    CnhEngine engine;
    EXPECT_THROW(engine.RenderFile((templates_ / "no_such.tpl").string()), std::runtime_error);
}

// ------------------------------------------------------------------- WriteFile

TEST_F(WriteFailureTest, WriteFileThrowsWhenThePathCannotBeOpened) {
    WriteOnlyBehavior behavior;
    behavior.feed(cnh::initForOptionThis("no_such_dir/x.py", "Joe", "", false));
    try {
        behavior.WriteFile();
        FAIL() << "expected std::runtime_error";
    } catch (const std::runtime_error& e) {
        EXPECT_TRUE(contains(e.what(), "cannot open for writing")) << e.what();
    }
    EXPECT_FALSE(fs::exists(work_ / "no_such_dir"));
}

TEST_F(WriteFailureTest, WriteFileCreatesNoFileWhenRenderingFails) {
    WriteOnlyBehavior behavior;
    behavior.feed(cnh::initForOptionThis("bad.brk", "Joe", "", false));
    EXPECT_THROW(behavior.WriteFile(), std::runtime_error);
    EXPECT_FALSE(fs::exists(work_ / "bad.brk"));
}

TEST_F(WriteFailureTest, WriteFileReplacesExistingContent) {
    writeFile(work_ / "ok.py", "OLD CONTENT\nOLD CONTENT\nOLD CONTENT\n");
    WriteOnlyBehavior behavior;
    behavior.feed(cnh::initForOptionThis("ok.py", "Joe", "", false));
    behavior.WriteFile();
    const std::string content = readFile(work_ / "ok.py");
    EXPECT_TRUE(contains(content, "File: ok.py")) << content;
    EXPECT_FALSE(contains(content, "OLD CONTENT")) << content;
}

// A generated file ends with exactly one newline and no blank last line, and its lines
// end with "\r\n" on Windows and "\n" elsewhere, whatever the template uses (CNH-23).
TEST_F(WriteFailureTest, WriteFileEndsWithExactlyOneNewline) {
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"ok.py", "File: ok.py\nAuthor: Joe\n"},     // template ends with one newline
        {"x.trl", "File: x.trl\n"},                  // template ends with blank lines
        {"x.noeol", "File: x.noeol\n"},              // template has no final newline
        {"x.crlf", "File: x.crlf\nAuthor: Joe\n"},   // template has CRLF line endings
        {"x.crlf2", "File: x.crlf2\nAuthor: Joe\n"}, // template has "\r\r\n" line endings
    };
    for (const auto& [fileName, expected] : cases) {
        SCOPED_TRACE(fileName);
        WriteOnlyBehavior behavior;
        behavior.feed(cnh::initForOptionThis(fileName, "Joe", "", false));
        behavior.WriteFile();
        EXPECT_EQ(withNativeLineEndings(expected), readBytes(work_ / fileName));
    }
}

// Output that is blank throughout gives an empty file, not a file with one blank line.
TEST_F(WriteFailureTest, WriteFileCreatesAnEmptyFileForBlankOutput) {
    WriteOnlyBehavior behavior;
    behavior.feed(cnh::initForOptionThis("x.blank", "Joe", "", false));
    behavior.WriteFile();
    ASSERT_TRUE(fs::exists(work_ / "x.blank"));
    EXPECT_EQ("", readBytes(work_ / "x.blank"));
}

// ------------------------------------------------------------------------ this

TEST_F(WriteFailureTest, ThisReturnsZeroWhenTheFileIsCreated) {
    OnlyFileBehavior behavior;
    EXPECT_EQ(0, run(behavior, cnh::initForOptionThis("ok.py", "Joe", "", false)));
    EXPECT_TRUE(contains(out_, "ok.py created!")) << out_;
    EXPECT_EQ("", err_);
    EXPECT_TRUE(fs::exists(work_ / "ok.py"));
}

TEST_F(WriteFailureTest, ThisReportsARenderFailureOnStderrAndReturnsOne) {
    OnlyFileBehavior behavior;
    EXPECT_EQ(1, run(behavior, cnh::initForOptionThis("bad.brk", "Joe", "", false)));
    EXPECT_FALSE(contains(out_, "created")) << out_;
    EXPECT_TRUE(contains(err_, "cnh: bad.brk: ")) << err_;
    EXPECT_TRUE(contains(err_, "broken.tpl")) << err_;
    EXPECT_FALSE(fs::exists(work_ / "bad.brk"));
}

TEST_F(WriteFailureTest, ThisReturnsTwoForAnInvalidFileName) {
    OnlyFileBehavior behavior;
    EXPECT_EQ(2, run(behavior, cnh::initForOptionThis("../x.py", "Joe", "", false)));
    EXPECT_TRUE(contains(err_, "cnh: ../x.py: not a valid file name")) << err_;
}

// ----------------------------------------------------------------------- these

TEST_F(WriteFailureTest, TheseCountsOnlyTheFilesThatWereCreated) {
    ManyFileBehavior behavior;
    const int rc = run(behavior, cnh::initForOptionThese({"ok.py", "bad.brk", "ok2.js"}, "Joe", false));
    EXPECT_EQ(1, rc);
    EXPECT_TRUE(contains(out_, "Output: 2/3 files were created")) << out_;
    EXPECT_TRUE(contains(out_, "ok.py created!")) << out_;
    EXPECT_TRUE(contains(out_, "ok2.js created!")) << out_;
    EXPECT_FALSE(contains(out_, "bad.brk created!")) << out_;
    EXPECT_TRUE(contains(err_, "cnh: bad.brk: ")) << err_;
    EXPECT_TRUE(fs::exists(work_ / "ok.py"));
    EXPECT_TRUE(fs::exists(work_ / "ok2.js"));
    EXPECT_FALSE(fs::exists(work_ / "bad.brk"));
}

TEST_F(WriteFailureTest, TheseReturnsTwoForAnInvalidFileNameAndCreatesTheOthers) {
    ManyFileBehavior behavior;
    // 2 also when another file fails with 1
    EXPECT_EQ(2, run(behavior, cnh::initForOptionThese({"ok.py", "a/b.py", "bad.brk"}, "Joe", false)));
    EXPECT_TRUE(contains(out_, "Output: 1/3 files were created")) << out_;
    EXPECT_TRUE(contains(err_, "cnh: a/b.py: not a valid file name")) << err_;
}

TEST_F(WriteFailureTest, TheseReturnsZeroWhenEveryFileIsCreated) {
    ManyFileBehavior behavior;
    EXPECT_EQ(0, run(behavior, cnh::initForOptionThese({"ok.py", "ok2.js"}, "Joe", false)));
    EXPECT_TRUE(contains(out_, "Output: 2/2 files were created")) << out_;
    EXPECT_EQ("", err_);
}

// --------------------------------------------------------------------- bunchof

TEST_F(WriteFailureTest, BunchReportsEveryFailedFileAndReturnsOne) {
    BunchFileBehavior behavior;
    EXPECT_EQ(1, run(behavior, cnh::initForOptionBunch(2, ".brk", "Joe", false)));
    EXPECT_FALSE(contains(out_, "created")) << out_;
    EXPECT_TRUE(contains(err_, "cnh: File1.brk: ")) << err_;
    EXPECT_TRUE(contains(err_, "cnh: File2.brk: ")) << err_;
    EXPECT_FALSE(fs::exists(work_ / "File1.brk"));
    EXPECT_FALSE(fs::exists(work_ / "File2.brk"));
}

TEST_F(WriteFailureTest, BunchReturnsZeroWhenEveryFileIsCreated) {
    BunchFileBehavior behavior;
    EXPECT_EQ(0, run(behavior, cnh::initForOptionBunch(2, ".py", "Joe", false)));
    EXPECT_TRUE(fs::exists(work_ / "File1.py"));
    EXPECT_TRUE(fs::exists(work_ / "File2.py"));
    EXPECT_EQ("", err_);
}

TEST_F(WriteFailureTest, BunchRejectsAnExtensionWithoutADot) {
    BunchFileBehavior behavior;
    EXPECT_EQ(2, run(behavior, cnh::initForOptionBunch(2, "py", "Joe", false)));
    EXPECT_TRUE(contains(err_, "--ext must start with a dot")) << err_;
    EXPECT_FALSE(fs::exists(work_ / "File1py"));
}

TEST_F(WriteFailureTest, BunchAcceptsAnExtensionWithPlus) {
    writeFile(templates_ / "plus.tpl", "!!cnh {\"suffix\":\"h++\"}\nFile: {{ cnh_file }}\n");
    BunchFileBehavior behavior;
    EXPECT_EQ(0, run(behavior, cnh::initForOptionBunch(1, ".h++", "Joe", false)));
    EXPECT_EQ("File: File1.h++\n", readFile(work_ / "File1.h++"));
}

// ------------------------------------------------------------- path traversal

// No command writes outside the current directory (CNH-26).
TEST_F(WriteFailureTest, PathsAreRejectedInEveryMode) {
    const std::vector<std::string> paths = {
        "../x.py",
        "a/../../x.py",
        "/tmp/x.py",
        "C:\\x.py",
        "..\\x.py",
        "src/foo.cpp",
    };
    for (const auto& path : paths) {
        SCOPED_TRACE(path);
        const std::string expected = "cnh: " + path + ": not a valid file name: file names must not contain path separators";

        OnlyFileBehavior only;
        EXPECT_EQ(2, run(only, cnh::initForOptionThis(path, "Joe", "", false)));
        EXPECT_TRUE(contains(err_, expected)) << err_;

        ManyFileBehavior many;
        EXPECT_EQ(2, run(many, cnh::initForOptionThese({path}, "Joe", false)));
        EXPECT_TRUE(contains(err_, expected)) << err_;

        BunchFileBehavior bunch;
        EXPECT_EQ(2, run(bunch, cnh::initForOptionBunch(1, "." + path, "Joe", false)));
        EXPECT_TRUE(contains(err_, "--ext may contain only")) << err_;
    }
    EXPECT_TRUE(fs::is_empty(work_));
    EXPECT_FALSE(fs::exists(root_ / "x.py"));
}

} // namespace
