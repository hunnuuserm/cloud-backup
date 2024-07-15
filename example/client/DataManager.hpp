#pragma once
#define MANAGE_FILE "./cloud.dat"
#define BACK_DIR "./backup"
#define SEP "\n"
#include <vector>
#include <string>
#include <unordered_map>

namespace CloudBackup
{
	class DataManager
	{
	public:
		DataManager()
			: _manage_file(MANAGE_FILE)
		{
			InitLoad();
		}
		void InitLoad()
		{
			FileUtility file(_manage_file);
			if (!file.Exists())
				file.Open();

			std::string body;
			file.GetContent(body);
			std::vector<std::string> items;
			Split(body, SEP, items);
			for (auto& e : items)
			{
				std::vector<std::string> tmp;
				Split(e, " ", tmp);
				Insert(tmp[0], tmp[1]);
			}
		}
		void Insert(const std::string& filename,const std::string& filetag)
		{
			_data[filename] = filetag;
			Storage();
		}
		void Update(const std::string& filename, const std::string& filetag)
		{
			_data[filename] = filetag;
			Storage();
		}
		void Storage()
		{
			//持久化存储的格式: key value\nkey value\nkey value
			std::string body;
			for (auto& e : _data)
			{
				body += (e.first + " " + e.second + "\n");
			}
			FileUtility file(_manage_file);
			if (file.SetContent(body) == false)
			{
				std::cerr << "Storage() call: fill _manage_file failed" << std::endl;
			}
		}
		void Split(const std::string& str, const std::string& sep, std::vector<std::string>& items)
		{
			int offset = 0;
			int size = str.size();
			while (offset < size)
			{
				size_t pos = str.find(sep, offset);
				if (pos != std::string::npos)
				{
					items.push_back(str.substr(offset, pos - offset));
					offset = pos + 1;
				}
				else
				{
					break;//pos == std::string::npos
				}
			}
			if (offset < size)
				items.push_back(str.substr(offset));
		}
		bool GetFileTagByFilename(const std::string& filename, std::string& file_tag)
		{
			auto it = _data.find(filename);
			if (it == _data.end())
			{
				return false;
			}
			file_tag = it->second;
			return true;
		}
	private:
		std::string _manage_file;//持久化存储的文件
		std::unordered_map<std::string, std::string> _data;//在内存中存放已备份文件信息<文件名，文件标识>,\
															文件标识 = 文件名-文件大小-mtime
	};
}