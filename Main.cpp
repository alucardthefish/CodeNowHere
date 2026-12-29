#include <exception>
#include <iostream>
#include <map>
#include <string>
#include "headers/CodeNowHere.h"
#include <docopt/docopt.h>
#include "headers/cnh_cli.h"
#include "headers/Helper.h"

// Every error ends up here: main is the only place that decides the exit code.
// Nothing below it calls exit(), so the boundary sees every failure.
int main(int argc, char* argv[]) {
    try {
        std::map<std::string, docopt::value> args;
        try {
            // docopt_parse instead of docopt::docopt, which calls exit() itself
            args = docopt::docopt_parse(cnh::USAGE, {argv + 1, argv + argc}, true, true);
        } catch (const docopt::DocoptExitHelp&) {
            std::cout << cnh::USAGE << '\n';
            return cnh::EXIT_OK;
        } catch (const docopt::DocoptExitVersion&) {
            std::cout << cnh::VERSION << '\n';
            return cnh::EXIT_OK;
        } catch (const docopt::DocoptArgumentError& e) {
            std::cerr << "cnh: " << e.what() << '\n'
                      << cnh::USAGE << '\n';
            return cnh::EXIT_USAGE;
        }

        // Reject invalid values (e.g. bunchof abc) before anything is looked up or written.
        cnh::arguments arguments = cnh::parseArguments(args);

        // A script, a pipe or a CI step: nobody is there to answer a prompt.
        if (!Helper::stdinIsTerminal()) {
            arguments.noPrompt = true;
        }

        // Find the templates before doing anything else: without them no file can be
        // generated, and the message lists every location that was tried.
        Helper::getTemplatePath();

        CodeNowHere codeNowHere(arguments);
        return codeNowHere.Execute();
    } catch (const cnh::usage_error& e) {
        std::cerr << "cnh: " << e.what() << '\n';
        return cnh::EXIT_USAGE;
    } catch (const std::exception& e) {
        std::cerr << "cnh: " << e.what() << '\n';
        return cnh::EXIT_FAILED;
    } catch (...) {
        std::cerr << "cnh: unexpected error\n";
        return cnh::EXIT_FAILED;
    }
}
