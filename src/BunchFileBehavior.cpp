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
#include <regex>
#include <string>

using std::cerr;
using std::cout;
using std::string;

int  BunchFileBehavior::CreateCode() {

    string ext = bunchExt;
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (!ValidateExt(ext))
    {
        cerr << "cnh: the extension option --ext must start with a dot. For instance: '.py'\n";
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
        mFileName += std::to_string(i+1);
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


bool BunchFileBehavior::ValidateExt(const string& ext) {
    bool result = false;
	try {
		std::regex re("^\\.([A-Za-z0-9_-]*)$");
		std::smatch match;
		result = std::regex_search(ext, match, re) && (match.size() > 1);
	} catch (const std::regex_error& e) {
		cout << "Error:" << e.what() << '\n';
	}
	return result;
}
