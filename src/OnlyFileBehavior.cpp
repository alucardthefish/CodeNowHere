// ****************************************************************************
// File: OnlyFileBehavior.cpp
// Author: Sergio Ortiz Paz
// Created: Mon Feb  3 19:47:40 2020
// Description: Implement the abstract class for first commd option
// ****************************************************************************

#include "../headers/OnlyFileBehavior.h"
#include <iostream>

using std::cerr;

int OnlyFileBehavior::CreateCode() {
    // file name validation
    if (!Helper::validateFileName(fileName)) {
        cerr << "cnh: " << fileName << ": not a valid file name. File name must be in this form 'filename.ext'\n";
        return 1;
    }

    if (!ConfirmOverwrite()) {
        return 0;   // declined: nothing failed
    }

    return CreateOneFile() ? 0 : 1;
}

