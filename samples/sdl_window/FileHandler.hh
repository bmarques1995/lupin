#pragma once

#include <filesystem>

namespace fs = std::filesystem;

namespace Lupin
{
	class FileHandler
	{
	public:
		static bool ReadTextFile(const fs::path& inPath, std::string* content);
		static bool WriteTextFile(const fs::path& outPath, std::string_view content);
	};
}