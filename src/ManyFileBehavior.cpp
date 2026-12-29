// ****************************************************************************
// File: ManyFileBehavior.cpp
// Author: Sergio Ortiz Paz
// Created: Thu Feb 13 18:10:45 2020
// Description: Implement the abstract class for second command option
// ****************************************************************************

#include "../headers/ManyFileBehavior.h"
#include "../headers/FileCreator.h"
#include "../headers/RunReport.h"
#include <iostream>

int ManyFileBehavior::CreateCode(const cnh::arguments& args, cnh::Prompter& prompter) {
    std::cout << "Creating files...\n";
    cnh::FileCreator creator(cnh::makeRunOptions(args));
    cnh::RunReport report;
    for (const auto& fileName : args.fileNames) {
        report.add(fileName, creator.createFile({fileName}, prompter));
    }
    std::cout << "Output: " << report.created() << "/" << args.fileNames.size() << " files were created\n";
    return report.exitCode();
}
