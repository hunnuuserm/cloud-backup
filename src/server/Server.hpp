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
            _server.Post("/uploadBigFile", UpLoad);
            std::string download_url = Config::GetInstance()->GetDownloadPrefix() + "(.*)";
            _server.Get(download_url, DownLoad);
        }
        static void ListShow(const httplib::Request &req, httplib::Response &rsp)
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
            rsp.body = ret;
            rsp.set_header("Content-Type", "text/html");
            rsp.status = 200;
        }
        static void UpLoad(const httplib::Request &req, httplib::Response &rsp)
        {
            auto ret = req.has_file("file"); // 判断有没有上传的文件区域
            if (ret == false)
            {
                rsp.status = 403;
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
            rsp.status = 200;
        }
        static void UploadBigFile(const httplib::Request &req, httplib::Response &rsp)
        {
            auto items = req.get_file_value("file_chunk");                     // 获取文件分片
            std::string filename = req.get_param_value("filename");            // 获取文件名
            int chunk_index = std::stoi(req.get_param_value("chunk_index"));   // 当前分片索引
            int total_chunks = std::stoi(req.get_param_value("total_chunks")); // 总分片数

            std::string temp_file = Config::GetInstance()->GetFragmentDir() + filename + ".part" + std::to_string(chunk_index);

            // 线程安全地写入文件
            {
                std::lock_guard<std::mutex> lock(file_mutex);
                std::ofstream ofs(temp_file, std::ios::binary);
                if (!ofs)
                {
                    rsp.status = 500;
                    rsp.set_content("Failed to open temp file for writing.", "text/plain");
                    return;
                }
                ofs.write(items.content.c_str(), items.content.size());
            }

            // 记录该分片已上传
            upload_progrsps[filename][chunk_index] = true;

            // 检查所有分片是否上传完毕
            if (upload_progrsps[filename].size() == total_chunks)
            {
                std::string final_file = Config::GetInstance()->GetBackDir() + filename;
                std::ofstream ofs(final_file, std::ios::binary);
                if (!ofs)
                {
                    rsp.status = 500;
                    rsp.set_content("Failed to create final file.", "text/plain");
                    return;
                }

                for (int i = 0; i < total_chunks; ++i)
                {
                    std::string part_file = Config::GetInstance()->GetFragmentDir() + filename + ".part" + std::to_string(i);
                    std::ifstream ifs(part_file, std::ios::binary);
                    if (!ifs)
                    {
                        rsp.status = 500;
                        rsp.set_content("Missing some chunks.", "text/plain");
                        return;
                    }
                    ofs << ifs.rdbuf();             // 逐个拼接分片
                    std::remove(part_file.c_str()); // 删除分片文件
                }
                upload_progrsps.erase(filename); // 清除记录
            }

            rsp.set_content("Chunk uploaded successfully.", "text/plain");
        }
        static void DownLoad(const httplib::Request &req, httplib::Response &rsp)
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
                rsp.body = body;
                rsp.status = 206;                                           // 区间请求的响应状态码是206，描述为Partial Content
                rsp.set_header("Content-Type", "application/octet-stream"); // 强制浏览器下载文件，而不是直接展示文件内容
                rsp.set_header("Accept-Ranges", "bytes");
                rsp.set_header("ETag", GetETag(info));
                return;
            }
            rsp.body = body;
            rsp.status = 200;
            rsp.set_header("Content-Type", "application/octet-stream"); // 强制浏览器下载文件，而不是直接展示文件内容
            rsp.set_header("Accept-Ranges", "bytes");
            rsp.set_header("ETag", GetETag(info));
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

        // 确保多线程访问文件时的安全
        static std::mutex file_mutex;

        // 存储每个文件的分片进度
        static std::unordered_map<std::string, std::unordered_map<int, bool>> upload_progrsps;
    };
}