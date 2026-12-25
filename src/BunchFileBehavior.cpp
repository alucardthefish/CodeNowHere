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
        return cnh::EXIT_USAGE;
    }
    if (!ValidateExt(ext))
    {
        cerr << "cnh: the extension option --ext may contain only letters, digits, '_', '-' and '+' after the dot\n";
        return cnh::EXIT_USAGE;
    }

    bool isUnknownFile = !engine.IsFileExtensionTypeSupported(ext);
    if (isUnknownFile) {
        AskCommentMarkers();
    }

    bool anyFailed = false;
    for (int i = 0; i < numOfFiles; i++)
    {
        string mFileName = "File";
        mFileName += std::to_string(i+1);
        mFileName += ext;

        fileName = mFileName;

        std::error_code ec;
        if (!force && std::filesystem::exists(fileName, ec)) {
            ReportSkipped();    // an existing file is never asked about here
            continue;
        }
        // The header question was asked once above, for the whole bunch
        if (!CreateOneFile(false)) {
            anyFailed = true;
        }
    } // ends for

    return anyFailed ? cnh::EXIT_FAILED : cnh::EXIT_OK;
}


// A dot, then only letters, digits, '_', '-' and '+': like Helper::fileNameError, this
// keeps path separators out of the names of the files created.
bool BunchFileBehavior::ValidateExt(const string& ext) {
    return ext.starts_with('.') && std::all_of(ext.begin() + 1, ext.end(), [](char c) {
        return Helper::isAsciiAlnum(c) || c == '_' || c == '-' || c == '+';
    });
}
