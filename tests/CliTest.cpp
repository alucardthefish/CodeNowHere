// ****************************************************************************
// File: CliTest.cpp
// Author: Sergio Ortiz Paz
// Created: Tue Dec  8 2026
// Description: Unit tests for the command-line layer (CNH-12): validation of
//              parsed arguments and the status CodeNowHere::Execute returns.
// ****************************************************************************

#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "../headers/CodeNowHere.h"
#include "../headers/cnh_cli.h"
#include "../headers/cnh_structs.h"
#include <docopt/docopt.h>

#include "gtest/gtest.h"

namespace {

using ArgMap = std::map<std::string, docopt::value>;

// Parses argv (without the program name) against the real usage text.
ArgMap parse(const std::vector<std::string>& argv) {
    return docopt::docopt_parse(cnh::USAGE, argv, true, true);
}

cnh::arguments parseArgs(const std::vector<std::string>& argv) {
    return cnh::parseArguments(parse(argv));
}

TEST(CliParseArguments, ThisCommand) {
    cnh::arguments args = parseArgs({"this", "a.py", "-a", "Joe", "-d", "Some desc", "--crs", "Acme"});
    EXPECT_TRUE(args.optThis);
    EXPECT_FALSE(args.optThese);
    EXPECT_FALSE(args.optBunch);
    EXPECT_EQ("a.py", args.fileName);
    EXPECT_EQ("Joe", args.author);
    EXPECT_EQ("Some desc", args.description);
    EXPECT_EQ("Acme", args.copyRightHolder);
    EXPECT_FALSE(args.copyRight);
}

TEST(CliParseArguments, TheseCommand) {
    cnh::arguments args = parseArgs({"these", "a.py", "b.go", "--cr"});
    EXPECT_TRUE(args.optThese);
    EXPECT_EQ((std::vector<std::string>{"a.py", "b.go"}), args.fileNames);
    EXPECT_TRUE(args.copyRight);
    EXPECT_TRUE(args.copyRightHolder.empty());
}

TEST(CliParseArguments, BunchOfCommand) {
    cnh::arguments args = parseArgs({"bunchof", "3", "--ext=.py"});
    EXPECT_TRUE(args.optBunch);
    EXPECT_EQ(3, args.numFiles);
    EXPECT_EQ(".py", args.bunchExt);

    EXPECT_EQ(".cpp", parseArgs({"bunchof", "2"}).bunchExt);
    EXPECT_EQ(0, parseArgs({"bunchof", "0"}).numFiles);
}

TEST(CliParseArguments, ForceAndNoPromptInEveryMode) {
    const std::vector<std::vector<std::string>> commands = {{"this", "a.py"}, {"these", "a.py", "b.py"}, {"bunchof", "2"}};
    for (std::vector<std::string> argv : commands) {
        SCOPED_TRACE(argv.front());
        EXPECT_FALSE(parseArgs(argv).force);
        EXPECT_FALSE(parseArgs(argv).noPrompt);
        argv.push_back("--force");
        EXPECT_TRUE(parseArgs(argv).force);
        EXPECT_FALSE(parseArgs(argv).noPrompt);
        argv.push_back("--no-prompt");
        EXPECT_TRUE(parseArgs(argv).force);
        EXPECT_TRUE(parseArgs(argv).noPrompt);
    }
}

TEST(CliParseArguments, InvalidNumFilesStopsTheRun) {
    for (const std::string text : {"abc", "5abc", "3.5", " 3", "", "99999999999999"}) {
        EXPECT_THROW(parseArgs({"bunchof", text}), cnh::usage_error) << "numfiles '" << text << "'";
    }
}

TEST(CliParseArguments, NegativeNumFilesStopsTheRun) {
    // docopt reads "-1" on the command line as an option, so build the map by hand
    ArgMap args = {
        {"bunchof", docopt::value(true)},
        {"<numfiles>", docopt::value(std::string("-1"))},
    };
    EXPECT_THROW(cnh::parseArguments(args), cnh::usage_error);
}

TEST(CliParseArguments, NumFilesErrorNamesTheValue) {
    try {
        parseArgs({"bunchof", "abc"});
        FAIL() << "expected cnh::usage_error";
    } catch (const cnh::usage_error& e) {
        EXPECT_NE(std::string(e.what()).find("'abc'"), std::string::npos) << e.what();
    }
}

TEST(CliParseArguments, NumFilesAboveTheLimitStopsTheRun) {
    EXPECT_EQ(cnh::DEFAULT_MAX_FILES, parseArgs({"bunchof", "1000"}).numFiles);
    try {
        parseArgs({"bunchof", "1001"});
        FAIL() << "expected cnh::usage_error";
    } catch (const cnh::usage_error& e) {
        const std::string message = e.what();
        EXPECT_NE(message.find("at most 1000 files"), std::string::npos) << message;
        EXPECT_NE(message.find("--max-files"), std::string::npos) << message;
    }

    // Without docopt's default the limit is the same
    const ArgMap partial = {{"bunchof", docopt::value(true)}, {"<numfiles>", docopt::value(std::string("1001"))}};
    EXPECT_THROW(cnh::parseArguments(partial), cnh::usage_error);
}

TEST(CliParseArguments, MaxFilesChangesTheLimit) {
    EXPECT_EQ(1001, parseArgs({"bunchof", "1001", "--max-files=1001"}).numFiles);
    EXPECT_THROW(parseArgs({"bunchof", "1002", "--max-files=1001"}), cnh::usage_error);
    EXPECT_THROW(parseArgs({"bunchof", "3", "--max-files=2"}), cnh::usage_error);
    for (const std::string text : {"abc", "5abc", "-1", "99999999999999"}) {
        try {
            parseArgs({"bunchof", "1", "--max-files=" + text});
            FAIL() << "expected cnh::usage_error for '" << text << "'";
        } catch (const cnh::usage_error& e) {
            EXPECT_NE(std::string(e.what()).find("--max-files value '" + text + "'"), std::string::npos) << e.what();
        }
    }
}

TEST(CliParseArguments, EmptyCopyrightHolderStopsTheRun) {
    // A literally empty value ("--crs ''") is already rejected by docopt itself.
    for (const std::string holder : {" ", "\t", " \r\n "}) {
        try {
            parseArgs({"this", "a.py", "--crs", holder});
            FAIL() << "expected cnh::usage_error for holder '" << holder << "'";
        } catch (const cnh::usage_error& e) {
            EXPECT_STREQ("--crs requires a non-empty copyright holder.", e.what());
        }
    }
}

TEST(CliParseArguments, UsageErrorIsAnInvalidArgument) {
    // main catches std::exception; callers may also catch std::invalid_argument
    EXPECT_THROW(parseArgs({"bunchof", "abc"}), std::invalid_argument);
}

TEST(CodeNowHereExecute, ThrowsWhenNoCommandIsSelected) {
    CodeNowHere app{cnh::arguments()};
    EXPECT_THROW(app.Execute(), std::logic_error);
}

TEST(CodeNowHereExecute, ReturnsZeroOnSuccess) {
    // Zero files: the command runs to completion without writing anything
    CodeNowHere app(cnh::initForOptionBunch(0, ".py", "Joe", false));
    EXPECT_EQ(0, app.Execute());
}

} // namespace
