#pragma once
#include "Utility.hpp"
#include "DataManager.hpp"
#include "httplib.h"

namespace CloudBackup
{
	const std::string SERVER_IP = "82.156.159.188";
	const uint16_t SERVER_PORT = 8080;
	const int CHUNK_SIZE = 1024 * 1024; // 每个分片1MB
	const int MAX_RETRIES = 3;			// 大文件切片上传时，分片上传失败后重试的次数

	class Client
	{
	public:
		Client()
		{
			dataManager = new DataManager();
		}
		~Client()
		{
			delete dataManager;
		}

		void RunModule()
		{
			while (1)
			{
				// 1.遍历备份文件夹，获取所有文件
				FileUtility file(BACK_DIR);
				std::vector<std::string> items;
				file.ScanDirectories(items);
				// 2.判断每个文件是否需要备份
				for (auto &e : items)
				{
					if (IsNeedUpload(e))
					{
						FileUtility file(e);
						std::string body;
						file.GetContent(body);
						if (body.size() > CHUNK_SIZE)
						{
							// 大文件切片上传
							UploadBigFile(e);
						}
						else
						{
							// 正常上传

							// 3.文件需要备份，则更新数据管理模块，上传文件
							if (!UploadSingle(e)) // 这里可以扩展成多线程(线程池)上传文件
							{
								continue;
							}
							dataManager->Insert(e, GetFileTag(e)); //文件上传成功才更新数据管理模块，上传不成功不更新，\
																下次扫描重新上传
						}
					}
				}
				Sleep(1); // 1微秒扫描备份文件夹一次
				std::cout << "scanning once" << std::endl;
			}
		}

	private:
		bool UploadSingle(const std::string &filename)
		{
			// 1.获取文件数据
			FileUtility file(filename);
			std::string body;
			file.GetContent(body);
			// 2.搭建http客户端并上传文件
			httplib::Client client(SERVER_IP, SERVER_PORT);
			httplib::MultipartFormData item;
			item.content = body;
			item.filename = file.FileName();
			item.name = "file";
			item.content_type = "application/octet-stream";
			httplib::MultipartFormDataItems items;
			items.push_back(item);

			auto res = client.Post("/upload", items);
			if (!res || res->status != 200)
			{
				std::cerr << "Client Post filename failed" << std::endl;
				return false;
			}
			return true;
		}
		bool UploadBigFile(const std::string &filename)
		{
			int total_chunks;
			auto chunks = read_file_chunks(filename, total_chunks);
			std::vector<std::thread> threads;

			for (int i = 0; i < total_chunks; ++i)
			{
				//每个分片都用一个线程去上传
				threads.emplace_back([=]()
									 {
            if (!upload_chunk(filename, i, total_chunks, chunks[i])) {
                std::cerr << "Chunk " << i << " failed after retries. Aborting upload.\n";
            } });
			}

			for (auto &t : threads)
			{
				t.join();
			}

			std::cout << "File upload completed.\n";
		}
		bool IsNeedUpload(std::string &file)
		{
			// 1.DataManager中没有此文件的信息，则此文件为新文件，需要上传
			// 2.DataManager中此文件的信息与当前此文件的标识信息不同，则文件已被更改，需要上传
			std::string old_tag;
			if (dataManager->GetFileTagByFilename(file, old_tag))
			{
				// 有此文件的备份信息
				if (old_tag == GetFileTag(file))
				{
					// 当前文件信息与已经备份的文件信息相同，不需要再次备份此文件
					return false;
				}
			}

			// 走到这里表示: 当前文件信息与已经备份的文件信息不同 或 没有此文件备份信息
			// 此时需要上传此文件

			// 为了避免上传正在拷贝进MANAGE_FILE的文件，这里多做一步处理(一个文件在3秒之内被修改过，则不上传，否则上传)
			FileUtility fu(file);
			if (time(nullptr) - fu.LastModifyTime() < 3)
				return false;

			return true;
		}
		std::string GetFileTag(const std::string &filename)
		{
			std::string tag;
			FileUtility file(filename);
			tag += (file.FileName() + "-");
			tag += (std::to_string(file.FileSize()) + "-");
			tag += (std::to_string(file.LastModifyTime()));
			return tag;
		}

	private:
		std::vector<std::vector<char>> read_file_chunks(const std::string &filename, int &total_chunks)
		{
			std::ifstream file(filename, std::ios::binary);
			if (!file)
			{
				throw std::runtime_error("Failed to open file: " + filename);
			}

			std::vector<std::vector<char>> chunks;
			std::vector<char> buffer(CHUNK_SIZE);

			while (file.read(buffer.data(), CHUNK_SIZE) || file.gcount() > 0)
			{
				buffer.resize(file.gcount());
				chunks.push_back(buffer);
			}

			total_chunks = chunks.size();
			return chunks;
		}

		bool upload_chunk(const std::string &filename, int chunk_index, int total_chunks, const std::vector<char> &chunk_data)
		{
			httplib::Client cli(SERVER_IP, SERVER_PORT);
			httplib::MultipartFormDataItems items = {
				{"filename", filename, "", "text/plain"},
				{"chunk_index", std::to_string(chunk_index), "", "text/plain"},
				{"total_chunks", std::to_string(total_chunks), "", "text/plain"},
				{"file_chunk", std::string(chunk_data.begin(), chunk_data.end()), filename, "application/octet-stream"}};

			for (int attempt = 1; attempt <= MAX_RETRIES; ++attempt)
			{
				auto res = cli.Post("/uploadBigFile", items);
				if (res && res->status == 200)
				{
					return true;
				}
				std::cerr << "Chunk " << chunk_index << " upload failed (attempt " << attempt << "), retrying...\n";
				std::this_thread::sleep_for(std::chrono::seconds(2));
			}

			return false;
		}

	private:
		DataManager *dataManager;
	};
}