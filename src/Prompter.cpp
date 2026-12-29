// ****************************************************************************
// File: Prompter.cpp
// Author: Sergio Ortiz Paz
// Created: Mon Dec 28 2026
// Description: Implement the prompters
// ****************************************************************************

#include "../headers/Prompter.h"
#include "../headers/Helper.h"
#include <utility>

using std::optional;
using std::string;

namespace cnh {

ConsolePrompter::ConsolePrompter(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

bool ConsolePrompter::confirmOverwrite(const string& fileName) {
    out_ << "File " << fileName << " already exists in this directory. If you continue its content will be replaced\n";
    out_ << "Do you want to continue [y/N]: ";
    const optional<bool> answer = Helper::questionReceptor("n", in_);
    if (!answer) {
        out_ << '\n'; // input ended: no
    }
    return answer.value_or(false);
}

optional<CommentStyle> ConsolePrompter::askCommentStyle(const string& fileName) {
    CommentStyle style;
    if (!Helper::RequireHeaderAssistance(fileName, style.opening, style.closing, in_, out_)) {
        return std::nullopt;
    }
    return style;
}

FixedPrompter::FixedPrompter(bool overwrite, optional<CommentStyle> style)
    : overwrite_(overwrite), style_(std::move(style)) {}

bool FixedPrompter::confirmOverwrite(const string& /*fileName*/) {
    return overwrite_;
}

optional<CommentStyle> FixedPrompter::askCommentStyle(const string& /*fileName*/) {
    return style_;
}

ForcePrompter::ForcePrompter(std::unique_ptr<Prompter> next) : next_(std::move(next)) {}

bool ForcePrompter::confirmOverwrite(const string& /*fileName*/) {
    return true;
}

optional<CommentStyle> ForcePrompter::askCommentStyle(const string& fileName) {
    return next_->askCommentStyle(fileName);
}

std::unique_ptr<Prompter> makePrompter(bool force, bool noPrompt, std::istream& in, std::ostream& out) {
    std::unique_ptr<Prompter> prompter;
    if (noPrompt) {
        prompter = std::make_unique<FixedPrompter>(false);
    } else {
        prompter = std::make_unique<ConsolePrompter>(in, out);
    }
    if (force) {
        prompter = std::make_unique<ForcePrompter>(std::move(prompter));
    }
    return prompter;
}

} // namespace cnh
