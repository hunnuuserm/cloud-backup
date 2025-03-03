#pragma once
#include "Utility.hpp"
#include <string>
#include <mutex>
#include <json/json.h>

#define CONFIG_FILE "./CloudBackup.conf"

namespace CloudBackup
{
    class Config
    {
    public:
        static Config *GetInstance()
        {
            if (_instance == nullptr)
            {
                _mutex.lock();
                if (_instance == nullptr)
                {
                    _instance = new Config();
                }
                _mutex.unlock();
            }
            return _instance;
        }

    public:
        int GetHotTime()
        {
            return _hot_time;
        }
        int GetServerPort()
        {
            return _server_port;
        }
        std::string GetServerIp()
        {
            return _server_ip;
        }
        std::string GetDownloadPrefix()
        {
            return _download_prefix;
        }
        std::string GetPackFileSuffix()
        {
            return _packfile_suffix;
        }
        std::string GetPackDir()
        {
            return _pack_dir;
        }
        std::string GetBackDir()
        {
            return _back_dir;
        }
        std::string GetManageFile()
        {
            return _manage_file;
        }
        std::string GetFragmentDir()
        {
            return _fragment_dir;
        }

    private:
        Config()
        {
            // 构造时加载配置文件里的信息(配置文件里的格式是json格式)
            FileUtility conf_file(CONFIG_FILE);
            std::string conf;
            if (conf_file.GetContent(conf) == false)
            {
                std::cerr << "loading config file failed" << std::endl;
                exit(-1);
            }
            Json::Value root;
            if (JsonUtility::Deserialize(conf, root) == false)
            {
                std::cerr << "config file Deserializing failed" << std::endl;
                exit(-2);
            }
            _hot_time = root["hot_time"].asInt();
            _server_ip = root["server_ip"].asString();
            _server_port = root["server_port"].asInt();
            _back_dir = root["back_dir"].asString();
            _pack_dir = root["pack_dir"].asString();
            _packfile_suffix = root["packfile_suffix"].asString();
            _download_prefix = root["download_prefix"].asString();
            _manage_file = root["manage_file"].asString();
            _fragment_dir = root["fragment_dir"].asString();
        }
        ~Config()
        {
        }

    private:
        int _hot_time;
        std::string _server_ip;
        int _server_port;
        std::string _back_dir;
        std::string _pack_dir;
        std::string _packfile_suffix;
        std::string _download_prefix;
        std::string _manage_file;
        std::string _fragment_dir;

    private:
        static Config *_instance;
        static std::mutex _mutex;
    };
    Config *Config::_instance = nullptr;
    std::mutex Config::_mutex;

}