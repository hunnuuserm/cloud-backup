#pragma once
#include "Utility.hpp"
#include "Config.hpp"
#include <string>
#include <vector>
#include <unordered_map>
#include <pthread.h>
#include <json/json.h>

namespace CloudBackup
{
    struct SingleFileInfo
    {
        size_t size;
        time_t a_time;
        time_t m_time;
        bool pack_flag;
        std::string real_path;
        std::string pack_path;
        std::string url;

        SingleFileInfo() {}
        SingleFileInfo(const std::string &realpath)
        {
            FileUtility file(realpath);
            if (!file.Exists())
            {
                std::cerr << "SingleFileInfo() call: no such file: " << realpath << std::endl;
                return;
            }
            Config *config = Config::GetInstance();
            this->pack_flag = false;
            this->size = file.FileSize();
            this->a_time = file.LastAccessTime();
            this->m_time = file.LastModifyTime();
            this->real_path = realpath;
            this->pack_path = config->GetPackDir() + file.FileName() + config->GetPackFileSuffix();
            this->url = config->GetDownloadPrefix() + file.FileName();
        }
    };

    class DataManager
    {
    public:
        DataManager()
        {
            _manage_file = Config::GetInstance()->GetManageFile();
            pthread_rwlock_init(&_rwlock, nullptr);
            InitLoad();
        }
        bool InitLoad() // 服务器重启时，加载_manage_file中已备份文件的信息
        {
            FileUtility file(_manage_file);
            if (!file.Exists())
                return true;

            std::string str;
            file.GetContent(str);
            Json::Value root;
            JsonUtility::Deserialize(str, root);
            for (int i = 0; i < root.size(); ++i)
            {
                SingleFileInfo info;
                info.real_path = root[i]["real_path"].asString();
                info.size = root[i]["size"].asInt();
                info.a_time = root[i]["a_time"].asInt();
                info.m_time = root[i]["m_time"].asInt();
                info.pack_flag = root[i]["pack_flag"].asBool();
                info.pack_path = root[i]["pack_path"].asString();
                info.url = root[i]["url"].asString();
                Insert(info);
            }
            return true;
        }
        bool Insert(const SingleFileInfo &info) // 每次新增的备份文件，插入到_table中
        {
            // 插入时，要加写锁
            pthread_rwlock_wrlock(&_rwlock);
            _table.insert(make_pair(info.url, info));
            pthread_rwlock_unlock(&_rwlock);
            Storage(); // 只要_table变化了，就调用Storage更新到持久化存储的文件中
            return true;
        }
        bool Update(const SingleFileInfo &info)
        {
            pthread_rwlock_wrlock(&_rwlock);
            _table[info.url] = info;
            pthread_rwlock_unlock(&_rwlock);
            Storage(); // 只要_table变化了，就调用Storage更新到持久化存储的文件中
            return true;
        }
        bool Storage() // 持久化存储: 把_table中的数据按照json格式存储到_manage_file中
        {
            Json::Value root;
            for (auto &e : _table)
            {
                Json::Value sub;
                sub["size"] = e.second.size;
                sub["a_time"] = e.second.a_time;
                sub["m_time"] = e.second.m_time;
                sub["pack_flag"] = e.second.pack_flag;
                sub["real_path"] = e.second.real_path;
                sub["pack_path"] = e.second.pack_path;
                sub["url"] = e.second.url;
                root.append(sub);
            }
            std::string str;
            if (JsonUtility::Serialize(root, str) == false)
            {
                std::cerr << "Storage call: json Serializing failed" << std::endl;
                return false;
            }
            FileUtility file(_manage_file);
            if (file.SetContent(str) == false)
            {
                std::cerr << "Storage call: file.SetContent() failed" << std::endl;
                return false;
            }
            return true;
        }
        bool GetAInfoByUrl(const std::string &url, SingleFileInfo &info)
        {
            // 读取_table，加读锁
            pthread_rwlock_rdlock(&_rwlock);
            //_table的key就是url，这里直接用find查找即可
            auto it = _table.find(url);
            if (it == _table.end())
            {
                pthread_rwlock_unlock(&_rwlock);
                return false;
            }
            info = it->second;
            pthread_rwlock_unlock(&_rwlock);
            return true;
        }
        bool GetAInfoByRealPath(const std::string &realpath, SingleFileInfo &info)
        {
            pthread_rwlock_rdlock(&_rwlock);
            for (auto &e : _table)
            {
                if (e.second.real_path == realpath)
                {
                    info = e.second;
                    pthread_rwlock_unlock(&_rwlock);
                    return true;
                }
            }
            pthread_rwlock_unlock(&_rwlock);
            return false;
        }
        bool GetAllInfo(std::vector<SingleFileInfo> &items)
        {
            pthread_rwlock_rdlock(&_rwlock);
            for (auto &e : _table)
            {
                items.push_back(e.second);
            }
            pthread_rwlock_unlock(&_rwlock);
            return true;
        }
        ~DataManager()
        {
            pthread_rwlock_destroy(&_rwlock);
        }

    private:
        std::unordered_map<std::string, SingleFileInfo> _table; //在内存中用哈希表存储以备份的文件信息，\
                                                                内存中的这些信息可以快速访问
        std::string _manage_file;                               // 用于持久化存储已备份的文件信息，防止服务器崩溃后数据丢失
        pthread_rwlock_t _rwlock;                               // 读写锁，用于读共享、写互斥
    };
}