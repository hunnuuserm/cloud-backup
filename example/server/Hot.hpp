#pragma once
#include "Utility.hpp"
#include "Config.hpp"
#include "Data.hpp"
#include <vector>
#include <string>
#include <unistd.h>

extern CloudBackup::DataManager *dataManager;

namespace CloudBackup
{
    class HotManager
    {
    public:
        HotManager()
        {
            FileUtility(Config::GetInstance()->GetBackDir()).CreateDirectory(); // 创建备份文件夹
            FileUtility(Config::GetInstance()->GetPackDir()).CreateDirectory(); // 创建压缩文件夹
            RunModel();
        }
        ~HotManager()
        {
        }
        void RunModel()
        {
            while (1)
            {
                // std::cout << "void RunModel()" << std::endl;
                FileUtility file(Config::GetInstance()->GetBackDir());
                std::vector<std::string> items;
                file.ScanDirectories(items); // 扫描备份文件夹
                for (auto &e : items)        // 判断备份文件夹中的每个文件是否为热点文件，不是就压缩
                {
                    FileUtility item(e);
                    time_t last_atime = item.LastAccessTime();
                    if (time(nullptr) - last_atime > Config::GetInstance()->GetHotTime()) // 是非热点文件
                    {
                        SingleFileInfo info(e); // 构建文件信息
                        // 压缩
                        item.Compress(info.pack_path);
                        // 删除源文件
                        item.Remove();
                        // 修改备份信息
                        info.pack_flag = true;
                        dataManager->Update(info);
                    }
                }
                usleep(1000);
            }
        }

    private:
    };
}