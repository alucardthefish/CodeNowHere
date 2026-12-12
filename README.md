<h1 align="center"> CodeNowHere </h1>

<p align="center">
    <img src="https://images2.imgbox.com/03/0a/D5blA5f4_o.jpg" />
</p>

CLI application to create almost any programming language files from your terminal! It has been developed to be used in any bash or shell, also in IDEs, text editors with console or terminal integrated. The app is developed in C++ and currently is made for Linux Systems (Debian/Ubuntu with gcc), Windows (10 and 11 with vs2022), and, Mac (with clang). But, with your help and contribution we together could maintain the program on this systems.

## What is the idea?
The idea is to develop a Command Line Interface program for allowing CLI lovers to create their favorite code files wherever directory they are. The file will be generated with a comment header which will contain information about the file and the client. For example, File Name, Date of Creation, Author, and a brief description that should be optional and provided by the user. Although, depending on the type of language, it creates a trivial sample code like hello world in a main function or in a proper function. After that, you can open it with your favorite editor (i.e vi, vim, etc.). The CLI interface code relies on [docopt.cpp](https://github.com/docopt/docopt.cpp)  library for making easier the creation of command-line interfaces.
For more information on `docopt.cpp`, please see [this page](http://docopt.org/).

This is a very humble project. I am not using any framework to develop this project. However, originally it uses `autotools` for generating the configuration files and the *Makefile* to build and install the project on linux systems but now we changed it to use `cmake` in order to be able to build and install in multiple system platforms. I am learning while doing, so may there be lots of mistakes and errors in designing and coding. I'll be thankful for any recommendation for improving the code.

## Linux Minimum Requirements

* C++11 (FOR VERSION 2.1.1 and below)
* C++20 (FOR VERSION 3.0.0 and below)
* cmake

### Installing linux dependencies (Debian)

```sh
$ sudo apt update
$ sudo apt install g++
$ sudo apt install cmake
```

To get the code, build, and install the CLI app; follow the commands below:


## How to download and build CNH on Linux

```sh
$ git clone https://github.com/alucardthefish/CodeNowHere.git
$ cd CodeNowHere
$ . ./linux_release.sh
```

## How to install CNH on Linux/MacOS

After building you can install it in your machine this way:

```sh
$ sudo cmake --install release
```

### (FOR VERSION 2.1.1 and below)
A bash script `build_local.sh` is provided to compile it locally in the build directory. You can edit it with your compiler.

```sh
$ ./build_local.sh
$ cd build
# Example
$ ./cnh this File.ext -a "Author One" -d "Description one"
```

## Windows Minimum Requirements

* VS2022
* cmake

### Installing dependencies on Win

1. Download and install Visual Studio from: [here](https://visualstudio.microsoft.com/vs/community/)

2. Download and install cmake from: [here](https://cmake.org/download/)


## How to download and build CNH on Windows

```sh
$ git clone https://github.com/alucardthefish/CodeNowHere.git
$ cd CodeNowHere
$ ./win_release.cmd
```

## How to install CNH on Windows

After building you can install it in your machine this way:

You need to open a CMD or PowerShell as administrator and run the following command standing on the root of the project.

```PS
$ cmake --install build
```

Optional: add the cnh folder path to the PATH_ENV after completing the installation in order to have access to CNH in the whole windows system.

## Docker environment

You can run the docker image for this project which will install the dependencies, build the app and install it.

First step is to build the docker image: (Make sure you're standing on project base folder called CodeNowHere)

```sh
$ docker build . -t cnh:1.0.0
```

Second step is to run a container from the built image

```sh
$ docker run -it --rm cnh:1.0.0 bash
```

From here you can have access to a bash console and create your files using the app.

Optional: if you want to mirror the code with docker container working directory. Try this as below

```sh
$ docker run -it -v $(pwd):/usr/src/cnh --rm cnh:1.0.0 bash
```

## Install/Uninstall on Linux from release tar (With autotools) FOR VERSION 2.1.1 and below

You can download a version package from [release page](https://github.com/alucardthefish/CodeNowHere/releases). The package will have this format: cnh-x.y.z.tar.gz (x, y, and z are numbers).

1. From the terminal, change to the directory where cnh-x.y.z.tar.gz has been downloaded.
2. Type the following to extract the file to the current directory:

```sh
$ tar -zxvf cnh-x.y.z.tar.gz
```
3. then install:

```sh
$ ./configure CXXFLAGS="-std=gnu++11"
$ sudo make install
```

4. To uninstall try running from the source directory where you ran make install:

```sh
$ sudo make uninstall
```

# Install/Uninstall from installers FOR VERSION 3.0.0

You can download the installer of your preference from [release v3.0.0 page](https://github.com/alucardthefish/CodeNowHere/releases/tag/v3.0.0).

## Linux Debian AMD64

1. From the terminal, navigate to the directory where installer with extension .deb has been downloaded.

2. Type the following to install CNH in your system:

```sh
$ sudo dpkg -i cnh-linux-3.0.0-amd64.deb
```
3. then after installed you need to run the following command to complete the installation:

```sh
$ source /etc/profile.d/cnh.sh
```

4. To uninstall type in a terminal the following:

```sh
$ sudo dpkg -r CodeNowHere
```

## Windows

1. Go to the downloads folder or the location where the `cnh-windows-3.0.0.exe` file was downloaded and execute it by double clicking it.

2. After finish the installation process, add the executable path to the ENV VAR path (something like example below):

```sh
C:\Program Files\CodeNowHere 3.0.0\bin
```

3. To uninstall you can use the uninstaller executable you can find in the app folder or use the Windows Control Panel > Programs:


## Usage

Type in shell:

```sh
$ cnh --help
```

```sh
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
```

*Filename* is mandatory. Depending on the extension file it will create the header commentary.

### Examples:

* Creating a python code file
```sh
$ cnh this sample.py
```

cnh generates a python file named `sample.py` with the following header comment:
```python
# ****************************************************************************
# File: sample.py
# Author: UserName
# Created: Sun Jan  5 03:18:05 2020
# Description:
# ****************************************************************************


def main():
    print("Hello World!")


if __name__ == "__main__":
    main()



```

If option -a or --author is not passed, it takes the username from the system by default.

* Creating a code file in C++ with options arguments
```sh
$ cnh this sample.cpp -a "John Doe" -d "Sample of code file creation"
```

cnh generates a c++ file named `sample.cpp` with the following header comment:

```c++
// ****************************************************************************
// File: sample.cpp
// Author: John Doe
// Created: Sun Jan  5 03:27:15 2020
// Description: Sample of code file creation
// ****************************************************************************

#include <iostream>

using namespace std;

int main(int argc, char * argv[]) {
    cout << "Hello World" << endl;
    return 0;
}

```

* Adding copyright comment with --cr option:

```sh
$ cnh this sample.cpp -a "John Doe" -d "Sample of code file creation" --cr
```

The output would is shown below:

```c++
// ****************************************************************************
// File: sample.cpp
// Author: John Doe
// Created: Thu Feb 20 17:23:41 2020
// Copyright (C) 2020 John Doe. All rights reserved.
// Description: Sample of code file creation
// ****************************************************************************


#include <iostream>

using namespace std;

int main(int argc, char * argv[]) {
    cout << "Hello World" << endl;
    return 0;
}
```

* Custom / enterprise copyright with the --crs option:

When the copyright owner is not the author (for example, your employer), pass the holder with `--crs`. `--cr` and `--crs` cannot be used together.

```sh
$ cnh this sample.cpp -a "John Doe" --crs "Acme Corp"
```

```c++
// Copyright (C) 2020 Acme Corp. All rights reserved.
```

If the value contains `{year}`, it is used as the whole copyright line and every `{year}` is replaced by the current year:

```sh
$ cnh this sample.cpp --crs "Copyright (C) {year} Acme Corp. Confidential and proprietary."
```

```c++
// Copyright (C) 2020 Acme Corp. Confidential and proprietary.
```

To avoid typing the holder every time, set the `CNH_COPYRIGHT` environment variable. `--cr` then uses it instead of the author (`--crs` still takes precedence). Setting the variable alone doesn't add a copyright line; you still pass `--cr`.

```sh
$ export CNH_COPYRIGHT="Acme Corp"          # Linux/macOS
PS> $env:CNH_COPYRIGHT = "Acme Corp"        # Windows PowerShell
$ cnh these MyFileA.py MyFileB.go --cr
```

`--cr` and `--crs` also work with `bunchof`:

```sh
$ cnh bunchof 3 --ext=.py --crs "Acme Corp"
```

* For creating various code files at once you can do it by passing their names as follows:

```sh
$ cnh these MyFileA.py MyFileB.py MyFileC.cpp -a "John Doe" --cr
```

* For creating a number of code files at once without specifying names only the extension file:

```sh
$ cnh bunchof 5 --ext .py
```

The created files come with blank description in their comment headers.

## Templates location

cnh generates files from the `.tpl` templates in its template directory. It looks for that directory in this order and uses the first one that exists:

1. The `CNH_TEMPLATES` environment variable, if it is set and points to an existing directory. Use it to work with your own templates, or with the `templates/` folder of a source checkout.
2. `share/cnh/cnh_templates` next to the executable's `bin` folder, that is `<dir of cnh>/../share/cnh/cnh_templates`. This finds the templates of any install, wherever it is: `cmake --install --prefix <anywhere>`, the Windows installer in any folder, or the `.deb` package. Symlinks to the executable are followed.
3. The data directory compiled in at configure time: `<CMAKE_INSTALL_PREFIX>/share/cnh/cnh_templates`, for example `/usr/local/share/cnh/cnh_templates`.

cnh never looks in the current directory or its parent, so a `templates/` folder in your project is never mistaken for cnh's templates.

If none of these exists, cnh exits with status 1 and lists every location it tried:

```sh
$ cnh this a.py
cnh: cannot find the template directory. Looked in:
  CNH_TEMPLATES (not set)
  /opt/cnh/share/cnh/cnh_templates
  /usr/local/share/cnh/cnh_templates
Set CNH_TEMPLATES to the template directory, or reinstall cnh.
```

To run a cnh you built but did not install, point it at the source templates:

```sh
$ CNH_TEMPLATES=$PWD/templates ./build/cnh this a.py          # Linux/macOS
PS> $env:CNH_TEMPLATES = "$PWD\templates"; .\build\Debug\cnh.exe this a.py   # Windows
```

### End of a generated file

Every generated file ends with exactly one newline and no blank last line, as POSIX text files do. Blank lines at the end of a template's output are dropped, so a template may end with or without a newline, or with blank lines, and the result is the same. If a template's output is blank throughout, the file is created empty.

Lines end with `\n` on Linux and macOS and with `\r\n` on Windows, whatever line endings the template file has.

## Markup and Programing Languages Supported by Now

* Ada
* Agda
* Alef
* AppleScript
* Awk
* B
* Bash
* Boo
* C
* C-INTERCAL
* C#
* C++
* Ceylon
* Clojure
* Cobol
* Cobra
* CoffeeScript
* ColdFusion
* Crystal
* Css
* D
* Dart
* E
* ECMAScript
* Egison
* Elixir
* Elm
* Erlang
* Euphoria
* F#
* Factor
* Falcon
* Fortran
* Fp
* Gap
* Gnuplot
* Go
* Gosu
* Groovy
* Haskell
* Html
* Icon
* Imba
* Io
* J
* Janet
* Java
* JavaScript
* Julia
* Json
* Kotlin
* Logo
* Lua
* MATLAB
* NASM
* Nemerle
* Nim
* ObjectiveC
* Pawn
* Pascal
* Perl
* Php
* Picat
* PowerShell
* PL/SQL
* Prolog
* Pony
* Python
* Qore
* R
* Ruby
* Rust
* Scala
* Scheme
* Solidity
* Sql
* Svelte
* Swift
* Toml
* TypeScript
* V
* VisualBasic
* Xml
* Yaml
* Zig

Whether you enter a different programming language from the list above or an unknown file into the program, it will ask you for the inline comment character to create the header commentary. Otherwise, the comment header is omitted.

# Tests

The unit tests use [GoogleTest](https://github.com/google/googletest). CMake downloads a pinned release archive of it while configuring, and checks the archive against its SHA-256 hash, so a download that does not match fails the configure step. The tests live in the `tests/` directory.

The tests are built by default. To build only cnh, without the tests and without downloading GoogleTest (no network access needed), configure with `BUILD_TESTING` off. The release scripts, the release workflow and the Docker image do this:

```bash
$ cmake -S . -B build -DBUILD_TESTING=OFF
```

cnh's own code is compiled with extra warnings (`/W4` on MSVC, `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wsign-compare` elsewhere). The vendored libraries in `third_party/` (docopt.cpp, inja, nlohmann/json) and GoogleTest are not, and their headers are included as system headers, so their warnings are not reported. Configure with `-DCNH_WARNINGS_AS_ERRORS=ON` to turn cnh's warnings into errors, as CI does.

To run the tests; type the following from base folder /

### Run tests (FOR VERSION 2.1.1 and below)

```bash
$ make check
```

### Run tests (FOR VERSION 3.0.0)

1. **Build the project**:
    * From the project root, configure and build the project and the test executable:
        ```bash
        $ cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
        $ cmake --build build --config Debug
        ```
2. **Run the tests with CTest** (recommended):
    * From the project root:
        ```bash
        $ ctest --test-dir build -C Debug --output-on-failure
        ```
    * CTest points the tests at the `templates/` and `extdata/` folders of the source tree, so they pass from any directory and without cnh installed. The `-C Debug` option is only needed with multi-config generators such as Visual Studio.
    * The `TemplateLookup.*` tests install the build into `build/tests/e2e_installed/prefix` and run that copy of cnh, to check that it uses the installed templates and never a `templates/` folder near the current directory. See [Templates location](#templates-location).
3. **Run the test executable directly** (optional):
    * Useful for filtering or listing tests:
        ```bash
        $ ./build/tests/AllTests --gtest_list_tests
        $ ./build/tests/AllTests --gtest_filter='CopyrightLineTest.*'
        ```
    * With Visual Studio the executable is at `build/tests/Debug/AllTests.exe`.

#### End-to-end tests and golden files

The `CliGolden.*` tests run the built `cnh` binary once per case, in a fresh directory under `build/tests/e2e_golden/`, with an empty stdin, a fixed author and the source `templates/`. Each case checks the exit code, then compares the files it creates, its stdout and its stderr with the golden files in `tests/e2e/golden/<case>/`. The creation date and the copyright year are replaced by `<DATE>` and `<YEAR>` before comparing, and Windows line endings by LF. The cases are listed in [`tests/e2e/CliGoldenCases.cmake`](tests/e2e/CliGoldenCases.cmake) and defined in [`tests/e2e/CliGoldenTest.cmake`](tests/e2e/CliGoldenTest.cmake).

* Run only these tests:
    ```bash
    $ ctest --test-dir build -C Debug -R CliGolden --output-on-failure
    ```
* When a case fails, the message names the expected golden file and the actual output, written to `build/tests/e2e_golden/<case>/actual/`, so the two can be diffed.
* **Updating golden files** after an intentional change to cnh's output: rebuild and re-record every case, then review the diff before committing it:
    ```bash
    $ cmake --build build --config Debug --target update-golden
    $ git diff tests/e2e/golden/
    ```
  A case whose exit code or other checks fail is not re-recorded. Golden files are written with LF line endings and exactly one final newline on every OS.
* A case that waits for a pending fix is listed in `CNH_GOLDEN_EXPECTED_FAILURES` in `CliGoldenCases.cmake` and is reported as passing while it fails. Once the fix lands, CTest reports it as failing: remove it from that list and record its golden files with `update-golden`.

Every push and pull request runs the same build and tests on Linux, Windows and macOS through the [CI workflow](.github/workflows/ci.yml), plus a Linux build with sanitizers (see [Sanitizers](#sanitizers-asan--ubsan)).

# Development

## Sanitizers (ASan + UBSan)

Configure with `-DCNH_SANITIZE=ON` to build cnh, the tests and the vendored libraries with [AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html) and [UndefinedBehaviorSanitizer](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html). They report memory errors (buffer overflows, use after free, leaks) and undefined behaviour (signed overflow, invalid shifts, misaligned access, ...) at the moment they happen, with a stack trace. This needs GCC or Clang on Linux or macOS; MSVC is not supported and the configure step stops with an error.

```bash
$ cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug -DCNH_SANITIZE=ON
$ cmake --build build-san
$ ctest --test-dir build-san --output-on-failure
```

* A UBSan report stops the program (`-fno-sanitize-recover=undefined`) instead of printing a warning and going on, so the test that triggered it fails.
* CTest runs the end-to-end tests with `ASAN_OPTIONS=exitcode=86` and `UBSAN_OPTIONS=exitcode=86:print_stacktrace=1`. A sanitizer report then ends cnh with exit code 86, not the default 1, so a test that expects cnh to fail with exit code 1 still catches it. When running `cnh` by hand, set the same variables, or look for `ERROR: AddressSanitizer` or `runtime error:` on stderr.
* With GCC, a sanitized build does not link libstdc++ statically (as release builds do): the sanitizer runtimes need the shared one.
* Use a separate build directory, as above: the option changes the flags of every target.

The `sanitize` job of the [CI workflow](.github/workflows/ci.yml) runs this build and the full test suite on Linux with GCC on every push and pull request.

## Static analysis (clang-tidy + cppcheck)

The `static-analysis` job of the [CI workflow](.github/workflows/ci.yml) checks `Main.cpp`, `src/` and `headers/` with [clang-tidy](https://clang.llvm.org/extra/clang-tidy/) and [cppcheck](https://cppcheck.sourceforge.io/) on every push and pull request. Any finding fails it. Vendored code (`third_party/`) and the tests are not checked.

CI uses the versions packaged for Ubuntu 24.04 (clang-tidy 18, cppcheck 2.13). Other versions may report different findings. To run both from the project folder on Ubuntu 24.04, or on Windows in WSL:

```bash
$ sudo apt install clang-tidy cppcheck
$ cmake -S . -B build-lint -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=OFF -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
$ run-clang-tidy -quiet -p build-lint '/(Main|src/[^/]+)\.cpp$'
$ cppcheck --enable=warning,style,performance,portability --std=c++20 --error-exitcode=1 --inline-suppr --quiet -I headers src Main.cpp
```

* The clang-tidy checks are listed in [.clang-tidy](.clang-tidy). clang-tidy needs the `compile_commands.json` that the configure step writes; nothing has to be built.
* Fix a finding rather than suppress it. If it is a false positive, suppress that check on that line only, and say why: `// NOLINTNEXTLINE(check-name): reason` for clang-tidy, `// cppcheck-suppress checkId ; reason` for cppcheck.

# Contribution

Please read our [Contributing guidelines](./.github/CONTRIBUTING.md), and [Code of Conduct](CODE_OF_CONDUCT.md).

Feel free to create issues and Pull Requests for improving this project. For instance, you can support it extending this utility adding more programming languages options, requesting new features, and reporting bugs.
