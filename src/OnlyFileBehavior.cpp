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
        return 1;
    }

    if (!ConfirmOverwrite()) {
        return 0;   // declined: nothing failed
    }

    return CreateOneFile() ? 0 : 1;
}

