// ****************************************************************************
// File: RunReport.cpp
// Author: Sergio Ortiz Paz
// Created: Mon Dec 28 2026
// Description: Implement the report of a run
// ****************************************************************************

#include "../headers/RunReport.h"
#include <iostream>

namespace cnh {

void RunReport::add(const std::string& fileName, const CreateResult& result) {
    switch (result.status) {
    case CreateResult::Status::Created:
        std::cout << fileName << " created!\n";
        ++created_;
        return;
    case CreateResult::Status::Skipped:
        std::cerr << "cnh: skipped " << fileName << " (exists)\n";
        return;
    case CreateResult::Status::InvalidName:
        anyInvalidName_ = true;
        break;
    case CreateResult::Status::Failed:
        anyFailed_ = true;
        break;
    }
    std::cerr << "cnh: " << fileName << ": " << result.error << '\n';
}

int RunReport::exitCode() const {
    if (anyInvalidName_) {
        return EXIT_USAGE;
    }
    return anyFailed_ ? EXIT_FAILED : EXIT_OK;
}

} // namespace cnh
