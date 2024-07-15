#pragma once
#define _SILENCE_EXPERIMENTAL_FILESYSTEM_DEPRECATION_WARNING
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <memory>
#include <experimental/filesystem> //C++14写法
// #include <filesystem> C++17以后，可以直接使用std::filesystem
#include <sys/types.h>
#include <sys/stat.h>

namespace CloudBackup
{
    class FileUtility
    {
    public:
        FileUtility(const std::string& filename)
            : _filename(filename)
        {
        }

    public:
        size_t FileSize()
        {
            struct stat statbuf;
            if (stat(_filename.c_str(), &statbuf) < 0)
            {
                std::cerr << "stat call error" << std::endl;
                return -1;
            }
            return statbuf.st_size;
        }
        time_t LastAccessTime()
        {
            struct stat statbuf;
            if (stat(_filename.c_str(), &statbuf) < 0)
            {
                std::cerr << "stat call error" << std::endl;
                return -1;
            }
            return statbuf.st_atime;
        }
        time_t LastModifyTime()
        {
            struct stat statbuf;
            if (stat(_filename.c_str(), &statbuf) < 0)
            {
                std::cerr << "stat call error" << std::endl;
                return -1;
            }
            return statbuf.st_mtime;
        }
        std::string FileName()
        {
            size_t pos = _filename.rfind('\\');
            if (pos == std::string::npos)
                return _filename;

            return _filename.substr(pos + 1);
        }
        bool GetContent(std::string& buffer)
        {
            return GetPosLen(buffer, 0, this->FileSize());
        }
        bool GetPosLen(std::string& buffer, size_t pos, size_t len)
        {
            if (pos + len > this->FileSize())
            {
                std::cerr << "GetPosLen failed, pos + len > _filename.size()" << std::endl;
                return false;
            }

            std::ifstream ifs;
            ifs.open(_filename, std::ios::binary);
            if (!ifs.is_open())
            {
                std::cerr << "GetPosLen open failed" << std::endl;
                return false;
            }
            ifs.seekg(pos, std::ios::beg);
            buffer.resize(len);
            ifs.read(&buffer[0], len);
            if (!ifs.good())
            {
                std::cerr << "GetPosLen read failed" << std::endl;
                ifs.close();
                return false;
            }
            ifs.close();
            return true;
        }
        bool SetContent(const std::string& content)
        {
            std::ofstream ofs;
            ofs.open(_filename, std::ios::binary);
            if (!ofs.is_open())
            {
                std::cerr << "SetContent open failed" << std::endl;
                return false;
            }
            ofs.write(content.c_str(), content.size());
            if (!ofs.good())
            {
                std::cerr << "SetContent write failed" << std::endl;
                ofs.close();
                return false;
            }
            ofs.close();
            return true;
        }
        bool Exists() // 判断文件是否存在
        {
            // std::cout << "bool Exists():," << std::experimental::filesystem::exists(_filename) << std::endl;
            // std::cout << "filename: " << _filename << std::endl;
            return std::experimental::filesystem::exists(_filename);
        }
        bool CreateDirectory()
        {
            // std::cout << "bool CreateDirectory()1" << std::endl;
            if (this->Exists())
                return true;
            // std::cout << "bool CreateDirectory()2" << std::endl;
            return std::experimental::filesystem::create_directories(_filename);
        }
        bool ScanDirectories(std::vector<std::string>& items) // 扫描目录中的文件放在items
        {
            if (!Exists())
                CreateDirectory();

            namespace fs = std::experimental::filesystem;
            for (auto& iter : (fs::directory_iterator(_filename)))
            {
                if (fs::is_directory(iter))
                    continue;

                items.push_back(fs::path(iter).relative_path().string());
            }
            return true;
        }
        bool Remove()
        {
            return remove(_filename.c_str()) == 0;
        }
        bool Open()
        {
            std::ofstream ofs;
            ofs.open(_filename, std::ios::binary);
            return true;
        }
    private:
        std::string _filename;
    };
}