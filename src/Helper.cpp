// ****************************************************************************
// File: Helper.cpp
// Author: Sergio Ortiz Paz
// Created: Tue Feb  4 01:00:22 2020
// Description: Implement util methods
// ****************************************************************************

#if defined(_WIN32)
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#elif defined(__APPLE__)
#  include <mach-o/dyld.h>
#endif
#if !defined(_WIN32)
#  include <unistd.h>
#endif

#include "../headers/Helper.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <set>
#include <stdexcept>
#include <system_error>
#include <utility>

using std::istream;
using std::ostream;
using std::string;
using std::vector;
namespace fs = std::filesystem;

namespace {

// Install-time layout, passed in by CMake (see the top-level CMakeLists.txt).
// CNH_DATADIR_FROM_BINDIR: the data directory relative to the executable's directory.
// CNH_DATADIR: the absolute data directory for the configured install prefix.
fs::path dataDirFromBinDir() {
#ifdef CNH_DATADIR_FROM_BINDIR
    return fs::path(CNH_DATADIR_FROM_BINDIR);
#else
    return fs::path("..") / "share" / "cnh";
#endif
}

bool isDirectory(const fs::path& path) {
    std::error_code ec;
    return !path.empty() && fs::is_directory(path, ec);
}

fs::path resolveResourceDir(const string& what, const char* envName, const string& subdir) {
    const char* envValue = std::getenv(envName);
    const Helper::ResourceDirLookup lookup =
        Helper::lookupResourceDir(envName, envValue, Helper::installedDataDirs(subdir));
    if (lookup.found.empty()) {
        throw std::runtime_error(Helper::describeLookupFailure(what, envName, lookup));
    }
    // The variable is looked at first, so if it is set and anything was rejected, it was.
    const bool envRejected = envValue != nullptr && envValue[0] != '\0' && !lookup.tried.empty();
    // Looked up more than once per run: warn only the first time.
    static std::set<string> warned;
    if (envRejected && warned.insert(envName).second) {
        std::cerr << "cnh: warning: ignoring " << lookup.tried.front() << "; using "
                  << Helper::displayPath(lookup.found) << '\n';
    }
    return lookup.found;
}

} // namespace

string Helper::displayPath(const fs::path& path) {
    const auto utf8 = path.u8string();
    return string(utf8.begin(), utf8.end());
}

fs::path Helper::getExecutableDir() {
    fs::path exe;
#if defined(_WIN32)
    std::wstring buffer(MAX_PATH, L'\0');
    while (true) {
        const DWORD size = static_cast<DWORD>(buffer.size());
        const DWORD len = GetModuleFileNameW(nullptr, buffer.data(), size);
        if (len == 0) {
            return {};
        }
        if (len < size) {
            buffer.resize(len);
            break;
        }
        // Truncated: retry with a larger buffer, up to the longest Windows path.
        if (buffer.size() >= 32768) {
            return {};
        }
        buffer.resize(buffer.size() * 2);
    }
    exe = fs::path(buffer);
#elif defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    string buffer(size, '\0');
    if (_NSGetExecutablePath(buffer.data(), &size) != 0) {
        return {};
    }
    buffer.resize(std::strlen(buffer.c_str()));
    exe = fs::path(buffer);
#elif defined(__linux__)
    std::error_code readError;
    exe = fs::read_symlink("/proc/self/exe", readError);
    if (readError) {
        return {};
    }
#else
    return {};
#endif
    // Follow symlinks such as /usr/local/bin/cnh -> /opt/cnh/bin/cnh, so the data
    // directory is found next to the real install.
    std::error_code ec;
    const fs::path resolved = fs::weakly_canonical(exe, ec);
    if (!ec) {
        exe = resolved;
    }
    return exe.parent_path();
}

vector<fs::path> Helper::installedDataDirs(const string& subdir) {
    vector<fs::path> dirs;
    const fs::path exeDir = getExecutableDir();
    if (!exeDir.empty() && exeDir.is_absolute()) {
        dirs.push_back((exeDir / dataDirFromBinDir() / subdir).lexically_normal());
    }
#ifdef CNH_DATADIR
    const fs::path compiledIn = fs::path(CNH_DATADIR) / subdir;
    if (compiledIn.is_absolute()) {
        dirs.push_back(compiledIn.lexically_normal());
    }
#endif
    return dirs;
}

Helper::ResourceDirLookup Helper::lookupResourceDir(const string& envName, const char* envValue,
                                                    const vector<fs::path>& candidates) {
    ResourceDirLookup lookup;
    if (envValue != nullptr && envValue[0] != '\0') {
        const fs::path fromEnv(envValue);
        if (isDirectory(fromEnv)) {
            lookup.found = fromEnv;
            return lookup;
        }
        lookup.tried.push_back(envName + "=" + envValue + " (not a directory)");
    } else {
        lookup.tried.push_back(envName + " (not set)");
    }

    for (const auto& candidate : candidates) {
        if (isDirectory(candidate)) {
            lookup.found = candidate;
            return lookup;
        }
        lookup.tried.push_back(displayPath(candidate));
    }
    return lookup;
}

string Helper::describeLookupFailure(const string& what, const string& envName,
                                     const ResourceDirLookup& lookup) {
    string message = "cannot find the " + what + " directory. Looked in:";
    for (const auto& location : lookup.tried) {
        message += "\n  " + location;
    }
    message += "\nSet " + envName + " to the " + what + " directory, or reinstall cnh.";
    return message;
}

string Helper::toLowerAscii(string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; });
    return text;
}

bool Helper::isAsciiAlnum(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

string Helper::fileNameError(const string& fileName) {
    if (fileName.empty()) {
        return "the file name is empty";
    }
    // The character check below would also reject separators; this gives a better message.
    if (fileName.find_first_of("/\\") != string::npos) {
        return "file names must not contain path separators; cnh creates files in the current directory";
    }
    // The allow-list. It also keeps out drive letters and NTFS streams ("C:x.py").
    const auto isAllowed = [](char c) { return isAsciiAlnum(c) || c == '_' || c == '-' || c == '+' || c == '.'; };
    if (!std::all_of(fileName.begin(), fileName.end(), isAllowed)) {
        return "file names may contain only the letters A-Z and a-z, digits, '_', '-', '.' and, in the extension, '+'";
    }

    const size_t lastDot = fileName.rfind('.');
    if (lastDot == string::npos || lastDot + 1 == fileName.size()) {
        return "a file extension is required, as in 'name.ext'";
    }
    if (std::count(fileName.begin(), fileName.end(), '.') > 2) {
        return "too many dots; a file name may have at most two, as in 'name.test.js'";
    }
    if (fileName.find('+') < lastDot) {
        return "'+' is only allowed in the extension, as in 'name.h++'";
    }
    if (fileName.find_first_of("_-", fileName.find('.')) != string::npos) {
        return "'_' and '-' are only allowed before the first dot";
    }
    return "";
}

bool Helper::validateFileName(const string& fileName) {
    return fileNameError(fileName).empty();
}

string Helper::bunchExtError(const string& ext) {
    if (!ext.starts_with('.')) {
        return "the extension option --ext must start with a dot. For instance: '.py'";
    }
    const auto isAllowed = [](char c) { return isAsciiAlnum(c) || c == '_' || c == '-' || c == '+'; };
    if (!std::all_of(ext.begin() + 1, ext.end(), isAllowed)) {
        return "the extension option --ext may contain only letters, digits, '_', '-' and '+' after the dot";
    }
    return "";
}

bool Helper::stdinIsTerminal() {
#if defined(_WIN32)
    // Not _isatty: it is also true for other character devices, such as NUL.
    DWORD mode = 0;
    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) != 0;
#else
    return isatty(STDIN_FILENO) != 0;
#endif
}

bool Helper::isYes(string answer, const string& dflt) {
    if (answer.empty())
        answer = dflt;
    answer = toLowerAscii(std::move(answer));
    return answer == "y" || answer == "yes";
}

std::optional<bool> Helper::questionReceptor(const string& dflt, istream& in) {
    string answer;
    if (!std::getline(in, answer)) {
        return std::nullopt;
    }
    return isYes(answer, dflt);
}

bool Helper::readNonEmpty(string& value, istream& in, ostream& out) {
    while (std::getline(in, value)) {
        if (!value.empty()) {
            return true;
        }
        out << "Input cannot be empty. Try again: ";
    }
    return false;
}

string Helper::getExtension(const string& fileName) {
    size_t dotPosition = fileName.rfind('.');
    if (dotPosition == string::npos) {
        return "";
    }
    return toLowerAscii(fileName.substr(dotPosition + 1));
}

string Helper::getNameOfFile(const string& fileName) {
    string name;
    size_t dotPosition = fileName.rfind('.');
    name = fileName.substr(0, dotPosition);
    return name;
}

void Helper::replaceClassName(string& className, const string& fileName) {
    const string CLASSNAMETMPL = "HelloWorld";
    size_t si_ze = CLASSNAMETMPL.length();
    string nameFile = getNameOfFile(fileName);
    size_t poss = className.find(CLASSNAMETMPL);
    if (poss != string::npos) {
        className.replace(poss, si_ze, nameFile);
    }
}

string Helper::getDataPath() {
    string path = resolveResourceDir("legacy data", "CNH_EXTDATA", "cnh").string();
    if (path.back() != '/' && path.back() != '\\') {
        path += "/";
    }
    return path;
}

fs::path Helper::getTemplatePath() {
    return resolveResourceDir("template", "CNH_TEMPLATES", "cnh_templates");
}

string Helper::buildCopyrightLine(int year, const string& holderOrLine) {
    // Sanitize: line breaks would split the comment header, so turn them into spaces
    string text = holderOrLine;
    std::replace(text.begin(), text.end(), '\r', ' ');
    std::replace(text.begin(), text.end(), '\n', ' ');

    // Trim surrounding whitespace
    const string whitespace = " \t";
    size_t first = text.find_first_not_of(whitespace);
    if (first == string::npos) {
        text = "";
    } else {
        size_t last = text.find_last_not_of(whitespace);
        text = text.substr(first, last - first + 1);
    }

    const string yearToken = "{year}";
    const string yearText = std::to_string(year);

    if (text.find(yearToken) != string::npos) {
        // Fully custom line: replace every {year} occurrence
        size_t pos = 0;
        while ((pos = text.find(yearToken, pos)) != string::npos) {
            text.replace(pos, yearToken.length(), yearText);
            pos += yearText.length();
        }
        return text;
    }

    // Holder only: avoid a doubled period for holders like "Acme Inc."
    string holder = text;
    if (!holder.empty() && holder.back() == '.') {
        holder.pop_back();
    }
    return "Copyright (C) " + yearText + " " + holder + ". All rights reserved.";
}

string Helper::getEnvCopyrightHolder() {
    const char* envValue = std::getenv("CNH_COPYRIGHT");
    if (envValue == nullptr) {
        return "";
    }
    string value(envValue);
    if (value.find_first_not_of(" \t\r\n") == string::npos) {
        return "";
    }
    return value;
}

bool Helper::RequireHeaderAssistance(const string& fileName, string& initCommentChar, string& finalCommentChar,
                                     istream& in, ostream& out) {
    out << "The program does not recognize the extension associated to the file: '" << fileName;
    out << "'. Do you want to add a header comment to this unknown file (Y/n): ";
    std::optional<bool> wantsHeader = questionReceptor("y", in);
    if (!wantsHeader) {
        out << '\n'; // input ended: no header
        return false;
    }
    if (!*wantsHeader) {
        return false;
    }

    out << "Enter the in-line comment syntax for this type of programming language: ";
    string opening;
    if (!readNonEmpty(opening, in, out)) {
        out << '\n';
        return false;
    }

    out << "\nHas the inline comment character entered previously a closing character? (Y/n): ";
    std::optional<bool> hasClosing = questionReceptor("y", in);
    if (!hasClosing) {
        out << '\n';
        return false;
    }
    string closing;
    if (*hasClosing) {
        out << "Enter the closing comment character: ";
        if (!readNonEmpty(closing, in, out)) {
            out << '\n';
            return false;
        }
    }

    initCommentChar = opening;
    finalCommentChar = closing;
    return true;
}
