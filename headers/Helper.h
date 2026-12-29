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
#include <vector>

class Helper {
private:
    Helper(); // Disallow creating an instance

public:
    // Outcome of looking up a resource directory: the directory found (empty when
    // none exists) and a description of every location that was rejected, in order.
    struct ResourceDirLookup {
        std::filesystem::path found;
        std::vector<std::string> tried;
    };

    // Directory holding the running executable, with symlinks resolved; empty if
    // the platform cannot tell.
    static std::filesystem::path getExecutableDir();
    // Install locations of the data subdirectory `subdir` (e.g. "cnh_templates"),
    // most specific first: relative to the executable, then the compiled-in
    // install directory. Every entry is absolute; the current directory is never used.
    static std::vector<std::filesystem::path> installedDataDirs(const std::string& subdir);
    // Returns the first existing directory among `envValue` (the value of the
    // environment variable `envName`, may be null) and `candidates`.
    static ResourceDirLookup lookupResourceDir(const std::string& envName, const char* envValue,
                                               const std::vector<std::filesystem::path>& candidates);
    // Error message for a failed lookup, listing every location tried.
    static std::string describeLookupFailure(const std::string& what, const std::string& envName,
                                             const ResourceDirLookup& lookup);

    // UTF-8 text of a path, for messages. Never throws, unlike path::string() on
    // Windows for characters outside the active code page.
    static std::string displayPath(const std::filesystem::path& path);

    // `text` with the ASCII letters A-Z in lower case. Every other byte, such as those of
    // a UTF-8 character, is unchanged. Use this rather than std::tolower, whose behaviour
    // is undefined for a negative char and depends on the locale.
    static std::string toLowerAscii(std::string text);
    // True for the ASCII letters and digits, whatever the locale.
    static bool isAsciiAlnum(char c);
    // The rule that `fileName` breaks, as text for an error message, or "" when the name
    // is accepted. The rules are documented in the README ("File names"). They are an
    // allow-list, and the only thing that keeps cnh from writing outside the current
    // directory: path separators and drive letters must stay rejected.
    static std::string fileNameError(const std::string& fileName);
    // True when fileNameError finds nothing wrong.
    static bool validateFileName(const std::string& fileName);
    // The rule that `ext`, the --ext value of bunchof, breaks, or "" when it is accepted: a
    // dot, then only letters, digits, '_', '-' and '+'. Like fileNameError, this keeps path
    // separators out of the names of the files created.
    static std::string bunchExtError(const std::string& ext);
    // True when stdin is an interactive terminal, so that there is someone to answer a prompt.
    static bool stdinIsTerminal();
    // True when `answer` is y/yes (any case); an empty answer takes `dflt` instead.
    static bool isYes(std::string answer, const std::string& dflt = "");
    // Reads one yes/no answer from `in` (see isYes). Returns nullopt when the
    // input has ended (EOF or stream error), so callers can tell it from "no".
    static std::optional<bool> questionReceptor(const std::string& dflt = "", std::istream& in = std::cin);
    // Reads lines from `in` into `value` until one is non-empty, asking again on
    // `out` after each empty line. Returns false when the input ends first.
    static bool readNonEmpty(std::string& value, std::istream& in = std::cin, std::ostream& out = std::cerr);
    // Directory of the legacy extdata files ($CNH_EXTDATA, then the install
    // locations), with a trailing separator. Throws runtime_error if none exists.
    static std::string getDataPath();
    // Directory of the .tpl templates ($CNH_TEMPLATES, then the install
    // locations). Throws runtime_error listing every location tried if none exists.
    // If CNH_TEMPLATES is set but is not a directory and an install location is used
    // instead, says so on stderr, once per run.
    static std::filesystem::path getTemplatePath();

    static std::string getExtension(const std::string& fileName);
    static std::string getNameOfFile(const std::string& fileName);
    static void replaceClassName(std::string& className, const std::string& fileName);
    // Builds the copyright line. If holderOrLine contains {year} it is used as the whole
    // line with {year} replaced; otherwise "Copyright (C) <year> <holder>. All rights reserved."
    static std::string buildCopyrightLine(int year, const std::string& holderOrLine);
    // Returns the CNH_COPYRIGHT environment variable, or "" when unset or empty.
    static std::string getEnvCopyrightHolder();
    // Asks whether a file with an unrecognized extension gets a comment header and,
    // if so, for its opening and optional closing comment syntax. Returns true and
    // sets both outputs (finalCommentChar is "" when there is no closing syntax)
    // when a header is wanted. Returns false, leaving the outputs untouched, when
    // the answer is no or the input ends at any of the prompts.
    static bool RequireHeaderAssistance(const std::string& fileName, std::string& initCommentChar, std::string& finalCommentChar,
                                        std::istream& in = std::cin, std::ostream& out = std::cerr);
};

#endif