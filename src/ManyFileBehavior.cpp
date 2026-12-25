// ****************************************************************************
// File: ManyFileBehavior.cpp
// Author: Sergio Ortiz Paz
// Created: Thu Feb 13 18:10:45 2020
// Description: Implement the abstract class for second command option
// ****************************************************************************

#include "../headers/ManyFileBehavior.h"
#include <iostream>
#include <string>

using std::cerr;
using std::cout;

int ManyFileBehavior::CreateCode() {

    cout << "Creating files...\n";
    size_t numFiles = fileNames.size();
    int numFilesCreated = 0;
    bool anyFailed = false;
    bool anyInvalidName = false;
    for(auto const& mFileName : fileNames) {

        fileName = mFileName;
        // The comment markers are asked for per file: forget those of the previous one
        comment.clear();
        commentClosureOpt.clear();

        const std::string nameError = Helper::fileNameError(fileName);
        if (!nameError.empty()) {
            cerr << "cnh: " << fileName << ": not a valid file name: " << nameError << '\n';
            anyInvalidName = true;
            continue;
        }

        if (!ConfirmOverwrite()) {
            continue;   // skipped: not created, but nothing failed
        }

        // Only a file that was really written is counted
        if (CreateOneFile()) {
            numFilesCreated++;
        } else {
            anyFailed = true;
        }
    }//end for
    cout << "Output: " << numFilesCreated << "/" << numFiles << " files were created\n";
    if (anyInvalidName) {
        return cnh::EXIT_USAGE;     // even if another file failed: the command line has to be fixed
    }
    return anyFailed ? cnh::EXIT_FAILED : cnh::EXIT_OK;
}


