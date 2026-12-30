// ****************************************************************************
// File: TemplateDiscoveryTest.cpp
// Author: alucardthefish
// Created: Sat Dec 12 2026
// Description: Unit tests for the template scan (CNH-17): a missing directory
//              is a clear error, and a template with a bad header is left out
//              with a warning that names it, without hiding the good ones.
// ****************************************************************************

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include "../headers/cnhengine.h"

#include "gtest/gtest.h"

namespace {

const char kValidTemplate[] = "!!cnh {\"suffix\":\"py\"}\nFile: {{ cnh_file }}\n";

// Sets CNH_TEMPLATES while in scope.
class ScopedTemplatesDir {
public:
    explicit ScopedTemplatesDir(const std::string& dir) {
        if (const char* value = std::getenv("CNH_TEMPLATES")) {
            previous_ = value;
        }
        set(dir);
    }
    ~ScopedTemplatesDir() { set(previous_); }
    ScopedTemplatesDir(const ScopedTemplatesDir&) = delete;
    ScopedTemplatesDir& operator=(const ScopedTemplatesDir&) = delete;

private:
    static void set(const std::optional<std::string>& value) {
#ifdef _WIN32
        _putenv_s("CNH_TEMPLATES", value ? value->c_str() : ""); // "" removes the variable
#else
        if (value) {
            setenv("CNH_TEMPLATES", value->c_str(), 1);
        } else {
            unsetenv("CNH_TEMPLATES");
        }
#endif
    }

    std::optional<std::string> previous_;
};

// A fresh template directory under the system temp directory, removed afterwards.
class TemplateDiscoveryTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        dir_ = fs::temp_directory_path() / (std::string("cnh_discovery_") + info->name());
        std::error_code ec;
        fs::remove_all(dir_, ec);
        fs::create_directories(dir_);
    }

    void TearDown() override {
        std::error_code ec;
        fs::remove_all(dir_, ec);
    }

    void addTemplate(const std::string& name, const std::string& content) {
        std::ofstream(dir_ / name, std::ios::binary) << content;
    }

    // Scans dir_ and returns the names of the usable templates, sorted.
    std::vector<std::string> scan() {
        std::ostringstream warnings;
        std::vector<std::string> names;
        for (const auto& found : CnhEngine::ScanTemplates(dir_, warnings)) {
            names.push_back(found.file.filename().string());
        }
        std::sort(names.begin(), names.end());
        warnings_ = warnings.str();
        return names;
    }

    // Scans a valid py.tpl next to bad.tpl with the given content: only py.tpl must be
    // usable, with one warning line that names bad.tpl and contains `reason`.
    void expectSkipped(const std::string& content, const std::string& reason) {
        SCOPED_TRACE("bad.tpl: " + content);
        addTemplate("py.tpl", kValidTemplate);
        addTemplate("bad.tpl", content);

        EXPECT_EQ(std::vector<std::string>{"py.tpl"}, scan());

        EXPECT_EQ(1, std::count(warnings_.begin(), warnings_.end(), '\n')) << warnings_;
        EXPECT_TRUE(warnings_.starts_with("cnh: warning: ")) << warnings_;
        EXPECT_NE(std::string::npos, warnings_.find("bad.tpl")) << warnings_;
        EXPECT_NE(std::string::npos, warnings_.find(reason)) << warnings_;
    }

    fs::path dir_;
    std::string warnings_;
};

TEST_F(TemplateDiscoveryTest, MissingDirectoryThrowsAndNamesThePath) {
    const fs::path missing = dir_ / "no_such_dir";
    try {
        CnhEngine::ScanTemplates(missing);
        FAIL() << "expected std::runtime_error";
    } catch (const std::runtime_error& e) {
        const std::string message = e.what();
        EXPECT_NE(std::string::npos, message.find("template directory not found: ")) << message;
        EXPECT_NE(std::string::npos, message.find("no_such_dir")) << message;
    }
}

TEST_F(TemplateDiscoveryTest, AFileInsteadOfADirectoryThrows) {
    addTemplate("py.tpl", kValidTemplate);
    EXPECT_THROW(CnhEngine::ScanTemplates(dir_ / "py.tpl"), std::runtime_error);
}

TEST_F(TemplateDiscoveryTest, EmptyDirectoryHasNoTemplates) {
    EXPECT_TRUE(scan().empty());
    EXPECT_EQ("", warnings_);
}

TEST_F(TemplateDiscoveryTest, ReadsStringAndArraySuffixes) {
    addTemplate("one.tpl", "!!cnh {\"suffix\":\"py\"}\n");
    addTemplate("two.tpl", "!!cnh {\"suffix\":[\"js\",\"mjs\"]}\r\n");
    addTemplate("notes.txt", "not a template");

    std::ostringstream warnings;
    auto templates = CnhEngine::ScanTemplates(dir_, warnings);
    std::sort(templates.begin(), templates.end(),
              [](const auto& a, const auto& b) { return a.file < b.file; });

    ASSERT_EQ(2u, templates.size());
    EXPECT_EQ(std::vector<std::string>{"py"}, templates[0].suffixes);
    EXPECT_EQ((std::vector<std::string>{"js", "mjs"}), templates[1].suffixes);
    EXPECT_EQ("", warnings.str());
}

// The order of fs::directory_iterator is unspecified (CNH-29). C.tpl sorts before a.tpl
// by character code, but NTFS lists it after, so an unsorted scan fails on Windows too.
TEST_F(TemplateDiscoveryTest, FirstTemplateInFileNameOrderKeepsASharedSuffix) {
    for (const char* name : {"z.tpl", "b.tpl", "C.tpl", "a.tpl", "y.tpl"}) {
        addTemplate(name, kValidTemplate);
    }
    const ScopedTemplatesDir templates(dir_.string());

    CnhEngine engine;
    EXPECT_EQ(dir_ / "C.tpl", engine.FindTemplate("main.py"));

    std::vector<std::string> names;
    for (const auto& found : CnhEngine::ScanTemplates(dir_)) {
        names.push_back(found.file.filename().string());
    }
    EXPECT_EQ((std::vector<std::string>{"C.tpl", "a.tpl", "b.tpl", "y.tpl", "z.tpl"}), names);
}

TEST_F(TemplateDiscoveryTest, SuffixesAreIndexedInLowerCase) {
    addTemplate("py.tpl", "!!cnh {\"suffix\":[\"PY\",\"Pyw\"]}\n");
    const ScopedTemplatesDir templates(dir_.string());

    CnhEngine engine;
    EXPECT_EQ(dir_ / "py.tpl", engine.FindTemplate("main.py"));
    EXPECT_EQ(dir_ / "py.tpl", engine.FindTemplate("main.PYW"));
    EXPECT_EQ(std::nullopt, engine.FindTemplate("main.js"));
}

TEST_F(TemplateDiscoveryTest, SkipsAHeaderThatIsNotValidJson) {
    expectSkipped("!!cnh {broken\nbody\n", "not valid JSON");
    expectSkipped("!!cnh {\"suffix\":\"py\"\nbody\n", "not valid JSON");
}

TEST_F(TemplateDiscoveryTest, SkipsAHeaderWithOnlyTheMarker) {
    expectSkipped("!!cnh", "nothing after !!cnh");
    expectSkipped("!!cnh\nbody\n", "nothing after !!cnh");
    expectSkipped("!!cnh \nbody\n", "nothing after !!cnh");
    expectSkipped("!!cnh\r\nbody\r\n", "nothing after !!cnh");
    expectSkipped("!!cnh \r\nbody\r\n", "nothing after !!cnh");
}

TEST_F(TemplateDiscoveryTest, SkipsAHeaderWithoutAUsableSuffix) {
    expectSkipped("!!cnh {\"name\":\"py\"}\nbody\n", "no \"suffix\"");
    expectSkipped("!!cnh {\"suffix\":5}\nbody\n", "no \"suffix\"");
    expectSkipped("!!cnh {\"suffix\":[]}\nbody\n", "no \"suffix\"");
    expectSkipped("!!cnh [\"suffix\"]\nbody\n", "no \"suffix\"");
}

TEST_F(TemplateDiscoveryTest, SkipsAFileWithoutAHeader) {
    expectSkipped("", "empty or cannot be read");
    expectSkipped("\nbody\n", "does not start with !!cnh");
    expectSkipped("File: {{ cnh_file }}\n", "does not start with !!cnh");
}

TEST_F(TemplateDiscoveryTest, SkipsADirectoryNamedLikeATemplate) {
    addTemplate("py.tpl", kValidTemplate);
    fs::create_directories(dir_ / "dir.tpl");

    EXPECT_EQ(std::vector<std::string>{"py.tpl"}, scan());
    EXPECT_NE(std::string::npos, warnings_.find("dir.tpl")) << warnings_;
}

} // namespace
