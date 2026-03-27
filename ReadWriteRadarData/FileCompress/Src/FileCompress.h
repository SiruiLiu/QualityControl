#pragma once
#include "../../../Tools/UtilInclude.h"
#include "bit7z/bitformat.hpp"
using namespace bit7z;

static std::map<std::string, const BitInOutFormat&> fileTypeMap
{
			{ ".bz2",  BitFormat::BZip2 },
			{ ".zip",  BitFormat::Zip },
			{ ".gz",   BitFormat::GZip },
			{ ".7z",   BitFormat::SevenZip }
};

class FileCompress
{
public:

	bool Compress(std::string srcFileName, std::string fileType);
	bool CompressCache(std::vector<byte_t>& cache, std::string srcFileName, std::string fileType);
	std::string Decompress(std::string srcFileName, std::string fileType);
	// É¾³ýÎÄ¼þ
	bool tryDeleteFile(const string& filePath);
private:

	// Ñ¹Ëõ
	bool compressFile(std::string srcFileName, std::string dstFilePath, std::string fileType);
	// ½âÑ¹Ëõ
	bool decompressFile(std::string srcFileName, std::string dstFilePath, std::string fileType);
	bool compressFileCache(std::vector<byte_t>& cache, const std::string& name, std::string fileType);
};