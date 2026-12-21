// ****************************************************************************
// File: StaleDataTest.cpp
// Author: Sergio Ortiz Paz
// Created: Fri Dec 18 2026
// Description: Unit tests for values leaking from one file into the next
//              (CNH-18): with "these", each file is rendered as if it were the
//              only one, while the copyright line still reaches every file.
// ****************************************************************************

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include "../headers/BunchFileBehavior.h"
#include "../headers/ICommandBehavior.h"
#include "../headers/ManyFileBehavior.h"
#include "../headers/cnh_structs.h"

#include "gtest/gtest.h"

namespace {

namespace fs = std::filesystem;

// Both templates show every optional value that is set. They leave out the date, so
// two renderings of the same file are equal.
const char kBody[] =
    "File: {{ cnh_file }}\n"
    "{% if exists(\"cnh_comment\") %}\nOpen: {{ cnh_comment }}\n{% endif %}\n"
    "{% if exists(\"cnh_comment_closure\") %}\nClose: {{ cnh_comment_closure }}\n{% endif %}\n"
    "{% if exists(\"cnh_has_copyright\") %}\n{{ cnh_has_copyright }}\n{% endif %}\n";
const std::string kKnownTemplate = std::string("!!cnh {\"suffix\":\"py\"}\n") + kBody;
const std::string kUnknownTemplate = std::string("!!cnh {\"suffix\":\"unknown_ext_type\"}\n") + kBody;

// Answers to the header prompt for a file with an unknown extension
const std::string kInlineMarker = "y\n#\nn\n";
const std::string kMarkerPair = "y\n<!--\ny\n-->\n";
const std::string kNoHeader = "n\n";

void setEnv(const char* name, const std::optional<std::string>& value) {
#ifdef _WIN32
    _putenv_s(name, value ? value->c_str() : "");   // "" removes the variable
#else
    if (value) {
        setenv(name, value->c_str(), 1);
    } else {
        unsetenv(name);
    }
#endif
}

std::optional<std::string> getEnv(const char* name) {
    const char* value = std::getenv(name);
    return value != nullptr ? std::optional<std::string>(value) : std::nullopt;
}

// Makes std::cin read `input` while in scope.
class FakeStdin {
public:
    explicit FakeStdin(const std::string& input) : input_(input), previous_(std::cin.rdbuf(input_.rdbuf())) {
        std::cin.clear();
    }
    ~FakeStdin() {
        std::cin.rdbuf(previous_);
        std::cin.clear();
    }
    FakeStdin(const FakeStdin&) = delete;
    FakeStdin& operator=(const FakeStdin&) = delete;

private:
    std::istringstream input_;
    std::streambuf* previous_;
};

// Runs in a fresh work directory, with CNH_TEMPLATES pointing at the two templates
// above and CNH_COPYRIGHT unset.
class StaleDataTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        root_ = fs::temp_directory_path() / (std::string("cnh_stale_") + info->name());
        std::error_code ec;
        fs::remove_all(root_, ec);
        fs::create_directories(root_ / "templates");
        fs::create_directories(root_ / "work");
        std::ofstream(root_ / "templates" / "known.tpl") << kKnownTemplate;
        std::ofstream(root_ / "templates" / "unknown.tpl") << kUnknownTemplate;

        previousTemplates_ = getEnv("CNH_TEMPLATES");
        previousCopyright_ = getEnv("CNH_COPYRIGHT");
        setEnv("CNH_TEMPLATES", (root_ / "templates").string());
        setEnv("CNH_COPYRIGHT", std::nullopt);
        previousCwd_ = fs::current_path();
        fs::current_path(root_ / "work");
    }

    void TearDown() override {
        std::error_code ec;
        fs::current_path(previousCwd_, ec);
        setEnv("CNH_TEMPLATES", previousTemplates_);
        setEnv("CNH_COPYRIGHT", previousCopyright_);
        fs::remove_all(root_, ec);
    }

    // Runs the command with `input` as stdin and returns the content of each of
    // `files`, which are then removed so that the next run does not find them.
    static std::vector<std::string> create(ICommandBehavior& behavior, const cnh::arguments& args,
                                           const std::vector<std::string>& files, const std::string& input) {
        behavior.feed(args);
        const FakeStdin fakeStdin(input);
        ::testing::internal::CaptureStdout();
        EXPECT_EQ(0, behavior.CreateCode());
        ::testing::internal::GetCapturedStdout();

        std::vector<std::string> contents;
        for (const auto& file : files) {
            std::stringstream content;
            content << std::ifstream(file).rdbuf();
            contents.push_back(content.str());
            fs::remove(file);
        }
        return contents;
    }

    // "cnh these <files>" in a new run
    static std::vector<std::string> these(const std::vector<std::string>& files, const std::string& input,
                                          bool copyRight = false, const std::string& holder = "") {
        ManyFileBehavior behavior;
        return create(behavior, cnh::initForOptionThese(files, "Joe", copyRight, holder), files, input);
    }

    fs::path root_;
    fs::path previousCwd_;
    std::optional<std::string> previousTemplates_;
    std::optional<std::string> previousCopyright_;
};

TEST_F(StaleDataTest, KnownExtensionAfterCustomMarkersEqualsTheFileAlone) {
    for (const auto& answers : {kInlineMarker, kMarkerPair}) {
        SCOPED_TRACE(answers);
        const auto together = these({"a.xyz", "b.py"}, answers);
        EXPECT_NE(std::string::npos, together[0].find("Open: ")) << together[0];
        EXPECT_EQ("File: b.py\n", together[1]);
        EXPECT_EQ(these({"b.py"}, "")[0], together[1]);
    }
}

TEST_F(StaleDataTest, InlineMarkerAfterMarkerPairHasNoClosingMarker) {
    const auto together = these({"a.xyz", "b.abc"}, kMarkerPair + kInlineMarker);
    EXPECT_EQ("File: a.xyz\nOpen: <!--\nClose: -->\n", together[0]);
    EXPECT_EQ("File: b.abc\nOpen: #\n", together[1]);
    EXPECT_EQ(these({"b.abc"}, kInlineMarker)[0], together[1]);
}

TEST_F(StaleDataTest, DeclinedHeaderAfterCustomMarkersHasNoMarkers) {
    const auto together = these({"a.xyz", "b.abc"}, kMarkerPair + kNoHeader);
    EXPECT_EQ("File: b.abc\n", together[1]);
    EXPECT_EQ(these({"b.abc"}, kNoHeader)[0], together[1]);
}

TEST_F(StaleDataTest, CopyrightLineIsInEveryFile) {
    const std::vector<std::string> files = {"a.xyz", "b.py", "c.py"};
    const auto expectInEveryFile = [](const std::vector<std::string>& contents, const std::string& holder) {
        for (const auto& content : contents) {
            EXPECT_NE(std::string::npos, content.find(" " + holder + ". All rights reserved.")) << content;
        }
    };
    expectInEveryFile(these(files, kInlineMarker, true), "Joe");                 // --cr
    expectInEveryFile(these(files, kInlineMarker, false, "ACME"), "ACME");       // --crs
    setEnv("CNH_COPYRIGHT", "Env Corp");
    expectInEveryFile(these(files, kInlineMarker, true), "Env Corp");            // --cr and CNH_COPYRIGHT
}

// bunchof asks once for the whole bunch: there the markers do belong to every file.
TEST_F(StaleDataTest, BunchUsesTheMarkersInEveryFile) {
    BunchFileBehavior behavior;
    const auto contents = create(behavior, cnh::initForOptionBunch(2, ".xyz", "Joe", false),
                                 {"File1.xyz", "File2.xyz"}, kMarkerPair);
    EXPECT_EQ("File: File1.xyz\nOpen: <!--\nClose: -->\n", contents[0]);
    EXPECT_EQ("File: File2.xyz\nOpen: <!--\nClose: -->\n", contents[1]);
}

} // namespace
