// ****************************************************************************
// File: ResourceLookupTest.cpp
// Author: alucardthefish
// Created: Mon Dec  7 2026
// Description: Unit tests for the template / data directory lookup: the
//              environment variable, the install locations, the error message,
//              and that the current directory is never consulted.
// ****************************************************************************

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

#include "../headers/Helper.h"

#include "gtest/gtest.h"

namespace {

namespace fs = std::filesystem;

// A fresh, empty directory under the system temp directory, removed afterwards.
class ResourceLookupTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        root_ = fs::temp_directory_path() / (std::string("cnh_lookup_") + info->name());
        std::error_code ec;
        fs::remove_all(root_, ec);
        fs::create_directories(root_);
    }

    void TearDown() override {
        std::error_code ec;
        fs::current_path(previousCwd_, ec);
        fs::remove_all(root_, ec);
    }

    fs::path makeDir(const std::string& name) {
        const fs::path dir = root_ / name;
        fs::create_directories(dir);
        return dir;
    }

    fs::path root_;
    fs::path previousCwd_ = fs::current_path();
};

TEST_F(ResourceLookupTest, EnvironmentVariableWinsWhenItIsADirectory) {
    const fs::path fromEnv = makeDir("env");
    const fs::path installed = makeDir("installed");

    const auto lookup = Helper::lookupResourceDir("CNH_TEMPLATES", fromEnv.string().c_str(), {installed});

    EXPECT_EQ(fromEnv.string(), lookup.found.string());
}

TEST_F(ResourceLookupTest, MissingEnvironmentDirectoryFallsThroughToInstallLocation) {
    const fs::path missing = root_ / "does_not_exist";
    const fs::path installed = makeDir("installed");

    const auto lookup = Helper::lookupResourceDir("CNH_TEMPLATES", missing.string().c_str(), {installed});

    EXPECT_EQ(installed.string(), lookup.found.string());
    ASSERT_EQ(1u, lookup.tried.size());
    EXPECT_NE(std::string::npos, lookup.tried[0].find("CNH_TEMPLATES="));
    EXPECT_NE(std::string::npos, lookup.tried[0].find("not a directory"));
}

TEST_F(ResourceLookupTest, EnvironmentVariablePointingAtAFileIsRejected) {
    const fs::path file = root_ / "a_file.tpl";
    std::ofstream(file) << "not a directory";
    const fs::path installed = makeDir("installed");

    const auto lookup = Helper::lookupResourceDir("CNH_TEMPLATES", file.string().c_str(), {installed});

    EXPECT_EQ(installed.string(), lookup.found.string());
}

TEST_F(ResourceLookupTest, EmptyEnvironmentVariableCountsAsUnset) {
    const fs::path installed = makeDir("installed");

    const auto lookup = Helper::lookupResourceDir("CNH_TEMPLATES", "", {installed});

    EXPECT_EQ(installed.string(), lookup.found.string());
    ASSERT_EQ(1u, lookup.tried.size());
    EXPECT_EQ("CNH_TEMPLATES (not set)", lookup.tried[0]);
}

TEST_F(ResourceLookupTest, FirstExistingInstallLocationWins) {
    const fs::path first = makeDir("first");
    const fs::path second = makeDir("second");

    const auto lookup = Helper::lookupResourceDir("CNH_TEMPLATES", nullptr, {root_ / "missing", first, second});

    EXPECT_EQ(first.string(), lookup.found.string());
}

TEST_F(ResourceLookupTest, FailureListsEveryLocationTriedInOrder) {
    const fs::path missingEnv = root_ / "env_missing";
    const fs::path a = root_ / "a" / "cnh_templates";
    const fs::path b = root_ / "b" / "cnh_templates";

    const auto lookup = Helper::lookupResourceDir("CNH_TEMPLATES", missingEnv.string().c_str(), {a, b});

    EXPECT_TRUE(lookup.found.empty());
    ASSERT_EQ(3u, lookup.tried.size());

    const std::string message = Helper::describeLookupFailure("template", "CNH_TEMPLATES", lookup);
    const size_t envPos = message.find(missingEnv.string());
    const size_t aPos = message.find(a.string());
    const size_t bPos = message.find(b.string());
    ASSERT_NE(std::string::npos, envPos) << message;
    ASSERT_NE(std::string::npos, aPos) << message;
    ASSERT_NE(std::string::npos, bPos) << message;
    EXPECT_LT(envPos, aPos);
    EXPECT_LT(aPos, bPos);
}

TEST_F(ResourceLookupTest, ExecutableDirIsAnAbsoluteDirectory) {
    const fs::path dir = Helper::getExecutableDir();

    ASSERT_FALSE(dir.empty());
    EXPECT_TRUE(dir.is_absolute());
    EXPECT_TRUE(fs::is_directory(dir));
}

TEST_F(ResourceLookupTest, InstallLocationsAreAbsoluteAndEndInTheSubdirectory) {
    const auto dirs = Helper::installedDataDirs("cnh_templates");

    ASSERT_FALSE(dirs.empty());
    for (const auto& dir : dirs) {
        EXPECT_TRUE(dir.is_absolute()) << dir.string();
        EXPECT_EQ("cnh_templates", dir.filename().string()) << dir.string();
    }
    // The first location is relative to the executable.
    EXPECT_EQ(Helper::getExecutableDir().root_name().string(), dirs.front().root_name().string());
}

// The reported attack: cnh run in myproject/app/ next to a hostile myproject/templates/.
TEST_F(ResourceLookupTest, CurrentDirectoryIsNeverUsed) {
    const fs::path hostile = makeDir("templates");
    std::ofstream(hostile / "evil.tpl") << "!!cnh {\"suffix\":\"py\"}\nEVIL\n";
    fs::current_path(makeDir("app"));

    const auto lookup = Helper::lookupResourceDir("CNH_TEMPLATES", nullptr, Helper::installedDataDirs("templates"));

    std::error_code ec;
    if (!lookup.found.empty()) {
        EXPECT_FALSE(fs::equivalent(lookup.found, hostile, ec)) << lookup.found.string();
    }
    for (const auto& tried : lookup.tried) {
        EXPECT_EQ(std::string::npos, tried.find(hostile.string())) << tried;
    }
}

} // namespace
