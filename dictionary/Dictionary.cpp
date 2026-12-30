#include <cstdio>
#include "Dictionary.h"
#include <iostream>
#include <iomanip>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// Windows 的窄字符文件名取决于系统代码页，因此将输入的 UTF-8 路径转为宽字符。
static FILE *openFile(const char *path, const char *mode)
{
#ifdef _WIN32
    wchar_t widePath[4096];
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, widePath, 4096))
        return nullptr;
    return _wfopen(widePath, mode[0] == 'r' ? L"r" : L"w");
#else
    return std::fopen(path, mode);
#endif
}

bool Dictionary::addWord(const Word &word, const Meaning &meaning)
{
    return words.insert({word, meaning}).second;
}
bool Dictionary::deleteWord(const Word &word)
{
    return words.erase(word);
}
bool Dictionary::searchWord(const Word &word, Meaning &meaning) const
{
    auto it = words.find(word);
    if (it == words.end())
        return false;
    meaning = it->second;
    return true;
}
bool Dictionary::updateWord(const Word &word, const Meaning &meaning)
{
    auto it = words.find(word);
    if (it == words.end())
        return false;
    it->second = meaning;
    return true;
}
void Dictionary::showWords() const
{
    if (words.empty())
        std::cout << "词典为空！" << "\n";
    for (auto it = words.begin(); it != words.end(); ++it)
    {
        std::cout << std::left << std::setw(20) << it->first.text << it->second.text << "\n";
    }
}
std::size_t Dictionary::getSize() const
{
    return words.size();
}
bool Dictionary::loadFile(const char *filename)
{
    FILE *fp = openFile(filename, "r");
    if (fp == nullptr)
        return false;
    char buffer[512];
    while (std::fgets(buffer, sizeof(buffer), fp) != nullptr)
    {
        char *tab = std::strchr(buffer, '\t');
        if (tab == nullptr)
            continue;
        *tab = '\0';
        char *meaningText = tab + 1;
        std::size_t meaningLen = std::strcspn(meaningText, "\r\n");
        meaningText[meaningLen] = '\0';
        Word word;
        Meaning meaning;
        std::size_t wordLen = std::strlen(buffer);
        if (wordLen == 0 || wordLen >= sizeof(word.text) || meaningLen == 0 || meaningLen >= sizeof(meaning.text))
            continue;
        std::memmove(word.text, buffer, wordLen + 1);
        std::memmove(meaning.text, meaningText, meaningLen + 1);
        addWord(word, meaning);
    }
    bool success = std::ferror(fp) == 0;
    int closeResult = std::fclose(fp);
    return success && closeResult == 0;
}
bool Dictionary::saveFile(const char *filename) const
{
    FILE *fp = openFile(filename, "w");
    if (fp == nullptr)
        return false;
    bool success = true;
    for (auto it = words.begin(); it != words.end(); ++it)
        if (std::fprintf(fp, "%s\t%s\n", it->first.text, it->second.text) < 0)
            success = false;
    int closeResult = fclose(fp);
    return success && closeResult == 0;
}
void Dictionary::mergeDictionary(Dictionary &other)
{
    words.merge(other.words);
}