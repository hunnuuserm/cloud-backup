#pragma once
#include "bundle.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <memory>
#include <experimental/filesystem> //C++14写法
// #include <filesystem> C++17以后，可以直接使用std::filesystem
#include <json/json.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

namespace CloudBackup
{
    class FileUtility
    {
    public:
        FileUtility(const std::string &filename)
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
            size_t pos = _filename.rfind('/');
            if (pos == std::string::npos)
                return _filename;

            return _filename.substr(pos + 1);
        }
        bool GetContent(std::string &buffer)
        {
            return GetPosLen(buffer, 0, this->FileSize());
        }
        bool GetPosLen(std::string &buffer, size_t pos, size_t len)
        {
            if (pos + len > this->FileSize()) // 要读取的内容长度超出当前文件长度，直接读取失败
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
            ifs.read(&buffer[0], len); // 直接取string buffer[0]的位置操作，不用string的接口
            if (!ifs.good())
            {
                std::cerr << "GetPosLen read failed" << std::endl;
                ifs.close();
                return false;
            }
            ifs.close();
            return true;
        }
        bool SetContent(const std::string &content)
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
        bool Compress(const std::string &packname)
        {
            // 1.获取当前文件内容
            std::string content;
            if (this->GetContent(content) == false)
            {
                std::cerr << "Compress call: GetContent failed" << std::endl;
                return false;
            }
            // 2.压缩文件内容
            std::string packed = bundle::pack(bundle::LZIP, content);
            // 3.把压缩后的内容写入新文件，形成压缩文件
            // 3.1写法一:
            // std::ofstream ofs;
            // ofs.open(packname, std::ios::binary);
            // if (!ofs.is_open())
            // {
            //     std::cerr << "Compress call: open file failed" << std::endl;
            //     return false;
            // }
            // ofs.write(packed.c_str(), packed.size());
            // if (!ofs.good())
            // {
            //     std::cerr << "Compress call: write failed" << std::endl;
            //     ofs.close();
            //     return false;
            // }
            // ofs.close();
            // 3.2写法二:
            FileUtility file(packname);
            if (file.SetContent(packed) == false)
            {
                std::cerr << "Compress call: 3.2 SetContent failed" << std::endl;
                return false;
            }
            return true;
        }
        bool DeCompress(const std::string &filename)
        {
            // 1.把当前压缩文件的内容读取出来
            std::string content;
            if (this->GetContent(content) == false)
            {
                std::cerr << "DeCompress call: GetContent failed" << std::endl;
                return false;
            }
            // 2.解压
            std::string unpacked = bundle::unpack(content);
            // 3.把解压后的内容放入新的文件
            // 3.1写法一:
            // std::ofstream ofs;
            // ofs.open(filename, std::ios::binary);
            // if (!ofs.is_open())
            // {
            //     std::cerr << "Compress call: open file failed" << std::endl;
            //     return false;
            // }
            // ofs.write(unpacked.c_str(), unpacked.size());
            // if (!ofs.good())
            // {
            //     std::cerr << "Compress call: write failed" << std::endl;
            //     ofs.close();
            //     return false;
            // }
            // ofs.close();
            // 3.2写法二:
            FileUtility file(filename);
            if (file.SetContent(unpacked) == false)
            {
                std::cerr << "DeCompress call: 3.2 SetContent failed" << std::endl;
                return false;
            }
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
        bool ScanDirectories(std::vector<std::string> &items) // 扫描目录中所有的文件放在items中
        {
            namespace fs = std::experimental::filesystem;
            for (auto &iter : (fs::directory_iterator(_filename)))
            {
                if (fs::is_directory(iter)) // 是目录的话不放入items
                    continue;

                items.push_back(fs::path(iter).relative_path().string());
            }
            return true;
        }
        bool Remove()
        {
            return remove(_filename.c_str()) == 0;
        }

    private:
        std::string _filename;
    };

    class JsonUtility
    {
    public:
        static bool Serialize(const Json::Value &root, std::string &str)
        {
            Json::StreamWriterBuilder builder;
            std::unique_ptr<Json::StreamWriter> writer(builder.newStreamWriter());
            std::ostringstream oss;
            if (writer->write(root, &oss) != 0)
            {
                std::cerr << "Json Serialize call: write failed" << std::endl;
                return false;
            }
            str = oss.str();
            return true;
        }
        static bool Deserialize(const std::string &str, Json::Value &root)
        {
            Json::CharReaderBuilder builder;
            std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
            std::string errs;
            if (reader->parse(str.c_str(), str.c_str() + str.size(), &root, &errs) == false)
            {
                std::cerr << "Json Deserialize call: parse failed." << errs << std::endl;
                return false;
            }
            return true;
        }

    private:
    };
}