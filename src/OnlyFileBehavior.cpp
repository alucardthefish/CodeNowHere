// ****************************************************************************
// File: OnlyFileBehavior.cpp
// Author: Sergio Ortiz Paz
// Created: Mon Feb  3 19:47:40 2020
// Description: Implement the abstract class for first commd option
// ****************************************************************************

#include "../headers/OnlyFileBehavior.h"
#include <iostream>
#include <string>

using std::cerr;

int OnlyFileBehavior::CreateCode() {
    // file name validation
    const std::string nameError = Helper::fileNameError(fileName);
    if (!nameError.empty()) {
        cerr << "cnh: " << fileName << ": not a valid file name: " << nameError << '\n';
        return cnh::EXIT_USAGE;
    }

    if (!ConfirmOverwrite()) {
        return cnh::EXIT_OK;   // skipped: nothing failed
    }

    return CreateOneFile() ? cnh::EXIT_OK : cnh::EXIT_FAILED;
}

