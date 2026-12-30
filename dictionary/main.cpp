#include "Dictionary.h"
#include <cstring>
#include <iostream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

using namespace std;

bool enableUtf8Console()
{
#ifdef _WIN32
    const HANDLE inputHandle = GetStdHandle(STD_INPUT_HANDLE);
    const HANDLE outputHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;

    if (inputHandle != INVALID_HANDLE_VALUE && GetConsoleMode(inputHandle, &mode) &&
        !SetConsoleCP(CP_UTF8))
        return false;
    if (outputHandle != INVALID_HANDLE_VALUE && GetConsoleMode(outputHandle, &mode) &&
        !SetConsoleOutputCP(CP_UTF8))
        return false;
#endif
    return true;
}

bool isInteractiveTerminal()
{
#ifdef _WIN32
    DWORD mode = 0;
    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) &&
           GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode);
#else
    return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
#endif
}

bool clearConsole()
{
#ifdef _WIN32
    const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (output == INVALID_HANDLE_VALUE || !GetConsoleScreenBufferInfo(output, &info))
        return false;

    const COORD home = {0, 0};
    const DWORD cellCount = static_cast<DWORD>(info.dwSize.X) * info.dwSize.Y;
    DWORD written = 0;
    if (!FillConsoleOutputCharacterW(output, L' ', cellCount, home, &written) ||
        !FillConsoleOutputAttribute(output, info.wAttributes, cellCount, home, &written) ||
        !SetConsoleCursorPosition(output, home))
        return false;
    return true;
#else
    cout << "\x1b[2J\x1b[H";
    cout.flush();
    return static_cast<bool>(cout);
#endif
}

void showMenu(const string &status)
{
    cout << "        英汉词典系统\n"
         << "       English Dictionary\n"
         << "          Version 1.0\n"
         << "==============================\n"
         << "1. 添加单词\n"
         << "2. 删除单词\n"
         << "3. 查询单词\n"
         << "4. 修改释义\n"
         << "5. 展示词典\n"
         << "6. 导入词典\n"
         << "7. 保存词典\n"
         << "8. 合并词典\n"
         << "0. 退出系统\n"
         << "==============================\n";
    if (!status.empty())
        cout << status << '\n';
    cout << "请输入您的选择：";
}

bool readText(char *buffer, streamsize size, string &status)
{
    if (!cin.getline(buffer, size))
    {
        if (!cin.eof())
        {
            cin.clear();
            cin.ignore(10000, '\n');
            status = "输入过长，请重试。";
        }
        return false;
    }
    if (strspn(buffer, " \t") == strlen(buffer))
    {
        status = "输入不能为空。";
        return false;
    }
    status.clear();
    return true;
}

// 整行读取，允许空格，也可以直接粘贴 Windows 复制的带引号路径。
bool readPath(char *path, streamsize size, string &status)
{
    cout << "请输入文件路径（含文件名）：";
    if (!readText(path, size, status))
        return false;

    size_t len = strlen(path);
    if (len >= 2 && (path[0] == '"' || path[0] == '\'') && path[len - 1] == path[0])
    {
        memmove(path, path + 1, len - 2);
        path[len - 2] = '\0';
    }
    if (path[0] == '\0')
    {
        status = "路径不能为空。";
        return false;
    }
    return true;
}

int main()
{
    if (!enableUtf8Console())
    {
        cerr << "Unable to configure the console for UTF-8.\n";
        return 1;
    }

    Dictionary dict;
    int choice;
    Word word;
    Meaning meaning;
    string status;
    char filePath[4096];
    const bool interactive = isInteractiveTerminal();

    while (true)
    {
        if (interactive && !clearConsole())
            status = "终端刷新失败，继续显示菜单。";
        showMenu(status);
        char input[32];
        if (!readText(input, sizeof(input), status))
        {
            if (cin.eof())
                return 0;
            continue;
        }
        if (input[1] != '\0' || input[0] < '0' || input[0] > '8')
        {
            status = "无效选项，请重新输入。";
            continue;
        }
        choice = input[0] - '0';
        switch (choice)
        {
        case 1:
            cout << "请输入要添加的英文单词：";
            if (!readText(word.text, sizeof(word.text), status))
                break;
            cout << "请输入中文释义：";
            if (!readText(meaning.text, sizeof(meaning.text), status))
                break;
            status = dict.addWord(word, meaning) ? "添加成功。" : "单词已存在。";
            break;
        case 2:
            cout << "请输入要删除的英文单词：";
            if (!readText(word.text, sizeof(word.text), status))
                break;
            status = dict.deleteWord(word) ? "删除成功。" : "单词不存在。";
            break;
        case 3:
            cout << "请输入要查询的英文单词：";
            if (!readText(word.text, sizeof(word.text), status))
                break;
            status = dict.searchWord(word, meaning)
                         ? string("查询结果：") + meaning.text
                         : "单词不存在。";
            break;
        case 4:
            cout << "请输入要修改的英文单词：";
            if (!readText(word.text, sizeof(word.text), status))
                break;
            if (!dict.searchWord(word, meaning))
            {
                status = "单词不存在。";
                break;
            }
            cout << "当前释义：" << meaning.text << '\n';
            cout << "请输入新的中文释义：";
            if (!readText(meaning.text, sizeof(meaning.text), status))
                break;
            status = dict.updateWord(word, meaning) ? "修改成功。" : "单词不存在。";
            break;
        case 5:
            dict.showWords();
            cout << "词条总数：" << dict.getSize() << '\n';
            status = "展示完成。";
            if (interactive)
            {
                cout << "\n按回车返回主菜单...";
                string pause;
                if (!getline(cin, pause))
                    return 0;
            }
            break;
        case 6:
            if (!readPath(filePath, sizeof(filePath), status))
                break;
            status = dict.loadFile(filePath) ? "导入成功！" : "导入失败！";
            break;
        case 7:
            if (!readPath(filePath, sizeof(filePath), status))
                break;
            if (dict.getSize() == 0)
                cout << "当前词典为空。";
            cout << "保存到 " << filePath << "（同名文件会被覆盖），确认保存？(y/n)：";
            if (!readText(input, sizeof(input), status))
                break;
            if (input[1] != '\0' || (input[0] != 'y' && input[0] != 'Y'))
            {
                status = "已取消保存。";
                break;
            }
            status = dict.saveFile(filePath) ? "保存成功！" : "保存失败！";
            break;
        case 8:
        {
            if (!readPath(filePath, sizeof(filePath), status))
                break;
            Dictionary other;
            if (!other.loadFile(filePath))
            {
                status = "导入失败！";
                break;
            }
            dict.mergeDictionary(other);
            status = "合并完成；第一词典词条总数：" + to_string(dict.getSize()) +
                     "，第二词典词条总数：" + to_string(other.getSize());
        }
        break;
        case 0:
            cout << "退出系统。\n";
            return 0;
        }
    }
}