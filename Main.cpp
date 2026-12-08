#include <exception>
#include <iostream>
#include <map>
#include <string>
#include "headers/CodeNowHere.h"
#include "headers/docopt.h"
#include "headers/cnh_cli.h"
#include "headers/Helper.h"

// Every error ends up here: main is the only place that decides the exit code.
// Nothing below it calls exit(), so the boundary sees every failure.
int main(int argc, char * argv[]) {
    try {
        std::map<std::string, docopt::value> args;
        try {
            // docopt_parse instead of docopt::docopt, which calls exit() itself
            args = docopt::docopt_parse(cnh::USAGE, { argv + 1, argv + argc }, true, true);
        } catch (const docopt::DocoptExitHelp&) {
            std::cout << cnh::USAGE << std::endl;
            return 0;
        } catch (const docopt::DocoptExitVersion&) {
            std::cout << cnh::VERSION << std::endl;
            return 0;
        } catch (const docopt::DocoptArgumentError& e) {
            std::cerr << e.what() << std::endl;
            std::cout << cnh::USAGE << std::endl;
            return 1;
        }

        // Reject invalid values (e.g. bunchof abc) before anything is looked up or written.
        cnh::arguments arguments = cnh::parseArguments(args);

        // Find the templates before doing anything else: without them no file can be
        // generated, and the message lists every location that was tried.
        Helper::getTemplatePath();

        CodeNowHere codeNowHere(arguments);
        return codeNowHere.Execute();
    } catch (const std::exception& e) {
        std::cerr << "cnh: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "cnh: unexpected error" << std::endl;
        return 1;
    }
}
