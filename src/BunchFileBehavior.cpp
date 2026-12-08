// ****************************************************************************
// File: BunchFileBehavior.cpp
// Author: Sergio Ortiz Paz
// Created: Sun Feb 23 18:49:37 2020
// Description: Implement the abstract class for third command option
// ****************************************************************************

#include "../headers/BunchFileBehavior.h"
#include <csignal>
#include <iostream>
#include <cstdlib>

using namespace std;

// Signal handler function - async-signal-safe
void signalHandlerBunch(int signum) {
    // Only async-signal-safe functions allowed here
    // std::cout and exit() are NOT async-signal-safe
    std::_Exit(1);
}

BunchFileBehavior::BunchFileBehavior() {
    // Set up signal handler for segmentation faults
    // Note: This is still not ideal (constructors shouldn't set signal handlers)
    // Consider moving to main() for better thread-safety
    signal(SIGSEGV, signalHandlerBunch);
}

int  BunchFileBehavior::CreateCode() {

    string ext = bunchExt;
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (!ValidateExt(ext))
    {
        cout << "The extension option --ext must start with a dot. For instance: '.py'" << endl;
        return 0;
    }

    bool isUnknownFile = !engine.IsFileExtensionTypeSupported(ext);
    if (isUnknownFile && !Helper::RequireHeaderAssistance(fileName, comment, commentClosureOpt)) {
        // No header wanted (or no input left): write the files without comment markers.
        comment.clear();
        commentClosureOpt.clear();
    }

    for (int i = 0; i < numOfFiles; i++)
    {
        string mFileName = "File";
        mFileName += to_string(i+1);
        mFileName += ext;

        fileName = mFileName;

        if (!Helper::fileExist(fileName)) { // File is created only if it doesn't already exist

            try
            {
                WriteFile(isUnknownFile);
                cout << fileName << " created!" << endl;
            }
            catch(const std::exception& e)
            {
                cout << "An error occurred: " << e.what() << endl;
            }
        } // ends fileExists
    } // ends for

    return 0;
}


bool BunchFileBehavior::ValidateExt(string ext) {
    bool result = false;
	try {
		regex re("^\\.([A-Za-z0-9_-]*)$");
		smatch match;
		result = regex_search(ext, match, re) && (match.size() > 1);
	} catch (regex_error& e) {
		cout << "Error:" << e.what() << endl;
	}
	return result;
}
