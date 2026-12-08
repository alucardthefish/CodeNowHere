// ****************************************************************************
// File: Helper.h
// Author: Sergio Ortiz Paz
// Created: Tue Feb  4 00:59:06 2020
// Description: Static class holding util methods
// ****************************************************************************
#ifndef HELPER_H
#define HELPER_H

#include <filesystem>
#include <string>
#include <iostream>
#include <fstream>
#include <optional>
#include <regex>
#include <vector>

using namespace std;

class Helper {
    private:
    Helper();   //Disallow creating an instance

    public:
    // Outcome of looking up a resource directory: the directory found (empty when
    // none exists) and a description of every location that was rejected, in order.
    struct ResourceDirLookup {
        std::filesystem::path found;
        vector<string> tried;
    };

    // Directory holding the running executable, with symlinks resolved; empty if
    // the platform cannot tell.
    static std::filesystem::path getExecutableDir();
    // Install locations of the data subdirectory `subdir` (e.g. "cnh_templates"),
    // most specific first: relative to the executable, then the compiled-in
    // install directory. Every entry is absolute; the current directory is never used.
    static vector<std::filesystem::path> installedDataDirs(const string& subdir);
    // Returns the first existing directory among `envValue` (the value of the
    // environment variable `envName`, may be null) and `candidates`.
    static ResourceDirLookup lookupResourceDir(const string& envName, const char* envValue,
                                               const vector<std::filesystem::path>& candidates);
    // Error message for a failed lookup, listing every location tried.
    static string describeLookupFailure(const string& what, const string& envName,
                                        const ResourceDirLookup& lookup);

    static bool validateFileName(const string& fileName);
    static bool fileExist(const string& fileName);
    // True when `answer` is y/yes (any case); an empty answer takes `dflt` instead.
    static bool isYes(string answer, const string& dflt = "");
    // Reads one yes/no answer from `in` (see isYes). Returns nullopt when the
    // input has ended (EOF or stream error), so callers can tell it from "no".
    static std::optional<bool> questionReceptor(const string& dflt = "", istream& in = cin);
    // Reads lines from `in` into `value` until one is non-empty, asking again on
    // `out` after each empty line. Returns false when the input ends first.
    static bool readNonEmpty(string& value, istream& in = cin, ostream& out = cout);
    // Directory of the legacy extdata files ($CNH_EXTDATA, then the install
    // locations), with a trailing separator. Throws runtime_error if none exists.
    static string getDataPath();
    // Directory of the .tpl templates ($CNH_TEMPLATES, then the install
    // locations). Throws runtime_error listing every location tried if none exists.
    static std::filesystem::path getTemplatePath();

    static string getExtension(const string& fileName);
    static string getNameOfFile(const string& fileName);
    static void replaceClassName(string& className, const string& fileName);
    // Builds the copyright line. If holderOrLine contains {year} it is used as the whole
    // line with {year} replaced; otherwise "Copyright (C) <year> <holder>. All rights reserved."
    static string buildCopyrightLine(int year, const string& holderOrLine);
    // Returns the CNH_COPYRIGHT environment variable, or "" when unset or empty.
    static string getEnvCopyrightHolder();
    // Asks whether a file with an unrecognized extension gets a comment header and,
    // if so, for its opening and optional closing comment syntax. Returns true and
    // sets both outputs (finalCommentChar is "" when there is no closing syntax)
    // when a header is wanted. Returns false, leaving the outputs untouched, when
    // the answer is no or the input ends at any of the prompts.
    static bool RequireHeaderAssistance(const string& fileName, string &initCommentChar, string &finalCommentChar,
                                        istream& in = cin, ostream& out = cout);
};

#endif