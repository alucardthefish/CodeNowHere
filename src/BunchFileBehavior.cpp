// ****************************************************************************
// File: BunchFileBehavior.cpp
// Author: Sergio Ortiz Paz
// Created: Sun Feb 23 18:49:37 2020
// Description: Implement the abstract class for third command option
// ****************************************************************************

#include "../headers/BunchFileBehavior.h"
#include <algorithm>
#include <cctype>
#include <iostream>

using namespace std;

int  BunchFileBehavior::CreateCode() {

    string ext = bunchExt;
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (!ValidateExt(ext))
    {
        cerr << "cnh: the extension option --ext must start with a dot. For instance: '.py'" << endl;
        return 1;
    }

    bool isUnknownFile = !engine.IsFileExtensionTypeSupported(ext);
    if (isUnknownFile && !Helper::RequireHeaderAssistance(fileName, comment, commentClosureOpt)) {
        // No header wanted (or no input left): write the files without comment markers.
        comment.clear();
        commentClosureOpt.clear();
    }

    bool anyFailed = false;
    for (int i = 0; i < numOfFiles; i++)
    {
        string mFileName = "File";
        mFileName += to_string(i+1);
        mFileName += ext;

        fileName = mFileName;

        if (!Helper::fileExist(fileName)) { // File is created only if it doesn't already exist
            // The header question was asked once above, for the whole bunch
            if (!CreateOneFile(false)) {
                anyFailed = true;
            }
        } // ends fileExists
    } // ends for

    return anyFailed ? 1 : 0;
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
