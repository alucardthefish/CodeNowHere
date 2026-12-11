// ****************************************************************************
// File: cnh_cli.h
// Author: Sergio Ortiz Paz
// Created: Tue Dec  8 2026
// Description: Command-line interface: usage text, version and the
//              conversion of parsed docopt values into cnh::arguments
// ****************************************************************************

#ifndef CNH_CLI_H
#define CNH_CLI_H

#include <map>
#include <stdexcept>
#include <string>

#include "cnh_structs.h"
#include <docopt/docopt.h>

namespace cnh {

    // Thrown when the command line is well formed but a value is not acceptable
    // (an empty --crs, a <numfiles> that is not a non-negative whole number).
    // main reports it and stops the run before anything is written.
    struct usage_error : std::invalid_argument {
        using std::invalid_argument::invalid_argument;
    };

    extern const char USAGE[];
    extern const char VERSION[];

    // Validates the values docopt parsed from the command line and builds the
    // arguments structure. Throws cnh::usage_error on an invalid value.
    arguments parseArguments(const std::map<std::string, docopt::value>& args);

} // cnh namespace

#endif
