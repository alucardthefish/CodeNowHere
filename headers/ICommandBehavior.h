// ****************************************************************************
// File: ICommandBehavior.h
// Author: Sergio Ortiz Paz
// Created: Mon Feb  3 18:20:46 2020
// Description: Abstract class for command behavior
// ****************************************************************************
#ifndef ICOMMANDBEHAVIOR_H
#define ICOMMANDBEHAVIOR_H

#include "Prompter.h"
#include "cnh_structs.h"

// One cnh command: decides which files to create and leaves the rest to cnh::FileCreator.
class ICommandBehavior {
public:
    virtual ~ICommandBehavior() = default;
    // Returns the process exit code: one of the cnh::EXIT_ constants.
    virtual int CreateCode(const cnh::arguments& args, cnh::Prompter& prompter) = 0;
};

#endif
