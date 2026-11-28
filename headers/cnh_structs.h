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
        bool copyRight;
        std::string copyRightHolder; // custom copyright holder or line (--crs)
        std::vector<std::string> fileNames;
        std::string bunchExt;
        int numFiles;
        bool optThis;
        bool optThese;
        bool optBunch;

        arguments();
        
    };

    arguments initForOptionThis(std::string fileName, std::string author, std::string desc, bool copyRight, std::string copyRightHolder = "");

    arguments initForOptionThese(std::vector<std::string> fileNames, std::string author, bool copyRight, std::string copyRightHolder = "");

    arguments initForOptionBunch(int numFiles, std::string bunchExt, std::string author, bool copyRight, std::string copyRightHolder = "");

    arguments init(
        std::string fileName, 
        std::string author, 
        std::string desc, 
        bool copyRight,
        std::vector<std::string> fileNames,
        std::string bunchExt, 
        int numFiles, 
        bool optThis, 
        bool optThese,
        bool optBunch,
        std::string copyRightHolder = "");

} // cnh namespace

#endif