#include "Utility.hpp"
#include "Config.hpp"
#include "Data.hpp"
#include "Hot.hpp"
#include "Server.hpp"
#include <iostream>
#include <vector>
#include <string>
#include <cassert>
#include <thread>

void FileUtilityTest1(const std::string &filename)
{
    CloudBackup::FileUtility file(filename);
    std::cout << "file size: " << file.FileSize() << std::endl;
    std::cout << "last access time: " << file.LastAccessTime() << std::endl;
    std::cout << "last modify time: " << file.LastModifyTime() << std::endl;
    std::cout << "file name: " << file.FileName() << std::endl;
}
void FileUtilityTest2(const std::string &filename)
{
    CloudBackup::FileUtility file(filename);
    std::string buffer;
    file.GetContent(buffer);
    std::cout << "buffer: " << buffer << std::endl;

    CloudBackup::FileUtility outputFile("./outputFile.txt");
    outputFile.SetContent(buffer);
}
void FileUtilityTest3(const std::string &directoryName)
{
    CloudBackup::FileUtility dir(directoryName);
    dir.CreateDirectory();
    std::vector<std::string> items;
    dir.ScanDirectories(items);
    for (auto &e : items)
    {
        std::cout << e << std::endl;
    }
}

void JsonUtilityTest1()
{
    Json::Value root;
    int a = 10;
    const char *s = "hello world";
    float arr[] = {99.99, 99.90, 99.8};
    root["int"] = a;
    root["string"] = s;
    root["成绩"].append(arr[0]);
    root["成绩"].append(arr[1]);
    root["成绩"].append(arr[2]);
    std::string str;
    CloudBackup::JsonUtility::Serialize(root, str);
    std::cout << str << std::endl;
    std::cout << "-------------------------" << std::endl;

    Json::Value root2;
    CloudBackup::JsonUtility::Deserialize(str, root2);
    std::cout << "int: " << root2["int"].asInt() << std::endl;
    std::cout << "string: " << root2["string"].asString() << std::endl;
    std::cout << "成绩1: " << root2["成绩"][0].asFloat() << std::endl;
    std::cout << "成绩2: " << root2["成绩"][1].asFloat() << std::endl;
    std::cout << "成绩3: " << root2["成绩"][2].asFloat() << std::endl;
}

void ConfigTest()
{
    CloudBackup::Config *config = CloudBackup::Config::GetInstance();
    std::cout << config->GetHotTime() << std::endl;
    std::cout << config->GetServerPort() << std::endl;
    std::cout << config->GetServerIp() << std::endl;
    std::cout << config->GetDownloadPrefix() << std::endl;
    std::cout << config->GetPackFileSuffix() << std::endl;
    std::cout << config->GetPackDir() << std::endl;
    std::cout << config->GetBackDir() << std::endl;
    std::cout << config->GetManageFile() << std::endl;
}

void DataManagerTest1(const std::string &filename)
{
    CloudBackup::SingleFileInfo info(filename);
    CloudBackup::DataManager manager;
    manager.Insert(info);
    std::cout << "manager.Insert(info):" << std::endl;
    std::vector<CloudBackup::SingleFileInfo> v;
    manager.GetAllInfo(v);
    for (auto &e : v)
    {
        std::cout << e.pack_flag << std::endl;
        std::cout << e.size << std::endl;
        std::cout << e.a_time << std::endl;
        std::cout << e.m_time << std::endl;
        std::cout << e.real_path << std::endl;
        std::cout << e.pack_path << std::endl;
        std::cout << e.url << std::endl;
    }

    std::cout << "------------------------" << std::endl;
    std::cout << "manager.Update(info):" << std::endl;

    v.clear();
    info.pack_flag = true;
    manager.Update(info);
    manager.GetAllInfo(v);
    for (auto &e : v)
    {
        std::cout << e.pack_flag << std::endl;
        std::cout << e.size << std::endl;
        std::cout << e.a_time << std::endl;
        std::cout << e.m_time << std::endl;
        std::cout << e.real_path << std::endl;
        std::cout << e.pack_path << std::endl;
        std::cout << e.url << std::endl;
    }
    std::cout << "------------------------" << std::endl;
    std::cout << "manager2.InitLoad(),manager2.GetAllInfo(v):" << std::endl;

    CloudBackup::DataManager manager2;
    manager2.InitLoad();
    v.clear();
    manager2.GetAllInfo(v);
    for (auto &e : v)
    {
        std::cout << e.pack_flag << std::endl;
        std::cout << e.size << std::endl;
        std::cout << e.a_time << std::endl;
        std::cout << e.m_time << std::endl;
        std::cout << e.real_path << std::endl;
        std::cout << e.pack_path << std::endl;
        std::cout << e.url << std::endl;
    }
    std::cout << "------------------------" << std::endl;
}

void HotTest1()
{
    CloudBackup::HotManager hotManager;
    hotManager.RunModel();
}

void ServerTest1()
{
    // CloudBackup::Server server;
    // server.RunModel();
    CloudBackup::Server server;
    server.RunModel();
}

void Hot()
{
    CloudBackup::HotManager hotManager;
    hotManager.RunModel();
}

void Server()
{
    CloudBackup::Server server;
    server.RunModel();
}

CloudBackup::DataManager *dataManager;
int main(int argc, char *argv[])
{
    // assert(argc == 2);
    dataManager = new CloudBackup::DataManager();
    // FileUtilityTest3(argv[1]);
    // JsonUtilityTest1();
    // ConfigTest();
    // DataManagerTest1(argv[1]);
    // HotTest1();
    // ServerTest1();

    std::thread t1(Hot);
    std::thread t2(Server);
    t1.join();
    t2.join();
    delete dataManager;
    return 0;
}