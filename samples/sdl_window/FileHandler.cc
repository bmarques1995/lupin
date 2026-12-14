#include "FileHandler.hh"
#include <fstream>
#include <sstream>

bool Lupin::FileHandler::ReadTextFile(const fs::path& inPath, std::string* content)
{
	//std::ifstream ifile(inPath, std::ios::in | std::ios::badbit);
	std::ifstream ifile;
	ifile.open(inPath, std::ios::in);
	if (ifile.fail())
		return false;
	std::stringstream contentBuffer;
	contentBuffer << ifile.rdbuf();
	*content = contentBuffer.str();
	return true;
}

bool Lupin::FileHandler::WriteTextFile(const fs::path& outPath, std::string_view content)
{
	std::ofstream ofile;
	ofile.open(outPath, std::ios::in);
	if (ofile.fail())
		return false;
	ofile.write(content.data(), content.length());
	return true;
}
