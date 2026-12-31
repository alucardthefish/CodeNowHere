<h1 align="center"> CodeNowHere </h1>

<p align="center">
    <img src="https://images2.imgbox.com/03/0a/D5blA5f4_o.jpg" />
</p>

CLI application to create almost any programming language files from your terminal! It has been developed to be used in any bash or shell, also in IDEs, text editors with console or terminal integrated. The app is developed in C++ and currently is made for Linux Systems (Debian/Ubuntu with gcc), Windows (10 and 11 with vs2022), and, Mac (with clang). But, with your help and contribution we together could maintain the program on this systems.

## What is the idea?
The idea is to develop a Command Line Interface program for allowing CLI lovers to create their favorite code files wherever directory they are. The file will be generated with a comment header which will contain information about the file and the client. For example, File Name, Date of Creation, Author, and a brief description that should be optional and provided by the user. Although, depending on the type of language, it creates a trivial sample code like hello world in a main function or in a proper function. After that, you can open it with your favorite editor (i.e vi, vim, etc.). The CLI interface code relies on [docopt.cpp](https://github.com/docopt/docopt.cpp)  library for making easier the creation of command-line interfaces.
For more information on `docopt.cpp`, please see [this page](http://docopt.org/).

This is a very humble project. I am not using any framework to develop this project. However, originally it uses `autotools` for generating the configuration files and the *Makefile* to build and install the project on linux systems but now we changed it to use `cmake` in order to be able to build and install in multiple system platforms. I am learning while doing, so may there be lots of mistakes and errors in designing and coding. I'll be thankful for any recommendation for improving the code.

> This README describes the current `master` branch. The published [v3.0.0 installers](#install-a-released-version-v300) are older: they have no `--crs`, `--force` or `--no-prompt` option or `CNH_COPYRIGHT` variable, find their templates only as described in that section, and do not report failures through the [exit code](#exit-codes). `cnh --version` prints 3.0.0 for both.

## Install a released version (v3.0.0)

Download the installer for your system from the [v3.0.0 release page](https://github.com/alucardthefish/CodeNowHere/releases/tag/v3.0.0).

### Linux (Debian/Ubuntu, amd64)

From the directory with the downloaded file:

```sh
sudo dpkg -i cnh-linux-3.0.0.deb
source /etc/profile.d/cnh.sh
```

The second command sets `CNH_TEMPLATES`, which v3.0.0 needs to find its templates, in the current shell. New login shells set it themselves.

### Windows

1. Run `cnh-windows-3.0.0.exe`.
2. Add the `bin` folder of the installation to your `PATH`, for example `C:\Program Files\CodeNowHere 3.0.0\bin`.
3. Open a new terminal, so that it sees the variables the installer set.

### macOS

[Build from source](#build-from-source). The `.dmg` files of v3.0.0 do not set up the template location.

## Build from source

CMake is the only supported build, and the commands are the same on every system.

### Requirements

* A C++20 compiler. CI builds with GCC on Ubuntu, Clang on macOS and Visual Studio on Windows.
* CMake 3.20 or newer. (3.16 is enough to build; `ctest --test-dir`, used below, needs 3.20.)
* Git

On Debian/Ubuntu:

```sh
sudo apt update
sudo apt install git g++ make cmake
```

On Windows, install [Visual Studio 2022](https://visualstudio.microsoft.com/vs/community/) (or its Build Tools) with the "Desktop development with C++" workload, and [CMake](https://cmake.org/download/).

On macOS, install the Xcode command line tools (`xcode-select --install`) and CMake (`brew install cmake`).

### Build

```sh
git clone https://github.com/alucardthefish/CodeNowHere.git
cd CodeNowHere
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build --config Release
```

This creates `build/cnh`, or `build\Release\cnh.exe` with Visual Studio. `BUILD_TESTING=OFF` leaves out the tests; see [Tests](#tests) to build and run them. To use cnh without installing it, see [Templates location](#templates-location).

### Build with HelpMake (optional)

[HelpMake](https://github.com/HelpIndustries/HelpMake) users can build cnh with the `HelpMake.txt` file in this repository. It is community-maintained and not tested by CI. Tested on Windows and Linux, not on macOS. It can also run the unit tests (`hm --test`), but it does not run the end-to-end tests, install cnh or build the packages: use CMake for those.

With `hm` and a C++20 compiler on your `PATH`:

```bash
hm -b --config cnh
```

With Visual Studio, run it from a Developer Command Prompt and name the compiler: `hm -b --config cnh -C=cl`.

This creates `build/hm/bin/cnh` (`cnh.exe` on Windows) and copies the templates to where cnh looks for them.

## Install

On Linux and macOS, this installs to `/usr/local`:

```sh
sudo cmake --install build
```

On Windows, run this in a terminal opened as administrator:

```powershell
cmake --install build
```

It installs to the folder that the configure step prints as `CMAKE_INSTALL_PREFIX`, usually `C:\Program Files (x86)\cnh`. Add its `bin` folder to your `PATH`.

To install somewhere else, for example without administrator rights, pass a prefix. cnh finds its templates wherever it is installed:

```sh
cmake --install build --prefix "$HOME/cnh"
```

### Installer packages

`cpack` builds an installer from a finished [build](#build). Releases after v3.0.0 will have these installers too. They set no environment variable for the templates, which cnh finds by itself.

```sh
cd build
cpack
```

**Windows** (`cnh-windows-<version>.exe`; building it needs [NSIS](https://nsis.sourceforge.io/)): on the "Install Options" page, choose to add cnh to the `PATH` for all users or for the current user; the default is not to add it. Then open a new terminal. If v3.0.0 is installed, uninstall it first, because it sets `CNH_TEMPLATES` to its own templates.

To install without any questions, run this in a Command Prompt opened as administrator. It adds cnh to the `PATH` for all users. `/D` is optional; it must come last and takes no quotes, even if the folder has spaces:

```bat
cnh-windows-<version>.exe /S /D=C:\Tools\Code Now Here
```

**macOS** (`cnh-macos-<version>.pkg`): the package is not signed, so macOS blocks it when you double-click it. Install it from a terminal:

```sh
sudo installer -pkg cnh-macos-<version>.pkg -target /
```

It installs `/usr/local/bin/cnh` and `/usr/local/share/cnh`. `/usr/local/bin` is on the default `PATH` of macOS. If your shell setup removed it, link cnh into a folder that is on your `PATH`, for example `ln -s /usr/local/bin/cnh ~/bin/cnh`; cnh still finds its templates.

## Uninstall

### A build from source

> **Warning:** do not run the CMake `uninstall` target in a source tree of v3.0.0 or older. It deletes the whole `bin` folder of the install prefix, such as `/usr/local/bin`, with every program in it.

`cmake --install` lists every file it installed in `build/install_manifest.txt`. Delete those files, from the project folder used for the install.

Linux and macOS (the second command removes the empty folders that are left):

```sh
tr '\n' '\0' < build/install_manifest.txt | sudo xargs -0 rm -v
sudo find /usr/local/share/cnh -type d -empty -delete
```

Windows, in a PowerShell opened as administrator:

```powershell
Get-Content build\install_manifest.txt | Remove-Item -Verbose
```

### Installer packages

* Windows: use Settings > Apps, or run `Uninstall.exe` in the installation folder (`Uninstall.exe /S` asks nothing). It also removes the `PATH` entry that the installer added, and leaves the rest of `PATH` as it is.
* macOS:

    ```sh
    sudo rm -r /usr/local/bin/cnh /usr/local/share/cnh
    sudo pkgutil --forget com.github.alucardthefish.cnh.cli
    ```

### The v3.0.0 installers

* Debian/Ubuntu (the package does not remove the profile script it created):

    ```sh
    sudo dpkg -r codenowhere
    sudo rm /etc/profile.d/cnh.sh
    ```

* Windows: use Settings > Apps, or the uninstaller in the installation folder.

## Docker

The image installs the dependencies, then builds and installs cnh. From the project folder:

```sh
docker build . -t cnh:1.0.0
docker run -it --rm cnh:1.0.0 bash
```

The second command opens a shell where `cnh` is available. To work on the files of the current directory instead of a copy, mount it:

```sh
docker run -it --rm -v "${PWD}:/usr/src/cnh" cnh:1.0.0 bash
```

## Version 2.1.1 and older

These versions use autotools and C++11. Their instructions are in the [README of v2.1.1](https://github.com/alucardthefish/CodeNowHere/blob/v2.1.1/README.md), and their packages on the [release page](https://github.com/alucardthefish/CodeNowHere/releases).

## Usage

This is the output of `cnh --help`:

```text
Code Now Here (CNH).

    Usage:
      cnh this <filename> [-a <author>] [-d <desc>] [--cr | --crs=<holder>] [--force] [--no-prompt]
      cnh these <filenames>... [-a <author>] [--cr | --crs=<holder>] [--force] [--no-prompt]
      cnh bunchof <numfiles> [--ext=<fileext>] [--max-files=<n>] [-a <author>] [--cr | --crs=<holder>] [--force] [--no-prompt]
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
      --max-files=<n>                 Most files bunchof may create [default: 1000]
      --force                         Replace existing files without asking.
      --no-prompt                     Never ask: skip existing files (unless --force) and
                                      leave out the header of unknown file types.
                                      Automatic when stdin is not a terminal.

    Exit codes:
      0  Success. A skipped file is not an error.
      1  One or more files could not be created.
      2  Usage error: bad arguments, file name or number of files.
```

The file is created in the current directory, and its extension decides which [template](#templates) is used. See [File names](#file-names) for the names that are accepted.

If the file already exists, `this` and `these` ask before replacing it; the default answer is no. A file that is not replaced is left as it is and reported on stderr as `cnh: skipped <file> (exists)`, which is not an error. `bunchof` skips files that already exist without asking. With `--force`, all three replace them without asking.

### Examples

* Create a Python file:

    ```sh
    cnh this sample.py
    ```

    This creates `sample.py`:

    ```python
    # **************************************************************************************************************
    # File: sample.py
    # Author: UserName
    # Created: Sun Jan 05 03:18:05 2020
    # Description: 
    # **************************************************************************************************************


    def main():
        print("Hello World!")


    if __name__ == "__main__":
        main()
    ```

    Without `-a` or `--author`, the author is your system user name.

* Create a C++ file with an author, a description and a copyright line:

    ```sh
    cnh this sample.cpp -a "John Doe" -d "Sample of code file creation" --cr
    ```

    This creates `sample.cpp`:

    ```c++
    // **************************************************************************************************************
    // File: sample.cpp
    // Author: John Doe
    // Created: Thu Feb 20 17:23:41 2020
    // Copyright (C) 2020 John Doe. All rights reserved.
    // Description: Sample of code file creation
    // **************************************************************************************************************

    #include <iostream>

    using namespace std;


    int main(int argc, char * argv[]) {
        cout << "Hello World" << endl;
        return 0;
    }
    ```

* Create several files at once. Their description is left blank:

    ```sh
    cnh these MyFileA.py MyFileB.py MyFileC.cpp -a "John Doe" --cr
    ```

* Create a number of files, named `File1.py`, `File2.py` and so on:

    ```sh
    cnh bunchof 5 --ext .py
    ```

    `bunchof` creates at most 1000 files. If you ask for more, it creates none and exits with 2. Raise the limit with `--max-files`:

    ```sh
    cnh bunchof 2500 --ext .py --max-files 2500
    ```

### File names

`this` and `these` accept names of the form `name.ext` or `name.middle.ext`:

* The file is always created in the current directory. Path separators (`/` and `\`) are rejected on every system, so cnh cannot write anywhere else.
* An extension is required.
* A name has at most two dots.
* `name` may contain the letters A-Z and a-z, digits, `_` and `-`. It may be empty, as in `.py`.
* `middle` may contain only letters and digits.
* `ext` may contain letters, digits and `+`.

| Accepted | Rejected | Why |
|---|---|---|
| `sample.py` | `src/foo.cpp`, `../x.py`, `C:\x.py` | Contains path separators |
| `my-file_2.cpp` | `Makefile`, `Dockerfile` | No extension |
| `app.test.js` | `a.b.c.js` | More than two dots |
| `x.h++`, `x.c++` | `c++.py` | `+` outside the extension |
| `Main.JAVA` | `my file.py`, `año.py` | Contains a character that is not allowed |

When a name is rejected, the error says which rule it breaks:

```text
cnh: src/foo.cpp: not a valid file name: file names must not contain path separators; cnh creates files in the current directory
```

`bunchof` chooses the names itself. Its `--ext` must start with a dot, followed only by letters, digits, `_`, `-` and `+`.

### Copyright holder

When the copyright owner is not the author (for example, your employer), pass the holder with `--crs`. `--cr` and `--crs` cannot be used together.

```sh
cnh this acme.cpp -a "John Doe" --crs "Acme Corp"
```

```c++
// Copyright (C) 2020 Acme Corp. All rights reserved.
```

If the value contains `{year}`, it is used as the whole copyright line and every `{year}` is replaced by the current year:

```sh
cnh this secret.cpp --crs "Copyright (C) {year} Acme Corp. Confidential and proprietary."
```

```c++
// Copyright (C) 2020 Acme Corp. Confidential and proprietary.
```

To avoid typing the holder every time, set the `CNH_COPYRIGHT` environment variable. `--cr` then uses it instead of the author (`--crs` still takes precedence). Setting the variable alone doesn't add a copyright line; you still pass `--cr`.

```sh
export CNH_COPYRIGHT="Acme Corp"
cnh these MyFileD.py MyFileE.go --cr
```

In PowerShell, set it with `$env:CNH_COPYRIGHT = "Acme Corp"`.

## Use in scripts

cnh can run from scripts, editors and CI without anyone to answer its questions:

* `--no-prompt`: cnh never reads stdin. Existing files are skipped, and files with an unknown extension are created without a comment header.
* `--force`: existing files are replaced without asking. It does not answer the question about unknown extensions; add `--no-prompt` for that.
* When stdin is not an interactive terminal, such as a pipe, a redirected file or `/dev/null`, cnh behaves as if `--no-prompt` were given. `echo y | cnh this a.py` therefore does not replace an existing `a.py`: use `--force`.

Only the output about created files goes to stdout. Errors, warnings, skipped files and questions go to stderr; all but the questions start with `cnh: `.

```sh
cnh this a.py --force 2> errors.log || echo "cnh failed with exit code $?"
```

## Exit codes

| Code | Meaning |
|---|---|
| 0 | Success. Also when an existing file is skipped, and for `--help` and `--version`. |
| 1 | One or more files could not be created, or the template directory was not found. |
| 2 | Usage error: bad arguments, an invalid file name or `--ext`, or a number of files that is invalid or above the `bunchof` limit. |

When one file of `these` or `bunchof` fails, the others are still created. If `these` gets an invalid file name, it exits with 2 after creating the others, even if one of those fails too.

## Templates

cnh creates each file from a template, a `.tpl` file in its template directory.

### Templates location

cnh looks for the template directory in this order and uses the first one that exists:

1. The `CNH_TEMPLATES` environment variable, if it is set and points to an existing directory. Use it to work with your own templates, or with the `templates/` folder of a source checkout.
2. `share/cnh/cnh_templates` next to the executable's `bin` folder, that is `<dir of cnh>/../share/cnh/cnh_templates`. This finds the templates of any install, whatever its prefix. Symlinks to the executable are followed.
3. The data directory compiled in at configure time: `<CMAKE_INSTALL_PREFIX>/share/cnh/cnh_templates`, for example `/usr/local/share/cnh/cnh_templates`.

If `CNH_TEMPLATES` is set but is not an existing directory, cnh prints a warning and goes on to the install locations.

cnh never looks in the current directory or its parent, so a `templates/` folder in your project is never mistaken for cnh's templates.

If none of these exists, cnh exits with status 1 and lists every location it tried:

```text
cnh: cannot find the template directory. Looked in:
  CNH_TEMPLATES (not set)
  /opt/cnh/share/cnh/cnh_templates
  /usr/local/share/cnh/cnh_templates
Set CNH_TEMPLATES to the template directory, or reinstall cnh.
```

To run a cnh you built but did not install, point it at the source templates. On Linux and macOS:

```sh
CNH_TEMPLATES=$PWD/templates ./build/cnh this a.py
```

In PowerShell:

```powershell
$env:CNH_TEMPLATES = "$PWD\templates"
.\build\Release\cnh.exe this a.py
```

### Template format

The first line of a template is its header: `!!cnh`, a space, and a JSON object on the same line. `suffix` is the file extension the template is for, or a list of them, in lower case and without the dot. The header is not copied to the generated file. The rest is an [inja](https://github.com/pantor/inja) template:

```text
!!cnh {"suffix": ["demo", "dm"]}
# File: {{ cnh_file }}
# Author: {{ cnh_name }}
{% if exists("cnh_has_copyright") %}
# {{ cnh_has_copyright }}
{% endif %}

Hello World
```

A template can use these variables:

| Variable | Value |
|---|---|
| `cnh_file` | File name |
| `cnh_name` | Author |
| `cnh_date` | Creation date, such as `Sun Jan 05 03:18:05 2020` |
| `cnh_description` | Description; empty without `-d` |
| `cnh_has_copyright` | The whole copyright line. Exists only with `--cr` or `--crs`. |
| `cnh_comment`, `cnh_comment_closure` | Opening and closing comment markers typed by the user for an unknown extension. Each exists only if it was given. |

Besides [inja's own functions](https://pantor.github.io/inja/), cnh adds these helpers, which pad a text with spaces to a given width:

| Helper | Spaces are added | Example | Result |
|---|---|---|---|
| `rpad(text, width)` | On the right | `rpad("ab", 6)` | `"ab    "` |
| `lpad(text, width)` | On the left | `lpad("ab", 6)` | `"    ab"` |
| `center(text, width)` | On both sides; if their number is odd, the extra one goes on the right | `center("ab", 5)` | `" ab  "` |

`text` is a string and `width` an integer. A text that is as long as the width or longer is returned unchanged: it is never truncated. A negative width counts as 0. The width is counted in bytes, so a non-ASCII character, such as an accented letter, counts as more than one.

To add or change templates, copy the whole `templates/` folder, edit the copy and set `CNH_TEMPLATES` to it. That directory replaces the installed one, so keep `aaa_unknow.tpl`, which is used for unknown extensions. Give each extension to one template only: if two have the same one, cnh uses the template whose file name comes first in alphabetical order (upper case before lower case).

If the header of a template cannot be used, because it is missing, is not valid JSON or has no `suffix`, cnh prints a warning that names the file, ignores that template and uses the others.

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
* Carbon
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
* Gleam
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
* Markdown
* MATLAB
* NASM
* Nemerle
* Nim
* Nix
* ObjectiveC
* OCaml
* Odin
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
* Racket
* Ruby
* Rust
* Scala
* Scheme
* SCSS
* Sere
* Solidity
* Sql
* Svelte
* Swift
* Tcl
* Terraform
* Toml
* TypeScript
* V
* VisualBasic
* Vue
* Xml
* Yaml
* Zig

Some languages share an extension, and each extension belongs to one template: `.cc` creates C++, `.m` Objective-C and `.pl` Perl. Use `.c` for C, `.mat` for MATLAB and `.pro` for Prolog.

For any other extension, cnh asks whether to add a comment header and which comment characters to use. If you answer no, or cnh [does not ask](#use-in-scripts), the header is omitted.

# Tests

The unit tests use [GoogleTest](https://github.com/google/googletest). CMake downloads a pinned release archive of it while configuring, and checks the archive against its SHA-256 hash, so a download that does not match fails the configure step. The tests live in the `tests/` directory.

The tests are built by default. To build only cnh, without the tests and without downloading GoogleTest (no network access needed), configure with `BUILD_TESTING` off. `linux_release.sh`, the release workflow and the Docker image do this:

```bash
cmake -S . -B build -DBUILD_TESTING=OFF
```

cnh's own code is compiled with extra warnings (`/W4` on MSVC, `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wsign-compare` elsewhere). The vendored libraries in `third_party/` (docopt.cpp, inja, nlohmann/json) and GoogleTest are not, and their headers are included as system headers, so their warnings are not reported. Configure with `-DCNH_WARNINGS_AS_ERRORS=ON` to turn cnh's warnings into errors, as CI does.

### Run the tests

1. **Build the project**:
    * From the project root, configure and build the project and the test executable:
        ```bash
        cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
        cmake --build build --config Debug
        ```
2. **Run the tests with CTest** (recommended):
    * From the project root:
        ```bash
        ctest --test-dir build -C Debug --output-on-failure
        ```
    * CTest points the tests at the `templates/` and `extdata/` folders of the source tree, so they pass from any directory and without cnh installed. `BUILD_TESTING=ON` is the default; it is given here because CMake remembers the `OFF` of an earlier [release build](#build) in the same folder. The `-C Debug` option is only needed with multi-config generators such as Visual Studio.
    * The `TemplateLookup.*` tests install the build into `build/tests/e2e_installed/prefix` and run that copy of cnh, to check that it uses the installed templates and never a `templates/` folder near the current directory. See [Templates location](#templates-location).
3. **Run the test executable directly** (optional):
    * Useful for filtering or listing tests:
        ```bash
        ./build/tests/AllTests --gtest_list_tests
        ./build/tests/AllTests --gtest_filter='CopyrightLineTest.*'
        ```
    * With Visual Studio the executable is at `build/tests/Debug/AllTests.exe`.

### Check the Debian package

The `deb-package` CI job builds the `.deb`, runs `lintian` on it, then installs, runs and removes it in a clean Debian container. To repeat the container check on Linux with Docker, after running `cpack` in `build/`:

```bash
docker run --rm -v "$PWD/build:/pkg:ro" -v "$PWD/tests/package:/check:ro" \
  debian:stable-slim bash -c '/check/check_deb.sh /pkg/cnh-linux-*.deb'
```

### Usage text in this README

The `Docs.ReadmeUsageMatchesHelp` test fails when the [Usage](#usage) section differs from the output of `cnh --help`. After changing the usage text in `src/cnh_cli.cpp`, copy the new output into the README.

### End-to-end tests and golden files

The `CliGolden.*` tests run the built `cnh` binary once per case, in a fresh directory under `build/tests/e2e_golden/`, with a stdin that is not a terminal, a fixed author and the source `templates/`. Each case checks the exit code, then compares the files it creates, its stdout and its stderr with the golden files in `tests/e2e/golden/<case>/`. The creation date and the copyright year are replaced by `<DATE>` and `<YEAR>` before comparing, and Windows line endings by LF. The cases are listed in [`tests/e2e/CliGoldenCases.cmake`](tests/e2e/CliGoldenCases.cmake) and defined in [`tests/e2e/CliGoldenTest.cmake`](tests/e2e/CliGoldenTest.cmake).

* Run only these tests:
    ```bash
    ctest --test-dir build -C Debug -R CliGolden --output-on-failure
    ```
* When a case fails, the message names the expected golden file and the actual output, written to `build/tests/e2e_golden/<case>/actual/`, so the two can be diffed.
* **Updating golden files** after an intentional change to cnh's output: rebuild and re-record every case, then review the diff before committing it:
    ```bash
    cmake --build build --config Debug --target update-golden
    git diff tests/e2e/golden/
    ```
  A case whose exit code or other checks fail is not re-recorded. Golden files are written with LF line endings and exactly one final newline on every OS.
* A case that waits for a pending fix is listed in `CNH_GOLDEN_EXPECTED_FAILURES` in `CliGoldenCases.cmake` and is reported as passing while it fails. Once the fix lands, CTest reports it as failing: remove it from that list and record its golden files with `update-golden`.

Every push and pull request runs the same build and tests on Linux, Windows and macOS through the [CI workflow](.github/workflows/ci.yml), plus a Linux build with sanitizers (see [Sanitizers](#sanitizers-asan--ubsan)).

# Development

## Sanitizers (ASan + UBSan)

Configure with `-DCNH_SANITIZE=ON` to build cnh, the tests and the vendored libraries with [AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html) and [UndefinedBehaviorSanitizer](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html). They report memory errors (buffer overflows, use after free, leaks) and undefined behaviour (signed overflow, invalid shifts, misaligned access, ...) at the moment they happen, with a stack trace. This needs GCC or Clang on Linux or macOS; MSVC is not supported and the configure step stops with an error.

```bash
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug -DCNH_SANITIZE=ON
cmake --build build-san
ctest --test-dir build-san --output-on-failure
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
sudo apt install clang-tidy cppcheck
cmake -S . -B build-lint -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=OFF -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
run-clang-tidy -quiet -p build-lint '/(Main|src/[^/]+)\.cpp$'
cppcheck --enable=warning,style,performance,portability --std=c++20 --error-exitcode=1 --inline-suppr --quiet -I headers src Main.cpp
```

* The clang-tidy checks are listed in [.clang-tidy](.clang-tidy). clang-tidy needs the `compile_commands.json` that the configure step writes; nothing has to be built.
* Fix a finding rather than suppress it. If it is a false positive, suppress that check on that line only, and say why: `// NOLINTNEXTLINE(check-name): reason` for clang-tidy, `// cppcheck-suppress checkId ; reason` for cppcheck.

## Code formatting (clang-format)

First-party C++ code (`Main.cpp`, `src/`, `headers/` and `tests/`) is formatted with [clang-format](https://clang.llvm.org/docs/ClangFormat.html), configured in [.clang-format](.clang-format). The `format` job of the [CI workflow](.github/workflows/ci.yml) fails if a file is not formatted. Vendored code (`third_party/`) and golden files are left as they are.

CI uses clang-format 18, the version packaged for Ubuntu 24.04. Other versions may format differently; `pip install clang-format==18.1.3` installs this one on any system. To format the code, run in the project folder, in Bash (Git Bash on Windows):

```bash
git ls-files -z ':(glob)Main.cpp' ':(glob)src/*.cpp' ':(glob)headers/*.h' ':(glob)tests/*.cpp' ':(glob)tests/*.h' | xargs -0 clang-format -i
```

The commit that reformatted the whole code is listed in [.git-blame-ignore-revs](.git-blame-ignore-revs). To make `git blame` skip it, run once in your clone:

```bash
git config blame.ignoreRevsFile .git-blame-ignore-revs
```

# Contribution

Please read our [Contributing guidelines](./.github/CONTRIBUTING.md), and [Code of Conduct](CODE_OF_CONDUCT.md).

Feel free to create issues and Pull Requests for improving this project. For instance, you can support it extending this utility adding more programming languages options, requesting new features, and reporting bugs.
