// **************************************************************************** 
// File: cnh_structs.cpp 
// Author: Sergio Ortiz Paz 
// Created: Wed Mar 18 15:00:14 2020 
// Description: Implement arguments structure 
// **************************************************************************** 


#include "../headers/cnh_structs.h"

namespace cnh {

    arguments initForOptionThis(const std::string& fileName, const std::string& author, const std::string& desc, bool copyRight, const std::string& copyRightHolder) {
        arguments ar;
        ar.fileName = fileName;
        ar.author = author;
        ar.description = desc;
        ar.copyRight = copyRight;
        ar.copyRightHolder = copyRightHolder;
        ar.optThis = true;
        return ar;
    }

    arguments initForOptionThese(const std::vector<std::string>& fileNames, const std::string& author, bool copyRight, const std::string& copyRightHolder) {
        arguments ar;
        ar.author = author;
        ar.fileNames = fileNames;
        ar.copyRight = copyRight;
        ar.copyRightHolder = copyRightHolder;
        ar.optThese = true;
        return ar;
    }

    arguments initForOptionBunch(int numFiles, const std::string& bunchExt, const std::string& author, bool copyRight, const std::string& copyRightHolder)  {
        arguments ar;
        ar.author = author;
        ar.copyRight = copyRight;
        ar.copyRightHolder = copyRightHolder;
        ar.numFiles = numFiles;
        ar.bunchExt = bunchExt;
        ar.optBunch = true;
        return ar;
    }

    arguments init(
        const std::string& fileName, 
        const std::string& author, 
        const std::string& desc, 
        bool copyRight,
        const std::vector<std::string>& fileNames,
        const std::string& bunchExt, 
        int numFiles, 
        bool optThis, 
        bool optThese,
        bool optBunch,
        const std::string& copyRightHolder)  {

            arguments ar;
            ar.fileName = fileName;
            ar.author = author;
            ar.description = desc;
            ar.copyRight = copyRight;
            ar.copyRightHolder = copyRightHolder;
            ar.fileNames = fileNames;
            ar.bunchExt = bunchExt;
            ar.numFiles = numFiles;
            ar.optThis = optThis;
            ar.optThese = optThese;
            ar.optBunch = optBunch;
            return ar;
        }
}

