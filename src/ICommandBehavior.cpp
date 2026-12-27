// ****************************************************************************
// File: ICommandBehavior.cpp
// Author: Sergio Ortiz Paz
// Created: Mon Feb  3 18:25:35 2020
// Description: Implement abstract class that represents a command behavior
// ****************************************************************************

#include "../headers/ICommandBehavior.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <limits>
#include <cerrno>
#include <filesystem>
#include <optional>
#include <system_error>

using std::cerr;
using std::cout;
using std::fstream;
using std::ifstream;
using std::ios;
using std::string;
using std::stringstream;

namespace {

// ": <reason>" for the current errno, or "" when the library did not set it.
string describeErrno() {
    const int error = errno;
    return error != 0 ? ": " + std::generic_category().message(error) : "";
}

} // namespace

fstream ICommandBehavior::startUsingFile() {
    fstream file(fileName, ios::in | ios::out | ios::app);
    return file;
}

void ICommandBehavior::CreateProlog() {
    fstream file = startUsingFile();
    if (!file.is_open()) {
        cerr << "cnh: " << fileName << ": cannot open the file\n";
    } else {
        string lang = getLang(fileName);
        if (lang == "html") {
            file << "<!DOCTYPE html>\n";
        } else if (lang == "xml") {
            file << "<?xml version='1.0' encoding='UTF-8'?>\n";
        } else if (lang == "php") {
            file << "<?php\n";
        }
    }
    file.close();
}

void ICommandBehavior::CreateCommentHeader(int headerLength = 110) {
    fstream file = startUsingFile();
    if (!file.is_open()) {
        cerr << "cnh: " << fileName << ": cannot open the file\n";
    } else {
        RegisterDateOfCreation();
        file << comment << " " << nTimesThisString("*", headerLength) << " " << commentClosureOpt << '\n';
        file << comment << includeHeaderAttribute("File:", fileName, headerLength) << " " << commentClosureOpt << '\n';
        file << comment << includeHeaderAttribute("Author:", author, headerLength) << " " << commentClosureOpt << '\n';
        file << comment << includeHeaderAttribute("Created:", dateOfCreation, headerLength) << " " << commentClosureOpt << '\n';
        if (hasCopyRight) {
            string text = std::to_string(year);
            text += " " + author + ". All rights reserved. ";
            file << comment << includeHeaderAttribute("Copyright (c)", text, headerLength) << " " << commentClosureOpt << '\n';
        }
        file << comment << includeHeaderAttribute("Description:", description, headerLength) << " " << commentClosureOpt << '\n';
        file << comment << " " << nTimesThisString("*", headerLength) << " " << commentClosureOpt << '\n';
    }
    file.close();
}

void ICommandBehavior::CreateMainTemplate() {
    fstream file = startUsingFile();
    if (!file.is_open()) {
        cerr << "cnh: " << fileName << ": cannot open the file\n";
    } else {
        ifstream templateFile;
        string lang = getLang(fileName);
        string fileOfFunction = Helper::getDataPath();
        fileOfFunction += lang;
        fileOfFunction += ".tpl";

        try {
            templateFile.open(fileOfFunction);

            file << "\n\n";

            while (templateFile) {

                string line = "";
                std::getline(templateFile, line);
                Helper::replaceClassName(line, fileName);

                if (line.empty()) {
                    file << '\n';
                } else {
                    file << line << '\n';
                }

                if (!templateFile) {
                    break;
                }
            }
        } catch (const ifstream::failure& e) {
            cerr << "cnh: there was a problem with the extension provider: " << e.what() << '\n';
        }
        // RAII: Let ifstream destructor handle file closing automatically
        // templateFile.close() is not needed; scoping handles cleanup
    }
    file.close();
}

void ICommandBehavior::WriteCodeNow() {
    CreateProlog();
    bool fileAllowsComments = comment != "{}";
    if (fileAllowsComments) {
        CreateCommentHeader();
    }
    CreateMainTemplate();
}

void ICommandBehavior::WriteFile(bool unknownFile) {
    RegisterDateOfCreation();
    loadArgsToCNHEngine();
    auto templates = engine.FindTemplates(fileName);
    if (unknownFile) {
        templates = engine.FindTemplates("filename.unknown_ext_type");
    }

    // CRITICAL FIX: Add bounds check to prevent segmentation fault
    if (templates.empty()) {
        throw std::runtime_error("No templates found for file: " + fileName);
    }

    // Render before touching the file: a template error must not leave an empty file behind
    auto result = engine.RenderFile(std::get<0>(templates[0]).string());

    errno = 0;
    std::ofstream file(fileName, ios::out | ios::trunc);
    if (!file) {
        throw std::runtime_error("cannot open for writing" + describeErrno());
    }
    // RenderFile drops trailing blank lines, so the file ends with exactly one newline.
    // '\n' instead of a flush per line; a write error, whenever the buffer is written
    // out, sets failbit or badbit and is caught by the check after close.
    for (const auto& line : result) {
        file << line << '\n';
    }
    file.close();
    if (file.fail()) {
        const string reason = describeErrno();
        std::error_code ignored;
        std::filesystem::remove(fileName, ignored); // do not leave a partial file behind
        throw std::runtime_error("write failed" + reason);
    }
}

bool ICommandBehavior::ConfirmOverwrite() {
    std::error_code ec;
    if (!std::filesystem::exists(fileName, ec)) {
        return true;
    }
    if (force) {
        return true;
    }
    if (!noPrompt) {
        // Prompts go to stderr: stdout is only for the files created
        cerr << "File " << fileName << " already exists in this directory. If you continue its content will be replaced\n";
        cerr << "Do you want to continue [y/N]: ";
        const std::optional<bool> answer = Helper::questionReceptor("n");
        if (!answer) {
            cerr << '\n'; // input ended: no
        }
        if (answer.value_or(false)) {
            return true;
        }
    }
    ReportSkipped();
    return false;
}

void ICommandBehavior::ReportSkipped() const {
    cerr << "cnh: skipped " << fileName << " (exists)\n";
}

void ICommandBehavior::AskCommentMarkers() {
    if (noPrompt || !Helper::RequireHeaderAssistance(fileName, comment, commentClosureOpt)) {
        // No header wanted (or nobody to ask): the file is written without comment markers.
        comment.clear();
        commentClosureOpt.clear();
    }
}

bool ICommandBehavior::CreateOneFile(bool askHeader) {
    try {
        bool isUnknownFile = !engine.IsFileExtensionTypeSupported(fileName);
        if (isUnknownFile && askHeader) {
            AskCommentMarkers();
        }
        WriteFile(isUnknownFile);
    } catch (const std::exception& e) {
        cerr << "cnh: " << fileName << ": " << e.what() << '\n';
        return false;
    }
    cout << fileName << " created!\n";
    return true;
}

void ICommandBehavior::loadArgsToCNHEngine() {
    RegisterDateOfCreation();
    engine.ClearData();
    // engine.LoadDataFile("data.json");  // TODO check if we can add config in json to play with the engine
    engine.LoadDataValue("cnh_date", dateOfCreation);
    engine.LoadDataValue("cnh_file", fileName);
    engine.LoadDataValue("cnh_name", author);
    engine.LoadDataValue("cnh_description", description);
    if (hasCopyRight) {
        string holder = copyRightHolder.empty() ? author : copyRightHolder;
        engine.LoadDataValue("cnh_has_copyright", Helper::buildCopyrightLine(year, holder));
    }
    if (!comment.empty()) {
        engine.LoadDataValue("cnh_comment", comment);
        if (!commentClosureOpt.empty()) {
            engine.LoadDataValue("cnh_comment_closure", commentClosureOpt);
        }
    }
}

void ICommandBehavior::RegisterDateOfCreation() {
    std::time_t now = std::time(nullptr);
    std::tm* ltm = std::localtime(&now);

    // Safe date formatting using std::put_time
    std::ostringstream oss;
    oss << std::put_time(ltm, "%a %b %d %H:%M:%S %Y");
    dateOfCreation = oss.str();

    // Extract year for copyright
    year = 1900 + ltm->tm_year;
}

string ICommandBehavior::getLang(const string& filePath) {
    // Getting the extension of the file
    string ext = "." + Helper::getExtension(filePath);
    ifstream file;
    string fileOfLanguages = Helper::getDataPath() + "lang.dat";
    string language = "";

    try {
        file.open(fileOfLanguages);

        while (file) {
            string extRead;
            string commentRead;
            bool found = false;

            string extensions;
            std::getline(file, extensions, ':');
            stringstream extStreams(extensions);

            file >> commentRead;
            file.get();

            while (std::getline(extStreams, extRead, ' ')) {
                if (extRead == ext) {
                    found = true;
                    language = commentRead;
                    break;
                }
            }

            if (!file || found) {
                break;
            }
        }
    } catch (const ifstream::failure& e) {
        cerr << "cnh: there was a problem with the extension provider: " << e.what() << '\n';
    }

    file.close();
    return language;
}

void ICommandBehavior::blowCommentByExtensions(const string& ext) {

    // Parsing the extensions with their corresponding in-line comment syntax
    ifstream file;

    string fileOfCommentsByExtension = Helper::getDataPath() + "InlineComments.txt";

    try {
        file.open(fileOfCommentsByExtension);
        bool extWasFound = false;
        while (file && !extWasFound) {
            string extRead;
            string commentRead;
            string commentOptRead;

            string extensions;
            std::getline(file, extensions, ':');
            stringstream extStreams(extensions);

            file >> commentRead >> commentOptRead;
            file.get();

            while (std::getline(extStreams, extRead, ' ')) {

                if (ext == extRead) {
                    comment = commentRead;
                    commentClosureOpt = commentOptRead;
                    if (commentOptRead == "{}") {
                        commentClosureOpt = "";
                    }
                    extWasFound = true;
                    break;
                }
            }

            if (!file) {
                break;
            }
        }
    } catch (const ifstream::failure& e) {
        cerr << "cnh: there was a problem with the extension provider: " << e.what() << '\n';
    }

    file.close();
}

void ICommandBehavior::feed(const cnh::arguments& args) {
    fileName = args.fileName;
    char const* user = std::getenv("USER");
    char const* username = std::getenv("USERNAME");
    // Modernized: Use nullptr instead of NULL (C++11 standard)
    string myUser = user != nullptr ? string(user) : username != nullptr ? string(username)
                                                                         : string();
    myUser = !myUser.empty() ? myUser : "Unknown User";
    author = !args.author.empty() ? args.author : myUser;
    description = args.description;
    hasCopyRight = args.copyRight || !args.copyRightHolder.empty();
    // Holder precedence: --crs value, then CNH_COPYRIGHT env var, then the author
    if (!args.copyRightHolder.empty()) {
        copyRightHolder = args.copyRightHolder;
    } else {
        string envHolder = Helper::getEnvCopyrightHolder();
        copyRightHolder = !envHolder.empty() ? envHolder : author;
    }
    fileNames = args.fileNames;
    bunchExt = args.bunchExt;
    numOfFiles = args.numFiles;
    force = args.force;
    noPrompt = args.noPrompt;
}

std::string ICommandBehavior::nTimesThisString(const std::string& text, int times) {
    // Ensure times is non-negative to prevent undefined behavior
    if (times < 0) {
        return "";
    }
    std::string tmp;
    for (int i = 0; i < times; ++i) {
        tmp += text;
    }
    return tmp;
}

std::string ICommandBehavior::includeHeaderAttribute(const std::string& title, const std::string& text, int size) {
    // Validate size parameter
    if (size <= 0) {
        return title;
    }

    // word variable to store word
    std::string word;

    // making a string stream
    std::stringstream iss(text);

    std::string chain = " " + title + " ";
    std::string space = " ";
    size_t tmpSize = title.size() + 2;
    // int tmpSize = chain.size();
    size_t newLineTmpSize = static_cast<size_t>(size) + comment.size();

    // Read and process each word.
    while (iss >> word) {
        tmpSize += (getStringLength(word) + 1);
        if (tmpSize <= static_cast<size_t>(size)) {
            chain += word + space;
        } else {
            size_t lineLength = tmpSize - getStringLength(word) - 1;
            size_t numSpaces = (lineLength < static_cast<size_t>(size)) ? (static_cast<size_t>(size) - lineLength) : 0;

            chain += nTimesThisString(space, static_cast<int>(numSpaces));
            chain += "  " + commentClosureOpt + "\n";
            std::string newLine = comment + nTimesThisString(space, static_cast<int>(title.size() + 1)) + word + " ";
            tmpSize = newLine.size();
            chain += newLine;
            size = static_cast<int>(newLineTmpSize);
        }
    }
    // Safe cast with bounds checking
    int spacing = (tmpSize < static_cast<size_t>(size)) ? (size - static_cast<int>(tmpSize) + 1) : 1;
    chain += nTimesThisString(space, spacing);
    return chain;
}

bool ICommandBehavior::isSpecialChar(char letter) {
    // Compare as unsigned so bytes above 127 count as special whether char is
    // signed or unsigned.
    unsigned char byte = static_cast<unsigned char>(letter);
    return byte < 27 || byte > 127;
}

size_t ICommandBehavior::getStringLength(const std::string& word) {
    const auto specialChars = std::count_if(word.begin(), word.end(),
                                            [this](char letter) { return isSpecialChar(letter); });
    return word.length() - (static_cast<size_t>(specialChars) / 2);
}
