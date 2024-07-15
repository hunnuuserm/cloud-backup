#include "CloudClient.hpp"
#include <iostream>
#include <memory>

void test1()
{
	std::vector<std::string> items;
	CloudBackup::DataManager* data = new CloudBackup::DataManager();
	std::string str = "a.txt a.txt-123-123\nb.txt b.txt-123-123\n";
	data->Split(str, "\n", items);
	for (auto& e : items)
	{
		std::cout << e << std::endl;
	}
	delete data;
}

int main()
{
	std::unique_ptr<CloudBackup::Client> client = std::make_unique<CloudBackup::Client>();
	client->RunModule();
	return 0;
}