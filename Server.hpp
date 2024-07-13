#pragma once
#include "httplib.h"
#include "Config.hpp"
#include "Data.hpp"
#include <string>

extern CloudBackup::DataManager *dataManager;

namespace CloudBackup
{
    class Server
    {
    public:
        Server()
        {
            _server_ip = Config::GetInstance()->GetServerIp();
            _server_port = Config::GetInstance()->GetServerPort();
            _download_prefix = Config::GetInstance()->GetDownloadPrefix();
            Register();
        }
        ~Server()
        {
        }
        void RunModel()
        {
            std::cout << "void RunModel()1" << std::endl;
            _server.listen(_server_ip.c_str(), _server_port);
            std::cout << "void RunModel()2" << std::endl;
        }
        void Register()
        {
            _server.Get("/", ListShow);
            _server.Get("/listshow", ListShow);
            _server.Post("/upload", UpLoad);
            std::string download_url = Config::GetInstance()->GetDownloadPrefix() + "(.*)";
            _server.Get(download_url, DownLoad);
        }
        static void ListShow(const httplib::Request &req, httplib::Response &res)
        {
        }
        static void UpLoad(const httplib::Request &req, httplib::Response &res)
        {
            auto ret = req.has_file("file"); // 判断有没有上传的文件区域
            if (ret == false)
            {
                res.status = 403;
                return;
            }
            const auto &file = req.get_file_value("file"); // 获取客户端发来的文件
            // file.filename -文件名称
            // file.content -文件数据

            // 创建文件并写入内容
            std::string real_path = Config::GetInstance()->GetBackDir() + FileUtility(file.filename).FileName(); // FileUtility(file.filename).FileName()是为了只获取文件名
            FileUtility fu(real_path);
            fu.SetContent(file.content);

            // 将文件信息加入信息管理模块
            SingleFileInfo info(real_path);
            dataManager->Insert(info);

            // 构建http响应
            res.status = 200;
        }
        static void DownLoad(const httplib::Request &req, httplib::Response &res)
        {
        }

    private:
        std::string _server_ip;
        int _server_port;
        httplib::Server _server;
        std::string _download_prefix;
    };
}