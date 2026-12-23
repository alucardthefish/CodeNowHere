// ****************************************************************************
// File: cnh_cli.cpp
// Author: Sergio Ortiz Paz
// Created: Tue Dec  8 2026
// Description: Implement the command-line interface helpers
// ****************************************************************************

#include "../headers/cnh_cli.h"

#include <charconv>
#include <system_error>
#include <vector>

namespace cnh {

    const char USAGE[] =
R"(Code Now Here (CNH).

    Usage:
      cnh this <filename> [-a <author>] [-d <desc>] [--cr | --crs=<holder>]
      cnh these <filenames>... [-a <author>] [--cr | --crs=<holder>]
      cnh bunchof <numfiles> [--ext=<fileext>] [-a <author>] [--cr | --crs=<holder>]
      cnh (-h | --help)
      cnh --version


    Options:
      -h --help                       Show this screen.
      --version                       Show version.
      -a <author>, --author <author>  Set the file author.
      -d <desc>, --desc <desc>        Set the file description.
      --cr                            Add copyright line (holder: $CNH_COPYRIGHT or author).
      --crs=<holder>                  Add copyright line for <holder> ({year} = custom line).
      --ext=<fileext>                 File extension [default: .cpp]
)";

    // CNH_VERSION is defined by the build, from project() in CMakeLists.txt.
    const char VERSION[] = "CodeNowHere " CNH_VERSION;

    namespace {

        // docopt fills in every key of the usage text, but look keys up without
        // inserting so a caller passing a partial map gets empty values, not a crash.
        const docopt::value& valueOf(const std::map<std::string, docopt::value>& args, const std::string& key) {
            static const docopt::value empty;
            auto it = args.find(key);
            return it != args.end() ? it->second : empty;
        }

        std::string stringOf(const std::map<std::string, docopt::value>& args, const std::string& key) {
            const docopt::value& value = valueOf(args, key);
            return value.isString() ? value.asString() : "";
        }

        bool boolOf(const std::map<std::string, docopt::value>& args, const std::string& key) {
            const docopt::value& value = valueOf(args, key);
            return value.isBool() && value.asBool();
        }

        // The whole text must be a non-negative whole number that fits in an int:
        // "abc", "5abc", "-1" and "99999999999999" are all rejected.
        int parseNumFiles(const std::string& text) {
            int parsed = 0;
            const char* first = text.data();
            const char* last = first + text.size();
            auto [end, ec] = std::from_chars(first, last, parsed);
            if (ec == std::errc::result_out_of_range) {
                throw usage_error("number of files '" + text + "' is out of range.");
            }
            if (ec != std::errc() || end != last || parsed < 0) {
                throw usage_error("invalid number of files '" + text + "': it must be a non-negative whole number.");
            }
            return parsed;
        }

    } // namespace

    arguments parseArguments(const std::map<std::string, docopt::value>& args) {
        std::string copyRightHolder = stringOf(args, "--crs");
        // A custom copyright holder must not be empty
        if (valueOf(args, "--crs").isString() && copyRightHolder.find_first_not_of(" \t\r\n") == std::string::npos) {
            throw usage_error("--crs requires a non-empty copyright holder.");
        }

        const docopt::value fileNamesValue = valueOf(args, "<filenames>");
        std::vector<std::string> fileNames = fileNamesValue.isStringList() ? fileNamesValue.asStringList() : std::vector<std::string>();

        int numOfFiles = 0;
        if (valueOf(args, "<numfiles>").isString()) {
            numOfFiles = parseNumFiles(stringOf(args, "<numfiles>"));
        }

        return init(
            stringOf(args, "<filename>"),
            stringOf(args, "--author"),
            stringOf(args, "--desc"),
            boolOf(args, "--cr"),
            fileNames,
            stringOf(args, "--ext"),
            numOfFiles,
            boolOf(args, "this"),
            boolOf(args, "these"),
            boolOf(args, "bunchof"),
            copyRightHolder
        );
    }

} // cnh namespace
