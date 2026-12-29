// ****************************************************************************
// File: FileCreator.h
// Author: Sergio Ortiz Paz
// Created: Mon Dec 28 2026
// Description: The create-file flow shared by all the commands
// ****************************************************************************
#ifndef FILECREATOR_H
#define FILECREATOR_H

#include <optional>
#include <string>

#include "Prompter.h"
#include "cnh_structs.h"
#include "cnhengine.h"

namespace cnh {

// What every file of one run has in common.
struct RunOptions {
    std::string author;
    std::string description;
    // Holder or custom line for Helper::buildCopyrightLine; nullopt for no copyright line.
    std::optional<std::string> copyrightHolder;
};

// The author is -a, then the USER or USERNAME environment variable. The copyright holder,
// with --cr or --crs, is the --crs value, then CNH_COPYRIGHT, then the author.
RunOptions makeRunOptions(const arguments& args);

// One file to create.
struct Request {
    std::string fileName;
    // Reject a name that breaks the rules of Helper::fileNameError. Only for a name that
    // is known to be safe may this be off: the check keeps cnh in the current directory.
    bool checkName = true;
};

struct CreateResult {
    enum class Status {
        Created,
        Skipped, // the file exists and was not to be replaced
        InvalidName,
        Failed,
    };
    Status status = Status::Created;
    std::string error; // the reason, for InvalidName and Failed
};

// Creates files from the templates. The template directory is scanned once per object.
class FileCreator {
public:
    // `readHeader` reads the header line of a template; tests pass their own to count the reads.
    explicit FileCreator(RunOptions options, CnhEngine::HeaderReader readHeader = CnhEngine::ReadHeaderLine);

    // True when a template exists for the extension of `fileName`, which may be only ".ext".
    bool isKnownType(const std::string& fileName);

    // Creates one file, replacing any content. `prompter` is asked before an existing file
    // is replaced, and for the comment style when the type is unknown. Prints nothing and
    // reports every per-file error in the result: when rendering fails no file is created
    // or changed, and when writing fails the partial file is removed.
    CreateResult createFile(const Request& request, Prompter& prompter);

private:
    void loadTemplateData(const std::string& fileName, const std::optional<CommentStyle>& style);
    void renderAndWrite(const std::string& fileName, Prompter& prompter);

    RunOptions options_;
    CnhEngine engine_;
};

} // namespace cnh

#endif
