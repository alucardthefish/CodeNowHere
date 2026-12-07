#include <cstdlib>
#include <iostream>
#include <string>
#include "headers/CodeNowHere.h"
#include "headers/docopt.h"
#include "headers/cnh_structs.h"
#include "headers/Helper.h"

#include "headers/cnhengine.h"

using namespace std;

static const char USAGE[] =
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

cnh::arguments getDocoptAsArgStructure(map<string, docopt::value> args) {
  std::string fileName = (args["<filename>"].isString()) ?  args["<filename>"].asString() : "";
  std::string author = (args["--author"].isString()) ? args["--author"].asString() : "";
  std::string description = (args["--desc"].isString()) ? args["--desc"].asString() : "";
  bool hasCopyRight = args["--cr"].asBool();
  std::string copyRightHolder = (args["--crs"].isString()) ? args["--crs"].asString() : "";
  // Validate CLI input: a custom copyright holder must not be empty
  if (args["--crs"].isString() && copyRightHolder.find_first_not_of(" \t\r\n") == std::string::npos) {
    cerr << "Error: --crs requires a non-empty copyright holder." << endl;
    exit(1);
  }
  std::vector<std::string> fileNames = args["<filenames>"].asStringList();
  std::string  bunchExt = args["--ext"].asString();
  
  // Validate CLI input: Parse numfiles with error handling
  int numOfFiles = 0;
  if (args["<numfiles>"].isString()) {
    try {
      int parsed = stoi(args["<numfiles>"].asString());
      // Validate parsed value is non-negative
      if (parsed < 0) {
        cerr << "Error: Number of files must be non-negative." << endl;
        numOfFiles = 0;
      } else {
        numOfFiles = parsed;
      }
    } catch (const std::invalid_argument& e) {
      cerr << "Error: Invalid number of files argument. Must be a valid integer." << endl;
      numOfFiles = 0;
    } catch (const std::out_of_range& e) {
      cerr << "Error: Number of files argument is out of range." << endl;
      numOfFiles = 0;
    }
  }
  
  bool optThis = args["this"].asBool();
  bool optThese = args["these"].asBool();
  bool optBunch = args["bunchof"].asBool();

  cnh::arguments structData = cnh::init(
    fileName,
    author,
    description,
    hasCopyRight,
    fileNames,
    bunchExt,
    numOfFiles,
    optThis,
    optThese,
    optBunch,
    copyRightHolder
  );

  return structData;
}

int main(int argc, char * argv[]) {

    std::map<std::string, docopt::value> args
        = docopt::docopt(USAGE,
                         { argv + 1, argv + argc },
                         true,               // show help if requested
                         "CodeNowHere 3.0.0"); // version string

    // Find the templates before doing anything else: without them no file can be
    // generated, and the message lists every location that was tried.
    try {
      Helper::getTemplatePath();
    } catch (const std::exception& e) {
      cerr << "cnh: " << e.what() << endl;
      return 1;
    }

    CodeNowHere codeNowHere(getDocoptAsArgStructure(args));
    // Testing purposes
    // for (auto const& arg : args)
    // {
    //   std::cout << arg.first << " - " << arg.second << std::endl;
    // }
    // return 0;
    codeNowHere.Execute();

    return 0;
}
