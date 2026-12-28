// ****************************************************************************
// File: RunReport.h
// Author: Sergio Ortiz Paz
// Created: Mon Dec 28 2026
// Description: Prints the result of each file and sums up a run
// ****************************************************************************
#ifndef RUNREPORT_H
#define RUNREPORT_H

#include <string>

#include "FileCreator.h"

namespace cnh {

class RunReport {
public:
    // Prints the result for `fileName`: a created file on stdout, anything else on stderr.
    void add(const std::string& fileName, const CreateResult& result);
    int created() const { return created_; }
    // EXIT_USAGE if any name was invalid, even if another file failed, as the command line
    // has to be fixed; otherwise EXIT_FAILED if any file failed. A skipped file is no error.
    int exitCode() const;

private:
    int created_ = 0;
    bool anyFailed_ = false;
    bool anyInvalidName_ = false;
};

} // namespace cnh

#endif
