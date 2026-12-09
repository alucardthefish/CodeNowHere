// ****************************************************************************
// File: OnlyFileBehavior.cpp
// Author: Sergio Ortiz Paz
// Created: Mon Feb  3 19:47:40 2020
// Description: Implement the abstract class for first commd option
// ****************************************************************************

#include <cstdio>
#include "../headers/OnlyFileBehavior.h"

using namespace std;

int OnlyFileBehavior::CreateCode() {
    // file name validation
    if (!Helper::validateFileName(fileName)) {
        cerr << "cnh: " << fileName << ": not a valid file name. File name must be in this form 'filename.ext'" << endl;
        return 1;
    }

    // Decision in case file already exist
    if (Helper::fileExist(fileName)){
        cout << "File " << fileName << " already exists in this directory. If you continue its content will be replaced" << endl;
        cout << "Do you want to continue (Y/n): ";
        // At EOF the default (yes) still applies here; CNH-21 makes EOF mean no.
        if (!Helper::questionReceptor("y").value_or(true)) {
            return 0;   // declined: nothing failed
        }
        remove(fileName.c_str());
    }

    return CreateOneFile() ? 0 : 1;
}

