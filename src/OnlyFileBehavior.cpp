// ****************************************************************************
// File: OnlyFileBehavior.cpp
// Author: Sergio Ortiz Paz
// Created: Mon Feb  3 19:47:40 2020
// Description: Implement the abstract class for first commd option
// ****************************************************************************

#include "../headers/OnlyFileBehavior.h"
#include "../headers/FileCreator.h"
#include "../headers/RunReport.h"

int OnlyFileBehavior::CreateCode(const cnh::arguments& args, cnh::Prompter& prompter) {
    cnh::FileCreator creator(cnh::makeRunOptions(args));
    cnh::RunReport report;
    report.add(args.fileName, creator.createFile({args.fileName}, prompter));
    return report.exitCode();
}
