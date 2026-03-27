#pragma once
#include "../../../Tools/UtilSpdlog.h"
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/cnpy.h"

/// <summary>
/// 字符串处理操作类
/// </summary>
class StringOperation
{
public:
	StringOperation() = default;
public:
	/// <summary>
	/// 根据特定字符拆分字符串
	/// </summary>
	/// <param name="str">待处理的字符串</param>
	/// <param name="pattern">特定字符</param>
	/// <returns>分割后的字符串集合</returns>
	static std::vector<std::string> SplitString(std::string str, std::string pattern);

	/// <summary>
	/// 字符串分割函数 -- 按照个数
	/// </summary>
	/// <param name="str">待处理的字符串</param>
	/// <param name="num">分割个数</param>
	/// <returns></returns>
	static std::vector<std::string> SplitString(std::string str, int num);

	/// <summary>
	/// 字符串分割函数 -- 
	/// </summary>
	/// <param name="str">待处理的字符串</param>
	/// <param name="num">分割个数</param>
	/// <returns></returns>
	static void SplitString(const string& s, vector<string>& v, const string& c);

};

/// <summary>
/// 文件处理操作类
/// </summary>
class FileOperation
{
public:
	FileOperation() = default;
public:

	/// <summary>
	/// 获取文件所在的目录路径，返回值携带"\\"
	/// </summary>
	/// <param name="str">文件绝对路径</param>
	/// <returns>目录路径名</returns>
	static string GetFileDirPath(const std::string& str);

	static string listFilesWithPrefix(const string DirPath, const std::string& prefix);

	/// <summary>
	/// 获取文件所在的目录路径(返回值携带"\\)、文件名称
	/// </summary>
	/// <param name="Src_file_Path">待拆解的文件绝对路径</param>
	/// <param name="file_name">外部参数：接收文件名称</param>
	/// <param name="file_path">外部参数：接收目录路径</param>
	/// <returns></returns>
	int GetFileNameDirPath(const string Src_file_Path, string& file_name, string& file_path);

	/// <summary>
	/// 判断文件是否存在
	/// </summary>
	/// <param name="FileName"></param>
	/// <returns></returns>
	int JudgeFileExiste(const char* FileName);

	/// <summary>
	/// 创建目录
	/// </summary>
	/// <param name="strPath1"> 输入目录名称</param>
	/// <returns>创建成功、失败</returns>
	bool RadarMkDir(const char* strPath1);

	/// <summary>
	/// 获取当前目录下的所有文件路径
	/// </summary>
	/// <param name="path">目录路径</param>
	/// <param name="maker">'\\'</param>
	/// <param name="files">存放所有文件路径</param>
	void GetFiles(string path, string maker, vector<string>& files);

	/// <summary>
	/// 判断文件类型并返回时间戳
	/// </summary>
	/// <param name="path">文件路径</param>
	/// <param name="timestamp">返回其时间戳</param>
	/// <returns>文件类型：raw、bin</returns>
	string Judge_File_Type(string filepath, string& timestamp);
};

/// <summary>
/// 日期操作类
/// </summary>
class DateOperation
{
public:
	DateOperation() = default;
public:
	/// <summary>
	/// 雷达时间处理
	/// </summary>
	/// <param name="cDateIn">待处理的时间字符串</param>
	/// <param name="n">加减秒数</param>
	/// <returns>处理之后的时间字符串</returns>
	string calc_date(string cDateIn, int n);

	/// <summary>
	/// 获取时间戳
	/// </summary>
	/// <param name="cDateIn">待处理的时间字符串</param>
	/// <param name="n">>加减秒数</param>
	/// <returns>时间戳</returns>
	time_t calc_dates(string cDateIn, int n);

	/// <summary>
	/// 获取bin文件中GPS时间
	/// </summary>
	/// <param name="Time_GPS">GPS字符串</param>
	/// <returns>最终GPS时间</returns>
	string GetGPSTime(string Time_GPS);

	/// <summary>
	/// 正则表达式 -- 判断时间
	/// </summary>
	/// <param name="time_str">待判断的字符串</param>
	/// <returns>正常返回0，异常返回999</returns>
	int isTime(string time_str);
};

template <typename SrcDataType, typename DstDataType>
vector<vector<vector<DstDataType>>> ExchangeVec3(vector<vector<vector<SrcDataType>>>& srcVec)
{
	vector<vector<vector<DstDataType>>> ret;
	for (auto& vec2 : srcVec)
	{
		vector<vector<DstDataType>> tempVec2;
		for (auto& vec1 : vec2)
		{
			vector<DstDataType> tempVec1;
			for (auto& value : vec1)
			{
				tempVec1.emplace_back(static_cast<DstDataType>(value));
			}
			tempVec2.emplace_back(tempVec1);
		}
		ret.emplace_back(tempVec2);
	}
	return ret;
}

template <typename SrcDataType, typename DstDataType>
vector<vector<DstDataType>> ExchangeVec2(vector<vector<SrcDataType>>& srcVec)
{
	vector<vector<DstDataType>> ret;
	for (auto& vec1 : srcVec)
	{
		vector<DstDataType> tempVec1;
		for (auto& value : vec1)
		{
			tempVec1.emplace_back(static_cast<DstDataType>(value));
		}
		ret.emplace_back(tempVec1);
	}
	return ret;
}

template <typename SrcDataType, typename DstDataType>
vector<DstDataType> ExchangeVec(vector<SrcDataType>& srcVec)
{
	vector<DstDataType> ret;
	for (auto& value : srcVec)
	{
		ret.emplace_back(static_cast<DstDataType>(value));
	}
	return ret;
}

template<typename T>
T MaxVectorsElement(vector<vector<vector<T>>>& vec)
{
	if (vec.empty())
		return T(0);
	T max_value = vec[0][0][0];
	for (const auto& vec1 : vec)
	{
		for (const auto& vec2 : vec1)
		{
			for (const auto& num : vec2)
			{
				if (num > max_value)
				{
					max_value = num;
				}
			}
		}
	}
	return max_value;
}

template <typename T>
size_t GetVector3Bytes(vector<vector<vector<T>>> vec)
{
	size_t totalSize = 0;
	for (const auto& vec1 : vec)
	{
		for (const auto& vec2 : vec1)
		{
			totalSize += vec2.size() * sizeof(T);
		}
	}
	return totalSize;
}


/// <summary>
/// 在目标数组中找所有小于指定元素中最大值
/// </summary>
/// <typeparam name="T"></typeparam>
/// <param name="array"></param>
/// <param name="x"></param>
/// <returns></returns>
template <typename T>
std::pair<T, int> FindLargestElement(const std::vector<T>& array, const T& x)
{
	T largestElement;
	int index = -1;

	for (int i = 0; i < array.size(); i++)
	{
		if (array[i] < x && (index == -1 || array[i] > largestElement))
		{
			largestElement = array[i];
			index = i;
		}
	}

	return std::make_pair(largestElement, index);
}

template <typename T>
void InitVec3WithDefaultValue(vector<vector<vector<T>>>& vec3, int x, int y, int z, T value)
{
	vec3.resize(x);
	for (auto& vec2 : vec3)
	{
		vec2.resize(y);
		for (auto& vec1 : vec2)
		{
			vec1.resize(z, value);
		}
	}
}

/// <summary>
/// 找大于目标元素的最小值
/// </summary>
/// <typeparam name="T"></typeparam>
/// <param name="array"></param>
/// <param name="x"></param>
/// <returns></returns>
template <typename T>
std::pair<T, int> FindSmallestElement(const std::vector<T>& array, const T& x)
{
	T smallestElement;
	int index = -1;

	for (int i = 0; i < array.size(); i++)
	{
		if (array[i] > x && (index == -1 || array[i] < smallestElement))
		{
			smallestElement = array[i];
			index = i;
		}
	}

	return std::make_pair(smallestElement, index);
}

template<typename T>
bool IsVec3Empty(const vector<vector<vector<T>>>& data)
{
	if (data.empty())
		return true;
	for (const auto& vec1 : data)
	{
		if (vec1.empty())
			return true;
		for (const auto& vec2 : vec1)
		{
			if (vec2.empty())
				return true;
		}
	}
	return false;
}

template<typename T>
T GetDeltaValue(T left, T right)
{
	if (left <= right)
	{
		return std::abs(right - left);
	}
	else
	{
		return std::abs(right + 360 - left);
	}
}

int FindIndex(const std::vector<int>& beamNum, int target);

bool EqualFloat(float a, float b, float epsilon = 0.001f);


template<typename T>
bool SaveArray3D(const std::vector<std::vector<std::vector<T>>>& data,
	const std::string& filepath,
	const std::string& mode = "W",
	bool verbose = false,
	bool create_dir = true)
{
	try {
		// 检查并创建目录  
		if (create_dir) {
			std::filesystem::path p = std::filesystem::path(filepath).parent_path();
			if (!std::filesystem::exists(p)) {
				std::filesystem::create_directories(p);
			}
		}

		// 检查输入数组是否为空  
		if (data.empty() || data[0].empty() || data[0][0].empty()) {
			std::cerr << "Error: Input array dimensions are invalid" << std::endl;
			return false;
		}

		// 获取维度  
		size_t dim1 = data.size();
		size_t dim2 = data[0].size();
		size_t dim3 = data[0][0].size();

		// 创建一维数组  
		std::vector<T> flat_array;
		flat_array.reserve(dim1 * dim2 * dim3);

		// 展平数据  
		for (size_t i = 0; i < dim1; ++i) {
			for (size_t j = 0; j < dim2; ++j) {
				for (size_t k = 0; k < dim3; ++k) {
					flat_array.push_back(data[i][j][k]);
				}
			}
		}

		// 保存数据  
		cnpy::npy_save(filepath, flat_array.data(), { dim1, dim2, dim3 }, mode);

		if (verbose) {
			std::cout << "Successfully saved array to: " << filepath << std::endl
				<< "Dimensions: " << dim1 << "x" << dim2 << "x" << dim3 << std::endl;
		}
		return true;
	}
	catch (const std::exception& e) {
		std::cerr << "Error saving npy file '" << filepath << "': " << e.what() << std::endl;
		return false;
	}
}


template<typename T>
bool SaveArray1D(const std::vector<T>& data,
	const std::string& filepath,
	const std::string& mode = "W",
	bool verbose = false,
	bool create_dir = true)
{
	try {
		// 检查并创建目录  
		if (create_dir) {
			std::filesystem::path p = std::filesystem::path(filepath).parent_path();
			if (!std::filesystem::exists(p)) {
				std::filesystem::create_directories(p);
			}
		}

		// 检查输入数组是否为空  
		if (data.empty()) {
			std::cerr << "Error: Input array is empty" << std::endl;
			return false;
		}

		// 获取维度  
		size_t dim = data.size();

		// 保存数据  
		cnpy::npy_save(filepath, data.data(), { dim }, mode);

		if (verbose) {
			std::cout << "Successfully saved array to: " << filepath << std::endl
				<< "Dimension: " << dim << std::endl;
		}
		return true;
	}
	catch (const std::exception& e) {
		std::cerr << "Error saving npy file '" << filepath << "': " << e.what() << std::endl;
		return false;
	}
}