// ****************************************************************************
// File: ManyFileBehavior.cpp
// Author: Sergio Ortiz Paz
// Created: Thu Feb 13 18:10:45 2020
// Description: Implement the abstract class for second command option
// ****************************************************************************

#include <cstdio>
#include <csignal>
#include <cstdlib>
#include "../headers/ManyFileBehavior.h"

using namespace std;

// Signal handler function - async-signal-safe
void signalHandlerMany(int signum) {
    // Only async-signal-safe functions allowed here
    // std::cout and exit() are NOT async-signal-safe
    std::_Exit(1);
}

ManyFileBehavior::ManyFileBehavior() {
    // Set up signal handler for segmentation faults
    // Note: This is still not ideal (constructors shouldn't set signal handlers)
    // Consider moving to main() for better thread-safety
    signal(SIGSEGV, signalHandlerMany);
}

int ManyFileBehavior::CreateCode() {

    cout << "Creating files..." << endl;
    size_t numFiles = fileNames.size();
    int numFilesCreated = 0;
    for(auto const& mFileName : fileNames) {

        fileName = mFileName;

        if (Helper::validateFileName(fileName)) {
            // Decision in case file already exist
            if (Helper::fileExist(fileName)){
                cout << "File " << fileName << " already exists in this directory. If you continue its content will be replaced" << endl;
                cout << "Do you want to continue (Y/n): ";
                // At EOF the default (yes) still applies here; CNH-21 makes EOF mean no.
                if (!Helper::questionReceptor("y").value_or(true)) {
                    continue;
                }
                remove(fileName.c_str());
            }

            bool isUnknownFile = !engine.IsFileExtensionTypeSupported(fileName);
            if (isUnknownFile && !Helper::RequireHeaderAssistance(fileName, comment, commentClosureOpt)) {
                // No header wanted (or no input left): write the file without comment markers.
                comment.clear();
                commentClosureOpt.clear();
            }

            try
            {
                WriteFile(isUnknownFile);
                cout << fileName << " created!" << endl;
            }
            catch(const std::exception& e)
            {
                cout << "An error occurred: " << e.what() << endl;
            }

            numFilesCreated++;
        } else {
            cout << fileName << " is not a valid file name. File name must be in this form 'filename.ext'" << endl;
        }
    }//end for
    cout << "Output: " << numFilesCreated << "/" << numFiles << " files were created" << endl;
    return 0;
}


