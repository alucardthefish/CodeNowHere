// ****************************************************************************
// File: Prompter.h
// Author: Sergio Ortiz Paz
// Created: Mon Dec 28 2026
// Description: The questions cnh asks while it creates files, and who answers
// ****************************************************************************
#ifndef PROMPTER_H
#define PROMPTER_H

#include <iostream>
#include <memory>
#include <optional>
#include <string>

namespace cnh {

// The markers around each line of a comment header.
struct CommentStyle {
    std::string opening;
    std::string closing; // empty when the language needs none
};

// Answers the questions of FileCreator::createFile.
class Prompter {
public:
    virtual ~Prompter() = default;
    // May the existing file `fileName` be replaced?
    virtual bool confirmOverwrite(const std::string& fileName) = 0;
    // The comment style for `fileName`, whose type is unknown; nullopt for no header.
    virtual std::optional<CommentStyle> askCommentStyle(const std::string& fileName) = 0;
};

// Asks the user: questions go to `out`, answers are read from `in`. The end of the
// input means no to both questions, and so does an empty answer to confirmOverwrite.
class ConsolePrompter : public Prompter {
public:
    ConsolePrompter(std::istream& in, std::ostream& out);
    bool confirmOverwrite(const std::string& fileName) override;
    std::optional<CommentStyle> askCommentStyle(const std::string& fileName) override;

private:
    std::istream& in_;
    std::ostream& out_;
};

// Gives the same answers for every file, without asking.
class FixedPrompter : public Prompter {
public:
    explicit FixedPrompter(bool overwrite, std::optional<CommentStyle> style = std::nullopt);
    bool confirmOverwrite(const std::string& fileName) override;
    std::optional<CommentStyle> askCommentStyle(const std::string& fileName) override;

private:
    bool overwrite_;
    std::optional<CommentStyle> style_;
};

// --force: replaces existing files without asking and leaves the other question to `next`.
class ForcePrompter : public Prompter {
public:
    explicit ForcePrompter(std::unique_ptr<Prompter> next);
    bool confirmOverwrite(const std::string& fileName) override;
    std::optional<CommentStyle> askCommentStyle(const std::string& fileName) override;

private:
    std::unique_ptr<Prompter> next_;
};

// The prompter for --force and --no-prompt. With `noPrompt`, `in` is never read.
// Prompts go to stderr by default: stdout is only for the files created.
std::unique_ptr<Prompter> makePrompter(bool force, bool noPrompt,
                                       std::istream& in = std::cin, std::ostream& out = std::cerr);

} // namespace cnh

#endif
