#include "UtilOperation.h"


using std::regex;
std::vector<std::string> StringOperation::SplitString(std::string str, std::string pattern)
{
	std::string::size_type pos;
	std::vector<std::string> result;
	str += pattern;//扩展字符串以方便操作
	size_t size = str.size();

	for (size_t i = 0; i < size; i++)
	{
		pos = str.find(pattern, i);
		if (pos < size)
		{
			std::string s = str.substr(i, pos - i);
			result.push_back(s);
			i = pos + pattern.size() - 1;
		}
	}
	return result;
}

std::vector<std::string> StringOperation::SplitString(std::string str, int num)
{
	vector < std::string> result;
	if (str.length() % 2 == 0 && str.length() >= num)
	{
		for (int i = 0; i < str.length(); i += num)
		{
			result.push_back(str.substr(i, num));
		}
	}
	return result;
}

void StringOperation::SplitString(const string& s, vector<string>& v, const string& c)
{
	string::size_type pos1, pos2;
	pos2 = s.find(c);
	pos1 = 0;
	while (string::npos != pos2)
	{
		v.push_back(s.substr(pos1, pos2 - pos1));

		pos1 = pos2 + c.size();
		pos2 = s.find(c, pos1);
	}
	if (pos1 != s.length())
		v.push_back(s.substr(pos1));
}

string FileOperation::GetFileDirPath(const std::string& str)
{
	std::size_t found = str.find_last_of("/\\");
	return str.substr(0, found + 1);
}

string FileOperation::listFilesWithPrefix(const string DirPath, const std::string& prefix)
{
	std::filesystem::path currentPath = DirPath;
	string resultName = "";
	for (const auto& entry : std::filesystem::directory_iterator(currentPath)) {
		if (entry.is_regular_file()) {
			std::string filename = entry.path().filename().string();
			if (filename.find(prefix) == 0) {
				resultName = filename;
				break;
			}
		}
	}
	return resultName;
}

int FileOperation::GetFileNameDirPath(const string Src_file_Path, string& file_name, string& file_path)
{
	/*判断文件是否存在*/

	std::size_t found = Src_file_Path.find_last_of("/\\");
	if (found != string::npos)
	{
		file_path = Src_file_Path.substr(0, found + 1);
		file_name = Src_file_Path.substr(found + 1);
	}
	else
	{
		cout << "文件不存在！！！！" << endl;
		return 0;
	}
	return 0;
}

int FileOperation::JudgeFileExiste(const char* FileName)
{
	int flag = ACCESS(FileName, 0);
	return flag;
}

bool FileOperation::RadarMkDir(const char* strPath1)
{
	int i = 0;
	string strPath = strPath1;
	int nDirLen = static_cast<int>(strPath.length());
	if (nDirLen <= 0)
		return false;
	char* pDirTemp = new char[nDirLen + 4];
	strPath.copy(pDirTemp, nDirLen + 1, 0);
	pDirTemp[nDirLen] = '\0';
	if (pDirTemp[nDirLen - 1] != '\\' && pDirTemp[nDirLen - 1] != '/')
	{
		pDirTemp[nDirLen] = '/';
		pDirTemp[nDirLen + 1] = '\0';
		nDirLen++;
	}

	for (i = 0; i < nDirLen; i++)
	{
		if (pDirTemp[i] == '\\' || pDirTemp[i] == '/')
		{
			pDirTemp[i] = '\0';
			int statu;
			statu = ACCESS(pDirTemp, 0);
			if (statu != 0)
			{
				statu = MKDIR(pDirTemp);
				if (statu != 0)
				{
					return false;
				}
			}
			pDirTemp[i] = '/';
		}
	}
	delete[] pDirTemp;
	return true;
}

void FileOperation::GetFiles(string path, string maker, vector<string>& files)
{
#ifdef _WIN32
	string S_maker = "/*" + maker;	/*加上通配符*/
	//文件句柄
	intptr_t   hFile = 0;
	//文件信息
	struct _finddata_t fileinfo;
	string p;
	if ((hFile = _findfirst(p.assign(path).append(S_maker).c_str(), &fileinfo)) != -1)
	{
		do
		{
			//如果是目录,迭代之
			//如果不是,加入列表
			if ((fileinfo.attrib & _A_SUBDIR))
			{
				if (strcmp(fileinfo.name, ".") != 0 && strcmp(fileinfo.name, "..") != 0)
					GetFiles(p.assign(path).append("/").append(fileinfo.name), S_maker, files);
			}
			else
			{
				files.push_back(p.assign(path).append("/").append(fileinfo.name));
			}
		} while (_findnext(hFile, &fileinfo) == 0);
		_findclose(hFile);
	}

#endif 
#ifdef __linux__
	string directory = path;
	string m_ext = maker;
	DIR* dir = opendir(path.c_str());
	if (dir == NULL)
	{
		printf("[ERROR] %s is not a directory or not exist!", path.c_str());
		return;
	}
	// dirent会存储文件的各种属性
	struct dirent* d_ent = NULL;
	// 一行一行的读目录下的东西,这个东西的属性放到dirent的变量中
	string p;
	while ((d_ent = readdir(dir)) != NULL)
	{
		// 忽略 "." 和 ".."
		if (strcmp(d_ent->d_name, ".") == 0 || strcmp(d_ent->d_name, "..") == 0)    ///current dir OR parrent dir
		{
			continue;
		}
		else
		{
			// d_type可以看到当前的东西的类型,DT_DIR代表当前都到的是目录,在usr/include/dirent.h中定义的
			if (d_ent->d_type != DT_DIR)
			{
				string d_name(d_ent->d_name);
				if (strcmp(d_name.c_str() + d_name.length() - m_ext.length(), m_ext.c_str()) == 0)
				{
					files.push_back(p.assign(path).append("/").append(d_ent->d_name));
				}
			}
		}
	}
	sort(files.begin(), files.end());
	closedir(dir);
	dir = NULL;

#endif 
}

string FileOperation::Judge_File_Type(string filepath, string& timestamp)
{
	/*1、先筛选出文件名称*/
	StringOperation stringOper;
	vector<string> File_Path_time = stringOper.SplitString(filepath, "\\");
	string filename = File_Path_time[File_Path_time.size() - 1];
	/*2、针对于文件名进行分析*/
	vector<string> File_Name_temp = stringOper.SplitString(filename, ".");
	/*因为新格式文件的后缀也是bin文件，那么需要区分是真正的bin文件还是新格式*/
	string suffix = File_Name_temp[File_Name_temp.size() - 1];
	string prefix = File_Name_temp[0];

	string Rhi_flag = "rhi";
	string Rhi_flag_big = "RHI";

	bool Rhi_flag_Bool(false), Rhi_flag_Bool_big(false);
	DateOperation dateOper;
	transform(suffix.begin(), suffix.end(), suffix.begin(), ::tolower);
	if (suffix == "bin")
	{
		if (dateOper.isTime(prefix) == 1)
		{
			timestamp = prefix;
			return "bin";
		}
		else
		{
			string::size_type Position = prefix.find(Rhi_flag);
			string::size_type Position_Big = prefix.find(Rhi_flag_big);
			if (Position != prefix.npos)
			{
				Rhi_flag_Bool = true;
			}
			else if (Position_Big != prefix.npos)
			{
				Rhi_flag_Bool_big = true;
			}
			if (Rhi_flag_Bool == true || Rhi_flag_Bool_big == true)
			{
				cout << "Welcome To Rhi Mode" << endl;
				vector<string> strtemp = stringOper.SplitString(prefix, "_");
				for (int i = 0; i < strtemp.size(); i++)
				{
					if (dateOper.isTime(strtemp[i]) == -999)
					{
						continue;
					}
					else if (dateOper.isTime(strtemp[i]) == 1)
					{
						timestamp = strtemp[i];
						break;
					}
				}
				return "bin";
			}
			vector<string> strtemp = stringOper.SplitString(prefix, "_");
			for (int i = 0; i < strtemp.size(); i++)
			{
				if (dateOper.isTime(strtemp[i]) == -999)
				{
					continue;
				}
				else if (dateOper.isTime(strtemp[i]) == 1)
				{
					timestamp = strtemp[i];
					break;
				}
			}
			return "raw";
		}
	}
	else if (suffix == "raw" || suffix == "can")
	{
		timestamp = prefix;
		return "raw";
	}
	return "error";
}


string DateOperation::calc_date(string cDateIn, int n)
{
	struct tm tmin;
	struct tm* pTmIn = &tmin;
	struct tm tmout;
	struct tm* pTmOut = &tmout;

	//由于windows下没有strptime函数，所以可以使用scanf来格式化
	int year, month, day, hour, minute, second;
	//scanf(cDateIn, "%d%d%d%d%d%d00", &year, &month, &day, &hour, &minute, &second);
	year = stoi(cDateIn.substr(0, 4));
	month = stoi(cDateIn.substr(4, 2));
	day = stoi(cDateIn.substr(6, 2));
	hour = stoi(cDateIn.substr(8, 2));
	minute = stoi(cDateIn.substr(10, 2));
	second = stoi(cDateIn.substr(12, 2));
	pTmIn->tm_year = year - 1900;

	pTmIn->tm_mon = month - 1;
	pTmIn->tm_mday = day;
	pTmIn->tm_hour = hour;
	pTmIn->tm_min = minute;
	pTmIn->tm_sec = second;
	pTmIn->tm_isdst = -1;
	/*将tm结构数据转换成1970年1月1日开始计算的秒数*/
	time_t _tm = mktime(pTmIn);
	/*计算需要增加或者减少天数对应的秒数，结果是最终日期对应1970年1月1日开始计算的秒数*/
	_tm += n;
	/*将time_t的信息转化真实世界的时间日期表示，结果由结构tm返回*/
	pTmOut = localtime(&_tm);
	/*tm类型的时间转换。将tm按照%Y%m%d格式转化赋值到输出中*/
	char buf[32];
	memset(buf, 0, sizeof(buf));
	strftime(buf, sizeof(buf), "%Y%m%d%H%M%S00", pTmOut);
	string cDateOut = buf;
	return cDateOut;
}

time_t DateOperation::calc_dates(string cDateIn, int n)
{
	struct tm tmin;
	struct tm* pTmIn = &tmin;
	struct tm tmout;
	struct tm* pTmOut = &tmout;
	//由于windows下没有strptime函数，所以可以使用scanf来格式化
	int year, month, day, hour, minute, second;
	year = stoi(cDateIn.substr(0, 4));
	month = stoi(cDateIn.substr(4, 2));
	day = stoi(cDateIn.substr(6, 2));
	hour = stoi(cDateIn.substr(8, 2));
	minute = stoi(cDateIn.substr(10, 2));
	second = stoi(cDateIn.substr(12, 2));
	pTmIn->tm_year = year - 1900;

	pTmIn->tm_mon = month - 1;
	pTmIn->tm_mday = day;
	pTmIn->tm_hour = hour;
	pTmIn->tm_min = minute;
	pTmIn->tm_sec = second;
	pTmIn->tm_isdst = -1;
	/*将tm结构数据转换成1970年1月1日开始计算的秒数*/

	time_t _tm = mktime(pTmIn);

	_tm += n;
	return _tm;
}

string DateOperation::GetGPSTime(string Time_GPS)
{
	StringOperation stringOper;
	string time = "20";
	vector <string> strname = stringOper.SplitString(Time_GPS, ",");
	vector <string> result = stringOper.SplitString(strname[8], 2);
	for (size_t i = result.size() - 1; i >= 0; i--)
	{
		time.append(result[i]);
	}
	time.append(stringOper.SplitString(strname[0], ".")[0].substr(1, 6));
	return time;
}

int DateOperation::isTime(string time_str)
{
	if (time_str.size() == 16)
	{
		regex pattern("[0-9]{4}[0-9]{2}[0-9]{2}[0-9]{2}[0-9]{2}[0-9]{2}[0-9]{2}");
		if (!regex_match(time_str, pattern))
		{
			return -1;
			//WARN("The file name does not contain time information, please check!!!");
		}
			
		else
			return 1;
	}
	else if (time_str.size() == 14)
	{
		regex pattern("[0-9]{4}[0-9]{2}[0-9]{2}[0-9]{2}[0-9]{2}[0-9]{2}");
		if (!regex_match(time_str, pattern))
		{
			return -1;
			//WARN("The file name does not contain time information, please check!!!");
		}
			
		else
			return 1;
	}
	else
	{
		return -999;
		//WARN("The file name does not contain time information, please check!!!");
	}
}

int FindIndex(const std::vector<int>& dstList, int value)
{
	int sum = 0;
	int index = -1;
	for (int i = 0; i < dstList.size(); i++)
	{
		sum += dstList[i];
		if (value <= sum)
		{
			index = i;
			break;
		}
	}
	return index;
}


bool EqualFloat(float a, float b, float epsilon)
{
	return fabs(a - b) < epsilon;
}