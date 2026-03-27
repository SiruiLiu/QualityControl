#include "FileCompress.h"
#include "bit7z/bitarchivewriter.hpp"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
//using namespace std;



using std::chrono::high_resolution_clock;
using std::chrono::duration_cast;
using std::chrono::milliseconds;
using std::filesystem::exists;


bool FileCompress::Compress(std::string srcFileName, std::string fileType)
{
	std::string dstFilePath = srcFileName + fileType;
	tryDeleteFile(dstFilePath);
	bool bRet = compressFile(srcFileName, dstFilePath, fileType);
	tryDeleteFile(srcFileName);
	return bRet;
}

bool FileCompress::CompressCache(std::vector<byte_t>& cache, std::string srcFileName, std::string fileType)
{
	std::string dstFilePath = srcFileName + fileType;
	tryDeleteFile(dstFilePath);
	bool bRet = compressFileCache(cache, srcFileName, fileType);
	//tryDeleteFile(srcFileName);
	return bRet;
}


#if 1
std::string FileCompress::Decompress(std::string srcFileName, std::string fileType)
{
	std::filesystem::path filePath(srcFileName);
	string directory = filePath.parent_path().string();
	std::string filenameWithoutExt = filePath.stem().string();

	// 路径拼接
	std::filesystem::path pathWithoutExt = filePath.parent_path() / filePath.stem();
	std::string result = pathWithoutExt.string();

	//std::string dstFilePath = srcFileName;
	//int len = dstFilePath.length();
	//if (len >= fileType.length() &&
	//	dstFilePath.substr(len - fileType.length()).compare(fileType) == 0)
	//{
	//	dstFilePath.erase(len - fileType.length());
	//}
	//bool bdeletedst = tryDeleteFile(dstFilePath);

	decompressFile(srcFileName, directory, fileType);
	return result;
}
#else


std::string FileCompress::Decompress(std::string srcFileName, std::string fileType)
{
	std::string dstFilePath = srcFileName;
	int len = dstFilePath.length();
	if (len >= fileType.length() &&
		dstFilePath.substr(len - fileType.length()).compare(fileType) == 0)
	{
		dstFilePath.erase(len - fileType.length());
	}
	bool bdeletedst = tryDeleteFile(dstFilePath);
	decompressFile(srcFileName, dstFilePath, fileType);
	return dstFilePath;
}
#endif
bool FileCompress::tryDeleteFile(const string& filePath)
{
	bool bret = fs::remove(filePath);
	return bret;
}

/// <summary>
/// 压缩文件
/// </summary>
/// <param name="srcFileName">待压缩文件</param>
/// <param name="dstFilePath">压缩后文件路径</param>
/// <param name="fileType">文件类型后缀)</param>
bool FileCompress::compressFile(std::string srcFileName, std::string dstFilePath, std::string fileType)
{
	//high_resolution_clock::time_point begin = high_resolution_clock::now();
	try
	{
		Bit7zLibrary lib;
		auto it = fileTypeMap.find(fileType);
		if (it != fileTypeMap.end())
		{
			BitArchiveWriter archive{ lib, it->second };
			archive.addFile(srcFileName);
			//archive.addDirectory(dstFilePath);
			archive.compressTo(dstFilePath);
		}
		else
		{
			std::cout << "CompressFile file error, filename:" << srcFileName.c_str() << std::endl;
		}
	}
	catch (const bit7z::BitException& ex)
	{
		std::cerr << "Failed to CunDang file: " << ex.what() << std::endl;
	}
	//high_resolution_clock::time_point end = high_resolution_clock::now();
	//std::cout << "CunDang文件:" << srcFileName << "耗时  " << duration_cast<milliseconds>(end - begin).count() << "毫秒" << std::endl;
	return true;
}

/// <summary>
/// 压缩文件
/// </summary>
/// <param name="srcFileName">待压缩文件</param>
/// <param name="dstFilePath">压缩后文件路径</param>
/// <param name="fileType">文件类型后缀)</param>
bool FileCompress::compressFileCache(std::vector<byte_t>& cache, const std::string& name, std::string fileType)
{
	try
	{
		fs::path path(name);
		std::string file_name = path.filename().string();
		Bit7zLibrary lib;
		auto it = fileTypeMap.find(fileType);
		if (it != fileTypeMap.end())
		{
			BitArchiveWriter archive{ lib, it->second };
			archive.addFile(cache, file_name);
			archive.compressTo(name + fileType);
		}
		else
		{
			std::cout << "CompressFile file error, filename:" << name.c_str() << std::endl;
		}
	}
	catch (const bit7z::BitException& ex)
	{
		std::cerr << "Failed to CunDang file: " << ex.what() << std::endl;
	}
	return true;
}

/// <summary>
/// 解压缩文件
/// </summary>
/// <param name="srcFileName">待解压文件</param>
/// <param name="dstFilePath">解压后文件输出路径</param>
/// <param name="fileType">文件类型(后缀)</param>
bool FileCompress::decompressFile(std::string srcFileName, std::string dstFilePath, std::string fileType)
{
	//high_resolution_clock::time_point begin = high_resolution_clock::now();
	try
	{
		Bit7zLibrary lib{ "7z.dll" };
		auto it = fileTypeMap.find(fileType);
		if (it != fileTypeMap.end())
		{
			BitArchiveReader archive{ lib, srcFileName, it->second };
			archive.test();
			archive.extractTo(dstFilePath);
		}
		else
		{
			std::cout << "DecompressFile file error, filename:" << srcFileName.c_str() << std::endl;
		}
	}
	catch (const bit7z::BitException& ex)
	{
		std::cerr << "Failed to TiQu file: " << ex.what() << std::endl;
		return false;
	}
	return true;
}