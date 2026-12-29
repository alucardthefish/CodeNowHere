// ****************************************************************************
// File: FileCreator.cpp
// Author: Sergio Ortiz Paz
// Created: Mon Dec 28 2026
// Description: Implement the create-file flow
// ****************************************************************************

#include "../headers/FileCreator.h"
#include "../headers/Helper.h"
#include <cerrno>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <utility>
#include <vector>

using std::optional;
using std::string;

namespace {

// ": <reason>" for the current errno, or "" when the library did not set it.
string describeErrno() {
    const int error = errno;
    return error != 0 ? ": " + std::generic_category().message(error) : "";
}

// The user name from the environment, for a run without -a.
string defaultAuthor() {
    const char* user = std::getenv("USER");
    if (user == nullptr) {
        user = std::getenv("USERNAME");
    }
    return user != nullptr && user[0] != '\0' ? user : "Unknown User";
}

// Replaces the content of `fileName`. Throws runtime_error if it cannot be written.
void writeLines(const string& fileName, const std::vector<string>& lines) {
    errno = 0;
    std::ofstream file(fileName, std::ios::out | std::ios::trunc);
    if (!file) {
        throw std::runtime_error("cannot open for writing" + describeErrno());
    }
    // RenderFile drops trailing blank lines, so the file ends with exactly one newline.
    // '\n' instead of a flush per line; a write error, whenever the buffer is written
    // out, sets failbit or badbit and is caught by the check after close.
    for (const auto& line : lines) {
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

} // namespace

namespace cnh {

RunOptions makeRunOptions(const arguments& args) {
    RunOptions options;
    options.author = !args.author.empty() ? args.author : defaultAuthor();
    options.description = args.description;
    if (!args.copyRightHolder.empty()) {
        options.copyrightHolder = args.copyRightHolder;
    } else if (args.copyRight) {
        const string envHolder = Helper::getEnvCopyrightHolder();
        options.copyrightHolder = !envHolder.empty() ? envHolder : options.author;
    }
    return options;
}

FileCreator::FileCreator(RunOptions options, CnhEngine::HeaderReader readHeader)
    : options_(std::move(options)), engine_(std::move(readHeader)) {}

bool FileCreator::isKnownType(const string& fileName) {
    return engine_.IsFileExtensionTypeSupported(fileName);
}

CreateResult FileCreator::createFile(const Request& request, Prompter& prompter) {
    using Status = CreateResult::Status;
    const string& fileName = request.fileName;

    if (request.checkName) {
        const string nameError = Helper::fileNameError(fileName);
        if (!nameError.empty()) {
            return {Status::InvalidName, "not a valid file name: " + nameError};
        }
    }

    std::error_code ec;
    if (std::filesystem::exists(fileName, ec) && !prompter.confirmOverwrite(fileName)) {
        return {Status::Skipped, ""};
    }

    try {
        renderAndWrite(fileName, prompter);
    } catch (const std::exception& e) {
        return {Status::Failed, e.what()};
    }
    return {Status::Created, ""};
}

void FileCreator::renderAndWrite(const string& fileName, Prompter& prompter) {
    auto templateFile = engine_.FindTemplate(fileName);
    optional<CommentStyle> style; // known types have their markers in the template
    if (!templateFile) {
        style = prompter.askCommentStyle(fileName);
        templateFile = engine_.FindTemplate("filename.unknown_ext_type");
    }
    if (!templateFile) {
        throw std::runtime_error("No templates found for file: " + fileName);
    }

    // Render before touching the file: a template error must not leave an empty file behind
    loadTemplateData(fileName, style);
    writeLines(fileName, engine_.RenderFile(templateFile->string()));
}

// Replaces all the engine data, so that nothing set for a previous file is left:
// templates test optional values with exists().
void FileCreator::loadTemplateData(const string& fileName, const optional<CommentStyle>& style) {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    std::ostringstream date;
    date << std::put_time(local, "%a %b %d %H:%M:%S %Y");

    engine_.ClearData();
    engine_.LoadDataValue("cnh_date", date.str());
    engine_.LoadDataValue("cnh_file", fileName);
    engine_.LoadDataValue("cnh_name", options_.author);
    engine_.LoadDataValue("cnh_description", options_.description);
    if (options_.copyrightHolder) {
        engine_.LoadDataValue("cnh_has_copyright",
                              Helper::buildCopyrightLine(1900 + local->tm_year, *options_.copyrightHolder));
    }
    if (style) {
        engine_.LoadDataValue("cnh_comment", style->opening);
        if (!style->closing.empty()) {
            engine_.LoadDataValue("cnh_comment_closure", style->closing);
        }
    }
}

} // namespace cnh
