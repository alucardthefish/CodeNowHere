// ****************************************************************************
// File: ManyFileBehavior.cpp
// Author: Sergio Ortiz Paz
// Created: Thu Feb 13 18:10:45 2020
// Description: Implement the abstract class for second command option
// ****************************************************************************

#include <cstdio>
#include "../headers/ManyFileBehavior.h"

using namespace std;

int ManyFileBehavior::CreateCode() {

    cout << "Creating files..." << endl;
    size_t numFiles = fileNames.size();
    int numFilesCreated = 0;
    bool anyFailed = false;
    for(auto const& mFileName : fileNames) {

        fileName = mFileName;

        if (!Helper::validateFileName(fileName)) {
            cerr << "cnh: " << fileName << ": not a valid file name. File name must be in this form 'filename.ext'" << endl;
            anyFailed = true;
            continue;
        }

        // Decision in case file already exist
        if (Helper::fileExist(fileName)){
            cout << "File " << fileName << " already exists in this directory. If you continue its content will be replaced" << endl;
            cout << "Do you want to continue (Y/n): ";
            // At EOF the default (yes) still applies here; CNH-21 makes EOF mean no.
            if (!Helper::questionReceptor("y").value_or(true)) {
                continue;   // declined: not created, but nothing failed
            }
            remove(fileName.c_str());
        }

        // Only a file that was really written is counted
        if (CreateOneFile()) {
            numFilesCreated++;
        } else {
            anyFailed = true;
        }
    }//end for
    cout << "Output: " << numFilesCreated << "/" << numFiles << " files were created" << endl;
    return anyFailed ? 1 : 0;
}


