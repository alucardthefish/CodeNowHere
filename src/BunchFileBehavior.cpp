// ****************************************************************************
// File: BunchFileBehavior.cpp
// Author: Sergio Ortiz Paz
// Created: Sun Feb 23 18:49:37 2020
// Description: Implement the abstract class for third command option
// ****************************************************************************

#include "../headers/BunchFileBehavior.h"
#include "../headers/FileCreator.h"
#include "../headers/Helper.h"
#include "../headers/RunReport.h"
#include <iostream>

int BunchFileBehavior::CreateCode(const cnh::arguments& args, cnh::Prompter& prompter) {
    const std::string ext = Helper::toLowerAscii(args.bunchExt);
    const std::string extError = Helper::bunchExtError(ext);
    if (!extError.empty()) {
        std::cerr << "cnh: " << extError << '\n';
        return cnh::EXIT_USAGE;
    }

    cnh::FileCreator creator(cnh::makeRunOptions(args));
    // The header question is asked once, for the whole bunch, and an existing file is never asked about.
    cnh::FixedPrompter answers(args.force, creator.isKnownType(ext) ? std::nullopt : prompter.askCommentStyle(""));
    cnh::RunReport report;
    for (int i = 1; i <= args.numFiles; ++i) {
        const std::string fileName = "File" + std::to_string(i) + ext;
        // bunchExtError, which allows more than the check of file names, has checked the extension
        report.add(fileName, creator.createFile({fileName, false}, answers));
    }
    return report.exitCode();
}
