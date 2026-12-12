// **************************************************************************** 
// File: cnh_structs.h 
// Author: Sergio Ortiz Paz 
// Created: Wed Mar 18 00:19:58 2020 
// Description: Data structure to store args data 
// **************************************************************************** 

#ifndef CNH_STRUCTS_H
#define CNH_STRUCTS_H

#include <string>
#include <vector>

namespace cnh {

    struct arguments {
        
        std::string fileName;
        std::string author;
        std::string description;
        bool copyRight = false;
        std::string copyRightHolder; // custom copyright holder or line (--crs)
        std::vector<std::string> fileNames;
        std::string bunchExt;
        int numFiles = 0;
        bool optThis = false;
        bool optThese = false;
        bool optBunch = false;
    };

    arguments initForOptionThis(const std::string& fileName, const std::string& author, const std::string& desc, bool copyRight, const std::string& copyRightHolder = "");

    arguments initForOptionThese(const std::vector<std::string>& fileNames, const std::string& author, bool copyRight, const std::string& copyRightHolder = "");

    arguments initForOptionBunch(int numFiles, const std::string& bunchExt, const std::string& author, bool copyRight, const std::string& copyRightHolder = "");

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
        const std::string& copyRightHolder = "");

} // cnh namespace

#endif