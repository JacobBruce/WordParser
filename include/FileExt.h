#pragma once
#include <string>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <vector>
#include <assert.h>
#include "StringExt.h"

inline void HandleFatalError(std::string emsg)
{
	std::cerr << "ERROR: " << emsg << std::endl;
	exit(EXIT_FAILURE);
}

inline std::vector<std::string> ListFolders(std::string dirpath)
{
    std::vector<std::string> result;

    for (const auto& p : std::filesystem::directory_iterator(dirpath))
        if (p.is_directory()) result.push_back(p.path().string());
    return result;
}

inline std::vector<std::string> ListFiles(std::string dirpath)
{
    std::vector<std::string> result;

    for (const auto& entry : std::filesystem::directory_iterator(dirpath))
        if (!entry.is_directory()) result.push_back(entry.path().string());

    return result;
}

inline std::vector<std::string> ListAllFiles(std::string dirpath)
{
    std::vector<std::string> result;

    for (const auto& entry : std::filesystem::recursive_directory_iterator(dirpath))
        if (!entry.is_directory()) result.push_back(entry.path().string());

    return result;
}

inline bool CreateDir(const std::string dirpath)
{
	// create_directories handles nested folders
	return std::filesystem::create_directories(dirpath);
}

inline bool DirExists(const std::string dirpath) {
	return (std::filesystem::exists(dirpath) && std::filesystem::is_directory(dirpath));
}

inline bool FileExists(const std::string filepath) {
    return std::filesystem::exists(filepath);
}

inline std::uintmax_t FileSize(const std::string filepath) {
    return std::filesystem::file_size(filepath);
}

inline std::string ParentPath(const std::string filepath) {
    return std::filesystem::path(filepath).parent_path().string();
}

inline std::string FileName(const std::string filepath) {
    return std::filesystem::path(filepath).filename().string();
}

inline std::string ReadFileStr(const std::string filepath)
{
    std::string fileStr;

	try {
        std::ifstream sourceFile(filepath);
        fileStr.assign(std::istreambuf_iterator<char>(sourceFile),
                              std::istreambuf_iterator<char>());
	} catch (...) {
        HandleFatalError("Couldn't read file: " + filepath);
	}

    return fileStr;
}

inline void WriteFileStr(const std::string filepath, const std::string str, bool append=false)
{
	std::ofstream destFile;

	try {
        if (append) {
            destFile.open(filepath, std::ios_base::app);
        } else {
            destFile.open(filepath);
        }

        if (destFile.is_open()) {
            destFile << str;
        } else {
            HandleFatalError("Couldn't create file: " + filepath);
        }
	} catch (...) {
        HandleFatalError("Couldn't write file: " + filepath);
	}

	destFile.close();
}

inline std::vector<std::string> ReadFileLines(const std::string filepath)
{
    std::ifstream ifs(filepath);
    std::vector<std::string> result;

	try {
        if (ifs.is_open()) {
            while (!ifs.eof()) {
                std::string line;
                std::getline(ifs, line);
                result.push_back(line);
            }

            ifs.close();
        } else {
            HandleFatalError("Couldn't open file: " + filepath);
        }
	} catch (...) {
        HandleFatalError("Couldn't read file: " + filepath);
	}

	return result;
}

inline void LoadConfigFile(std::string filepath, std::unordered_map<std::string,std::string>& str_map)
{
	std::ifstream configFile(filepath);
	std::string line, key, data;
	size_t bpos;

	try {
        if (configFile.is_open()) {

            while (!configFile.eof()) {
                std::getline(configFile, line);
                if (line.empty() || line[0] == '#') continue;
                bpos = line.find("=");
                if (bpos == std::string::npos) continue;
                key = line.substr(0, bpos);
                data = line.substr(bpos+1);
                str_map[key] = data;
            }

            configFile.close();

        } else {
            HandleFatalError("Couldn't open config file: " + filepath);
        }
	} catch (...) {
        HandleFatalError("Couldn't read config file: " + filepath);
	}
}

inline void SaveConfigFile(std::string filepath, const std::unordered_map<std::string,std::string>& str_map)
{
	std::ofstream configFile(filepath);

	try {
        if (configFile.is_open()) {

            for (const auto& entry : str_map)
				configFile << entry.first << "=" << entry.second << std::endl;

            configFile.close();

        } else {
            HandleFatalError("Couldn't create config file: " + filepath);
        }
	} catch (...) {
        HandleFatalError("Couldn't write config file: " + filepath);
	}
}

inline size_t CountStrInFile(const std::string& filepath, const std::string& str)
{
    std::ifstream fileStream(filepath);
	std::string word;
	uint32_t result = 0;

	try {
        if (fileStream.is_open()) {
            while (fileStream >> word)
                if (word == str) result++;
        } else {
            HandleFatalError("Couldn't open file: " + filepath);
        }
	} catch(...) {
        HandleFatalError("Couldn't read file: " + filepath);
	}

	return result;
}

inline void SplitTextFile(const std::string& filename, const std::string& sep,
                          std::vector<std::string>& dest, size_t min_chunk_len=2)
{
	std::string word(sep.length(), 0);
	std::string textChunk;
	size_t startIndex = 0;
	size_t endIndex = 0;

    FILE* pFile = nullptr;
    errno_t err = fopen_s(&pFile, filename.c_str(), "rb");
    if (err != 0 || pFile == nullptr) HandleFatalError("failed to open "+filename);

    while (fread(word.data(), 1, sep.size(), pFile) == sep.length())
    {
        if (word == sep) {

            if (endIndex > startIndex) {
                fseek(pFile, startIndex, SEEK_SET);
                textChunk.resize(endIndex-startIndex);
                fread(textChunk.data(), 1, textChunk.size(), pFile);
                if (textChunk.length() >= min_chunk_len) dest.emplace_back(textChunk);
                startIndex = endIndex + sep.length();
                endIndex = startIndex;
            } else {
                endIndex++;
                fseek(pFile, endIndex, SEEK_SET);
            }

        } else {
            endIndex++;
            fseek(pFile, endIndex, SEEK_SET);
        }
    }

    if (dest.empty()) {
        dest.emplace_back(ReadFileStr(filename));
    } else if (endIndex > startIndex) {
        size_t chunkLen = FileSize(filename) - startIndex;
        if (chunkLen > min_chunk_len) {
            fseek(pFile, startIndex, SEEK_SET);
            textChunk.resize(chunkLen);
            fread(textChunk.data(), 1, textChunk.size(), pFile);
            dest.emplace_back(textChunk);
        }
    }

    fclose(pFile);
}
