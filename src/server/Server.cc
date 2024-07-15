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
    // std::unique_ptr<CloudBackup::DataManager> dataManager = std::make_unique<CloudBackup::DataManager>();
    dataManager = new CloudBackup::DataManager();
    std::thread t1(Hot);
    std::thread t2(Server);
    t1.join();
    t2.join();
    delete dataManager;
    return 0;
}