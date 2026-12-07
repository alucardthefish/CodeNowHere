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
    static bool questionReceptor(string answer, string dflt = "");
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
    static bool RequireHeaderAssistance(const string& fileName, string &initCommentChar, string &finalCommentChar);
};

#endif