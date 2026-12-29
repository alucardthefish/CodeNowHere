// ****************************************************************************
// File: OnlyFileBehavior.h
// Author: Sergio Ortiz Paz
// Created: Mon Feb  3 19:41:39 2020
// Description: Behavior for the first command option
// ****************************************************************************
#ifndef ONLYFILEBEHAVIOR_H
#define ONLYFILEBEHAVIOR_H

#include "ICommandBehavior.h"

class OnlyFileBehavior : public ICommandBehavior {
public:
    int CreateCode(const cnh::arguments& args, cnh::Prompter& prompter) override;
};

#endif