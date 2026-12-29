//******************************************************************************************
// File: CodeNowHere.cpp
// Author: Sergio Ortiz Paz
// Created: Mon Dec 23 22:18:25 2019
// Description: Implementation for controlling the console options behaviors
//******************************************************************************************

#include "../headers/CodeNowHere.h"

#include <stdexcept>

CodeNowHere::CodeNowHere(const cnh::arguments& argStruct) : data(argStruct) {
    Controller();
}

CodeNowHere::~CodeNowHere() {
    // std::unique_ptr automatically deletes iCB when out of scope
}

void CodeNowHere::Controller() {
    if (data.optThis) {
        iCB = std::make_unique<OnlyFileBehavior>();
    } else if (data.optThese) {
        iCB = std::make_unique<ManyFileBehavior>();
    } else if (data.optBunch) {
        iCB = std::make_unique<BunchFileBehavior>();
    }
}

int CodeNowHere::Execute() {
    if (!iCB) {
        throw std::logic_error("no command selected: expected this, these or bunchof.");
    }
    const auto prompter = cnh::makePrompter(data.force, data.noPrompt);
    return iCB->CreateCode(data, *prompter);
}
