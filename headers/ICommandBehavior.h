// ****************************************************************************
// File: ICommandBehavior.h
// Author: Sergio Ortiz Paz
// Created: Mon Feb  3 18:20:46 2020
// Description: Abstract class for command behavior
// ****************************************************************************
#ifndef ICOMMANDBEHAVIOR_H
#define ICOMMANDBEHAVIOR_H

#include <fstream>
#include <string>
#include <iostream>
#include <sstream>
#include "cnh_structs.h"
#include <cstdlib>
#include <vector>

#include "Helper.h"
#include "cnhengine.h"

class ICommandBehavior
{
    public:
    std::string fileName;
    std::string comment;
    std::string commentClosureOpt;
    std::string author;
    std::string dateOfCreation;
    std::string description;
    std::string dataPath;
    int year = 0;
    bool hasCopyRight = false;
    std::string copyRightHolder;
    std::vector<std::string> fileNames;
    std::string bunchExt;
    int numOfFiles = 0;
    CnhEngine engine;

    std::fstream startUsingFile();
    void CreateProlog();
    void CreateCommentHeader(int);
    void CreateMainTemplate();
    void WriteCodeNow();
    // Renders the template for fileName and writes the file, replacing any content.
    // Throws runtime_error if no template matches, rendering fails (no file is
    // created) or the file cannot be written (a partial file is removed).
    void WriteFile(bool unknownFile = false);
    // Returns true when fileName may be written: it does not exist, or the user agreed
    // to replace it. An empty answer and the end of the input both mean no. When the
    // answer is no, prints "skipped <file> (exists)" and returns false.
    bool ConfirmOverwrite();
    // Creates fileName with WriteFile, first asking about a comment header when its
    // type is unknown and askHeader is set. Prints "<file> created!" and returns
    // true on success; prints "cnh: <file>: <reason>" on stderr and returns false
    // on failure. Never throws for a per-file error.
    bool CreateOneFile(bool askHeader = true);
    // Replaces all the engine data with the values for fileName, so that nothing set for
    // a previous file is left: templates test optional values with exists().
    void loadArgsToCNHEngine();
    void RegisterDateOfCreation();

    std::string getLang(const std::string& filePath);
    void blowCommentByExtensions(const std::string& ext);
    void feed(const cnh::arguments& args);
    std::string nTimesThisString (const std::string& text, int times);
    std::string includeHeaderAttribute(const std::string& title, const std::string& text, int size);
    bool isSpecialChar(char);
    size_t getStringLength(const std::string&);
    // Returns the process exit code: 0 on success.
    virtual int CreateCode() = 0;
    virtual ~ICommandBehavior() {};
};


#endif