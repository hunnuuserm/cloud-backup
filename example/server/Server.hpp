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
            _server.listen("0.0.0.0", _server_port); // 必须绑定"0.0.0.0",绑定_server_ip(即特定地址)这里会失败，应该是云服务器的原因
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
            std::vector<SingleFileInfo> items;
            dataManager->GetAllInfo(items); // 访问数据管理模块，获得所有已备份文件信息
            std::string ret;
            ret += "<html><head><title>Download</title></head><body><h1>Download</ h1><table>";
            for (auto &e : items)
            {
                FileUtility file(e.real_path);
                ret += "<tr>";
                ret += ("<td><a href='" + e.url + "'>" + file.FileName() + "</a></td>");
                ret += ("<td align='right'>" + std::string(ctime(&e.m_time)) + "</td>");
                ret += ("<td align='right'>" + std::to_string(e.size / 1024) + "k</td>");
                ret += "</tr>";
            }
            ret += "</table></body></html>";
            res.body = ret;
            res.set_header("Content-Type", "text/html");
            res.status = 200;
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
            // 1.根据url从数据管理模块获取文件资源
            SingleFileInfo info;
            dataManager->GetAInfoByUrl(req.path, info);
            // 2.判断文件是否被压缩，如果是则解压
            if (info.pack_flag == true)
            {
                FileUtility file(info.pack_path);
                file.DeCompress(info.real_path);
                // 2.1解压后删除原压缩文件，并修改文件备份信息
                if (!file.Remove())
                {
                    std::cerr << "remove " << info.pack_path << "failed" << std::endl;
                    return;
                }
                info.pack_flag = false;
                // 2.2更新文件备份信息到数据管理模块，并持久化存储到文件
                dataManager->Update(info);
            }
            // 3.扫描文件，并判断req中有无范围请求
            FileUtility file(info.real_path);
            std::string body;
            bool isContinue = false;
            file.GetContent(body);
            if (req.has_header("If-Range"))
            {
                // 有范围请求,判断当前ETag与req中的ETag是否一致
                std::string old_tag = req.get_header_value("If-Range");
                if (old_tag == GetETag(info))
                    isContinue = true; // 当前ETag与req中的ETag是否一致，断点续传
            }
            if (isContinue)
            {
                res.body = body;
                res.status = 206;//区间请求的响应状态码是206，描述为Partial Content
                res.set_header("Content-Type", "application/octet-stream"); // 强制浏览器下载文件，而不是直接展示文件内容
                res.set_header("Accept-Ranges", "bytes");
                res.set_header("ETag", GetETag(info));
                return;
            }
            res.body = body;
            res.status = 200;
            res.set_header("Content-Type", "application/octet-stream"); // 强制浏览器下载文件，而不是直接展示文件内容
            res.set_header("Accept-Ranges", "bytes");
            res.set_header("ETag", GetETag(info));
        }
        static std::string GetETag(const SingleFileInfo &info)
        {
            // 这里设置ETag为 filename-size-m_time
            return FileUtility(info.real_path).FileName() + "-" +
                   std::to_string(info.size) + "-" +
                   std::to_string(info.m_time);
        }

    private:
        std::string _server_ip;
        int _server_port;
        httplib::Server _server;
        std::string _download_prefix;
    };
}