#include "pch.h"

bool filesystem::remove_file(const std::string& file)
{
	return DeleteFileA(file.data()) == TRUE;
}

bool filesystem::file_exists(const std::string& file) {
	return std::filesystem::exists(file);
}

bool filesystem::write_file(const std::string& file, const std::string& data, const bool append)
{
	const auto pos = file.find_last_of("/\\");
	if (pos != std::string::npos)
	{
		create_directory(file.substr(0, pos));
	}

	std::ofstream stream(
		file, std::ios::binary | std::ofstream::out | (append ? std::ofstream::app : 0));

	if (stream.is_open())
	{
		stream.write(data.data(), data.size());
		stream.close();
		return true;
	}

	return false;
}

std::string filesystem::read_file(const std::string& file)
{
	std::string data;
	read_file(file, &data);
	return data;
}

bool filesystem::read_file(const std::string& file, std::string* data)
{
	if (!data) return false;
	data->clear();

	if (file_exists(file))
	{
		std::ifstream stream(file, std::ios::binary);
		if (!stream.is_open()) return false;

		stream.seekg(0, std::ios::end);
		const std::streamsize size = stream.tellg();
		stream.seekg(0, std::ios::beg);

		if (size > -1)
		{
			data->resize(static_cast<uint32_t>(size));
			stream.read(const_cast<char*>(data->data()), size);
			stream.close();
			return true;
		}
	}

	return false;
}

size_t filesystem::file_size(const std::string& file)
{
	if (file_exists(file))
	{
		std::ifstream stream(file, std::ios::binary);

		if (stream.good())
		{
			stream.seekg(0, std::ios::end);
			return static_cast<size_t>(stream.tellg());
		}
	}

	return 0;
}

bool filesystem::create_directory(const std::string& directory)
{
	return std::filesystem::create_directories(directory);
}

bool filesystem::directory_exists(const std::string& directory)
{
	return std::filesystem::is_directory(directory);
}

bool filesystem::directory_is_empty(const std::string& directory)
{
	return std::filesystem::is_empty(directory);
}

std::vector<std::string> filesystem::list_files(const std::string& directory)
{
	std::vector<std::string> files;

	for (auto& file : std::filesystem::directory_iterator(directory))
	{
		files.push_back(file.path().generic_string());
	}

	return files;
}

std::string filesystem::list_folders(const std::string& directory)
{
	std::string result;
	try {
		for (auto& entry : std::filesystem::directory_iterator(directory))
		{
			if (entry.is_directory())
			{
				if (!result.empty())
					result += ",";
				result += entry.path().filename().string();
			}
		}
	}
	catch (const std::filesystem::filesystem_error&) {
		// Optional: handle errors if directory doesn't exist
	}
	return result;
}

void filesystem::copy_folder(const std::filesystem::path& src, const std::filesystem::path& target)
{
	std::filesystem::copy(src, target, std::filesystem::copy_options::overwrite_existing | std::filesystem::copy_options::recursive);
}