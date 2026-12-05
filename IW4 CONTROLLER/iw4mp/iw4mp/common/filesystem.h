#pragma once
class filesystem
{
public:
	static bool remove_file(const std::string& file);
	static bool file_exists(const std::string& file);
	static bool write_file(const std::string& file, const std::string& data, const bool append);
	static std::string read_file(const std::string& file);
	static bool read_file(const std::string& file, std::string* data);
	static size_t file_size(const std::string& file);
	static bool create_directory(const std::string& directory);
	static bool directory_exists(const std::string& directory);
	static bool directory_is_empty(const std::string& directory);
	static std::vector<std::string> list_files(const std::string& directory);
	static std::string list_folders(const std::string& directory);
	static void copy_folder(const std::filesystem::path& src, const std::filesystem::path& target);
};

