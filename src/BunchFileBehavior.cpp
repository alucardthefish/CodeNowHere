// ****************************************************************************
// File: BunchFileBehavior.cpp
// Author: Sergio Ortiz Paz
// Created: Sun Feb 23 18:49:37 2020
// Description: Implement the abstract class for third command option
// ****************************************************************************

#include "../headers/BunchFileBehavior.h"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>

using std::cerr;
using std::string;

int  BunchFileBehavior::CreateCode() {

    const string ext = Helper::toLowerAscii(bunchExt);

    if (!ext.starts_with('.'))
    {
        cerr << "cnh: the extension option --ext must start with a dot. For instance: '.py'\n";
        return 1;
    }
    if (!ValidateExt(ext))
    {
        cerr << "cnh: the extension option --ext may contain only letters, digits, '_', '-' and '+' after the dot\n";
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

        std::error_code ec;
        if (!std::filesystem::exists(fileName, ec)) { // File is created only if it doesn't already exist
            // The header question was asked once above, for the whole bunch
            if (!CreateOneFile(false)) {
                anyFailed = true;
            }
        } // ends if exists
    } // ends for

    return anyFailed ? 1 : 0;
}


// A dot, then only letters, digits, '_', '-' and '+': like Helper::fileNameError, this
// keeps path separators out of the names of the files created.
bool BunchFileBehavior::ValidateExt(const string& ext) {
    return ext.starts_with('.') && std::all_of(ext.begin() + 1, ext.end(), [](char c) {
        return Helper::isAsciiAlnum(c) || c == '_' || c == '-' || c == '+';
    });
}
