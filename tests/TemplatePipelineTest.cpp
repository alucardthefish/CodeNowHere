// ****************************************************************************
// File: TemplatePipelineTest.cpp
// Author: alucardthefish
// Created: Sun Dec  6 2026
// Description: Unit tests for the live template pipeline: every shipped
//              template has a valid header and renders, no suffix maps to two
//              templates, the file-name allow-list, and template lookup.
// ****************************************************************************

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "../headers/Helper.h"
#include "../headers/cnhengine.h"
#include "../headers/injawrap.h"

#include "gtest/gtest.h"

namespace {

// Every template starts with this marker followed by a JSON object.
const std::string kHeaderMarker = "!!cnh ";

// The template directory, as the application resolves it. The test runner sets
// CNH_TEMPLATES to the source tree, so this never depends on the working directory.
fs::path templateDir() {
    return fs::path(Helper::getTemplatePath());
}

// All templates/*.tpl files, sorted so test order and names are stable.
std::vector<fs::path> listTemplates() {
    std::vector<fs::path> templates;
    std::error_code ec;
    const fs::path dir = templateDir();
    if (!fs::is_directory(dir, ec)) {
        return templates;
    }
    for (const auto& entry : fs::directory_iterator(dir, ec)) {
        if (entry.is_regular_file() && entry.path().extension() == ".tpl") {
            templates.push_back(entry.path());
        }
    }
    std::sort(templates.begin(), templates.end());
    return templates;
}

std::string readFirstLine(const fs::path& file) {
    std::ifstream in(file);
    std::string line;
    std::getline(in, line);
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

std::string toLower(std::string text) {
    for (char& c : text) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

// Parses the "!!cnh {...}" header. Returns a discarded value when it is not valid JSON.
json parseHeader(const std::string& header) {
    if (!header.starts_with(kHeaderMarker)) {
        return json(json::value_t::discarded);
    }
    return json::parse(header.substr(kHeaderMarker.size()), nullptr, false);
}

// The suffixes a parsed header declares: "suffix" is either a string or an array of strings.
std::vector<std::string> suffixesOf(const json& header) {
    std::vector<std::string> suffixes;
    if (!header.is_object() || !header.contains("suffix")) {
        return suffixes;
    }
    const json& suffix = header["suffix"];
    if (suffix.is_string()) {
        suffixes.push_back(suffix.get<std::string>());
    } else if (suffix.is_array()) {
        for (const auto& item : suffix) {
            if (item.is_string()) {
                suffixes.push_back(item.get<std::string>());
            }
        }
    }
    return suffixes;
}

std::string join(const std::set<std::string>& items) {
    std::string result;
    for (const auto& item : items) {
        if (!result.empty()) {
            result += ", ";
        }
        result += item;
    }
    return result;
}

// Builds a test name from the template file name, e.g. python.tpl -> python_tpl,
// c++.tpl -> cplusplus_tpl, c#.tpl -> csharp_tpl. GoogleTest only allows [A-Za-z0-9_].
std::string templateTestName(const ::testing::TestParamInfo<fs::path>& info) {
    std::string name;
    for (char c : info.param.filename().string()) {
        if (std::isalnum(static_cast<unsigned char>(c))) {
            name += c;
        } else if (c == '+') {
            name += "plus";
        } else if (c == '#') {
            name += "sharp";
        } else {
            name += '_';
        }
    }
    return name;
}

// ---------------------------------------------------------------------------
// Template validity: one test instance per templates/*.tpl
// ---------------------------------------------------------------------------

class TemplateValidity : public ::testing::TestWithParam<fs::path> {};

TEST_P(TemplateValidity, HasValidHeader) {
    const fs::path& file = GetParam();
    const std::string name = file.filename().string();

    std::ifstream in(file);
    ASSERT_TRUE(in.is_open()) << name << ": cannot open " << file.string();
    in.close();

    const std::string header = readFirstLine(file);
    ASSERT_TRUE(header.starts_with(kHeaderMarker))
        << name << ": first line must start with \"" << kHeaderMarker << "\", got: " << header;

    const json parsed = parseHeader(header);
    ASSERT_FALSE(parsed.is_discarded())
        << name << ": header is not valid JSON: " << header.substr(kHeaderMarker.size());
    ASSERT_TRUE(parsed.is_object()) << name << ": header must be a JSON object, got: " << parsed.dump();
    ASSERT_TRUE(parsed.contains("suffix")) << name << ": header has no \"suffix\": " << parsed.dump();

    const json& suffix = parsed["suffix"];
    ASSERT_TRUE(suffix.is_string() || suffix.is_array())
        << name << ": \"suffix\" must be a string or an array of strings, got: " << suffix.dump();
    if (suffix.is_array()) {
        ASSERT_FALSE(suffix.empty()) << name << ": \"suffix\" array is empty";
        for (const auto& item : suffix) {
            ASSERT_TRUE(item.is_string()) << name << ": \"suffix\" entry is not a string: " << item.dump();
        }
    }
    for (const auto& s : suffixesOf(parsed)) {
        EXPECT_FALSE(s.empty()) << name << ": \"suffix\" contains an empty string";
    }
}

TEST_P(TemplateValidity, Renders) {
    const fs::path& file = GetParam();
    const std::string name = file.filename().string();

    const std::string author = "Ada Lovelace";
    const std::string fileName = "sample_file.src";
    const std::string copyrightLine = Helper::buildCopyrightLine(2026, author);

    for (bool withCopyright : {false, true}) {
        SCOPED_TRACE(withCopyright ? "copyright on" : "copyright off");

        // The same data ICommandBehavior::loadArgsToCNHEngine provides, with fixed values
        InjaWrap inja;
        inja.SetValue("cnh_date", "Sun Dec 06 12:00:00 2026");
        inja.SetValue("cnh_file", fileName);
        inja.SetValue("cnh_name", author);
        inja.SetValue("cnh_description", "Fixed test description");
        inja.SetValue("cnh_comment", "//");
        if (withCopyright) {
            inja.SetValue("cnh_has_copyright", copyrightLine);
        }

        // InjaWrap is used directly to check the raw rendered text, header line included
        std::string rendered;
        ASSERT_NO_THROW(rendered = inja.RenderFile(file.string())) << name << ": rendering failed";

        // Like CnhEngine::RenderFile, drop the header line: it is not part of the output
        const size_t newline = rendered.find('\n');
        const std::string body = newline == std::string::npos ? "" : rendered.substr(newline + 1);
        EXPECT_NE(body.find_first_not_of(" \t\r\n"), std::string::npos) << name << ": rendered output is empty";
        EXPECT_NE(body.find(fileName), std::string::npos) << name << ": output does not contain the file name";
        EXPECT_NE(body.find(author), std::string::npos) << name << ": output does not contain the author";
        if (withCopyright) {
            EXPECT_NE(body.find(copyrightLine), std::string::npos) << name << ": copyright line missing";
        } else {
            EXPECT_EQ(body.find(copyrightLine), std::string::npos) << name << ": copyright line present but off";
        }
    }
}

// The template itself renders to output that ends with exactly one newline and no
// blank last line (CNH-23). CnhEngine::RenderFile drops trailing blank lines anyway;
// this keeps the shipped templates clean, so the generated file is what the template shows.
TEST_P(TemplateValidity, RawOutputEndsWithOneNewline) {
    const fs::path& file = GetParam();
    const std::string name = file.filename().string();

    for (bool withCopyright : {false, true}) {
        SCOPED_TRACE(withCopyright ? "copyright on" : "copyright off");

        InjaWrap inja;
        inja.SetValue("cnh_date", "Sun Dec 06 12:00:00 2026");
        inja.SetValue("cnh_file", "sample_file.src");
        inja.SetValue("cnh_name", "Ada Lovelace");
        inja.SetValue("cnh_description", "Fixed test description");
        inja.SetValue("cnh_comment", "//");
        if (withCopyright) {
            inja.SetValue("cnh_has_copyright", Helper::buildCopyrightLine(2026, "Ada Lovelace"));
        }

        std::string rendered;
        ASSERT_NO_THROW(rendered = inja.RenderFile(file.string())) << name << ": rendering failed";

        // Drop the header line, and the '\r' of a CRLF checkout: only the end of the text matters here
        const size_t newline = rendered.find('\n');
        std::string body = newline == std::string::npos ? "" : rendered.substr(newline + 1);
        std::erase(body, '\r');

        ASSERT_TRUE(body.ends_with('\n')) << name << ": output does not end with a newline";
        const size_t lastLineStart = body.find_last_of('\n', body.size() - 2);
        const std::string lastLine = body.substr(lastLineStart == std::string::npos ? 0 : lastLineStart + 1);
        EXPECT_NE(lastLine.find_first_not_of(" \t\f\v\n"), std::string::npos)
            << name << ": output ends with a blank line";
    }
}

INSTANTIATE_TEST_SUITE_P(Templates, TemplateValidity, ::testing::ValuesIn(listTemplates()), templateTestName);

// ---------------------------------------------------------------------------
// The template set as a whole
// ---------------------------------------------------------------------------

TEST(TemplateSet, DirectoryContainsTemplates) {
    const fs::path dir = templateDir();
    ASSERT_TRUE(fs::is_directory(dir)) << "template directory not found: " << dir.string();
    const auto templates = listTemplates();
    EXPECT_FALSE(templates.empty()) << "no .tpl files in " << dir.string();
    // WriteFile falls back to this template for unknown file types
    EXPECT_TRUE(fs::exists(dir / "aaa_unknow.tpl")) << "fallback template aaa_unknow.tpl is missing";
}

TEST(TemplateSet, NoSuffixMapsToTwoTemplates) {
    // Temporary allow-list of the duplicates that exist today. CNH-29 ([M2]) makes these
    // suffixes unique and deletes this list. Any other duplicate fails the test.
    const std::map<std::string, std::set<std::string>> knownDuplicates = {
        {"cc", {"c++.tpl", "c.tpl"}},
        {"m", {"matlab.tpl", "objective-c.tpl"}},
        {"pl", {"perl.tpl", "prolog.tpl"}},
    };

    // suffix -> templates declaring it. FindTemplates lower-cases the requested suffix,
    // so suffixes that differ only in case collide as well.
    std::map<std::string, std::set<std::string>> owners;
    for (const auto& file : listTemplates()) {
        // Invalid headers are reported by TemplateValidity.HasValidHeader
        for (const auto& suffix : suffixesOf(parseHeader(readFirstLine(file)))) {
            owners[toLower(suffix)].insert(file.filename().string());
        }
    }

    for (const auto& [suffix, files] : owners) {
        if (files.size() < 2) {
            continue;
        }
        const auto known = knownDuplicates.find(suffix);
        if (known != knownDuplicates.end() && known->second == files) {
            continue;
        }
        ADD_FAILURE() << "suffix \"" << suffix << "\" maps to more than one template: " << join(files);
    }

    // Keep the allow-list honest: once a duplicate is fixed its entry must go
    for (const auto& [suffix, files] : knownDuplicates) {
        const auto current = owners.find(suffix);
        if (current == owners.end() || current->second.size() < 2) {
            ADD_FAILURE() << "suffix \"" << suffix << "\" is no longer duplicated (" << join(files)
                          << "): remove it from knownDuplicates";
        }
    }
}

// ---------------------------------------------------------------------------
// Helper::validateFileName
// ---------------------------------------------------------------------------

struct FileNameCase {
    std::string fileName;
    bool accepted;
};

void expectValidation(const std::vector<FileNameCase>& cases) {
    for (const auto& c : cases) {
        EXPECT_EQ(c.accepted, Helper::validateFileName(c.fileName))
            << "file name \"" << c.fileName << "\" should be " << (c.accepted ? "accepted" : "rejected");
    }
}

TEST(ValidateFileName, AcceptsPlainFileNames) {
    expectValidation({
        {"a.py", true},
        {"my_file.test.js", true},
        {"my-file.cpp", true},
        {"Main2.JAVA", true},
        {".py", true},
        {"x.h++", true},
        {"x.c++", true},
        {"my_file.test.h++", true},
    });
}

TEST(ValidateFileName, RejectsPathsAndEmptyNames) {
    expectValidation({
        {"../x.py", false},
        {"..\\x.py", false},
        {"a/../../x.py", false},
        {"/tmp/x.py", false},
        {"C:\\x.py", false},
        {"C:x.py", false},
        {"src/foo.cpp", false},
        {"../x.h++", false},
        {"a.py\n", false},
        {"../x\na.py", false},  // each line is checked, not only the last one
        {"a/b.py", false},
        {"a\\b.py", false},
        {"/abs.py", false},
        {"", false},
        {".", false},
        {"..", false},
        {"my file.py", false},
    });
}

TEST(ValidateFileName, RejectsNamesOutsideTheNameExtForm) {
    expectValidation({
        {"Makefile", false},
        {"name.", false},
        {"a.b.c.d", false},
        {"c++.py", false},
        {"a.c++.txt", false},
        {"a.my_ext", false},
        {"a.b-c.js", false},
        {"a\xC3\xB1o.py", false},
    });
}

// The message names the rule that was broken (CNH-26).
TEST(FileNameError, StatesTheRuleThatWasBroken) {
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"", "is empty"},
        {"src/foo.cpp", "path separators"},
        {"../x.py", "path separators"},
        {"..\\x.py", "path separators"},
        {"C:\\x.py", "path separators"},
        {"C:x.py", "may contain only"},
        {"my file.py", "may contain only"},
        {"Makefile", "extension is required"},
        {"name.", "extension is required"},
        {"..", "extension is required"},
        {"a.b.c.d", "too many dots"},
        {"c++.py", "'+' is only allowed in the extension"},
        {"a.my_ext", "before the first dot"},
    };
    for (const auto& [fileName, rule] : cases) {
        const std::string error = Helper::fileNameError(fileName);
        EXPECT_NE(std::string::npos, error.find(rule)) << "file name \"" << fileName << "\": " << error;
    }
    EXPECT_EQ("", Helper::fileNameError("x.h++"));
}

// ---------------------------------------------------------------------------
// CnhEngine::FindTemplates
// ---------------------------------------------------------------------------

std::vector<std::string> foundTemplateNames(std::string_view fileName) {
    CnhEngine engine;
    std::vector<std::string> names;
    for (const auto& found : engine.FindTemplates(fileName)) {
        names.push_back(std::get<0>(found).filename().string());
    }
    return names;
}

TEST(FindTemplates, FindsTemplateForKnownExtension) {
    EXPECT_EQ(std::vector<std::string>{"python.tpl"}, foundTemplateNames("main.py"));
    EXPECT_EQ(std::vector<std::string>{"javascript.tpl"}, foundTemplateNames("my_file.test.js"));
}

TEST(FindTemplates, FindsTemplateForExtensionWithPlus) {
    EXPECT_EQ(std::vector<std::string>{"h++.tpl"}, foundTemplateNames("x.h++"));
    EXPECT_EQ(std::vector<std::string>{"c++.tpl"}, foundTemplateNames("x.c++"));
}

TEST(FindTemplates, MatchesExtensionCaseInsensitively) {
    EXPECT_EQ(std::vector<std::string>{"python.tpl"}, foundTemplateNames("MAIN.PY"));
    EXPECT_EQ(std::vector<std::string>{"python.tpl"}, foundTemplateNames("Main.Py"));
}

TEST(FindTemplates, ReturnsEmptyForUnknownExtension) {
    EXPECT_TRUE(foundTemplateNames("file.nosuchext").empty());
    EXPECT_TRUE(foundTemplateNames("Makefile").empty());
}

TEST(FindTemplates, FindsFallbackTemplate) {
    // ICommandBehavior::WriteFile uses this name to pick the generic template
    EXPECT_EQ(std::vector<std::string>{"aaa_unknow.tpl"}, foundTemplateNames("filename.unknown_ext_type"));
}

} // namespace
