// ****************************************************************************
// File: LegacyGenerator.h
// Author: Sergio Ortiz Paz
// Created: Mon Dec 28 2026
// Description: The generator cnh used before templates/, which reads extdata/
// ****************************************************************************
#ifndef LEGACYGENERATOR_H
#define LEGACYGENERATOR_H

#include <cstddef>
#include <fstream>
#include <string>

// Frozen: no cnh command uses it, but it is kept, with its tests, as it was in
// ICommandBehavior (CNH-9, decision Q7). New code uses cnh::FileCreator.
class LegacyGenerator {
public:
    std::string fileName;
    std::string comment;
    std::string commentClosureOpt;
    std::string author;
    std::string dateOfCreation;
    std::string description;
    int year = 0;
    bool hasCopyRight = false;

    std::fstream startUsingFile();
    void CreateProlog();
    void CreateCommentHeader(int);
    void CreateMainTemplate();
    void WriteCodeNow();
    void RegisterDateOfCreation();

    std::string getLang(const std::string& filePath);
    void blowCommentByExtensions(const std::string& ext);
    std::string nTimesThisString(const std::string& text, int times);
    std::string includeHeaderAttribute(const std::string& title, const std::string& text, int size);
    bool isSpecialChar(char);
    size_t getStringLength(const std::string&);
};

#endif
