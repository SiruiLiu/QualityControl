// ReadOutParameter.cpp: 定义应用程序的入口点。
//
#include "ReadRadarOutParameter/Src/ReadOutParameter.h"
#include "GlobalVariable/RadarSingleton.h"
#include "Tools/RunTimeRecord.h"
#include "ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "ReadWriteRadarData/ReadRadarData/Src/ReadRadar.h"
#include "ReadWriteRadarData/WriteRadarData/Src/WriteRadar.h"
#include "DataDPPS/RadarDPPS.h"
#include "QCProcedure/QcProcedure/Src/QcProcedure.h"
#include "QCProcedure/RadarRWProcedure/Src/RadarRWProcedure.h"
#include <spdlog/sinks/basic_file_sink.h>
#include <omp.h>

using namespace std::chrono;


//日志模块
std::shared_ptr<spdlog::logger> logger = nullptr;
std::shared_ptr<spdlog::logger> console = spdlog::stdout_color_mt("console");


#include <vector>
#include <cmath>

std::vector<float> nearestNeighborInterpolation(const std::vector<float>& original, int TargetRange)
{
	std::vector<float> result(TargetRange);
	int originalSize = original.size(), targetSize = TargetRange;
	for (int i = 0; i < targetSize; ++i) {
		// 目标点映射到原始数据的索引（比例缩放）
		float originalIndex = static_cast<float>(i) * (originalSize - 1) / (targetSize - 1);
		// 取最近的整数索引
		int nearestIdx = static_cast<int>(originalIndex + 0.5);  // +0.5实现四舍五入
		nearestIdx = std::clamp(nearestIdx, 0, originalSize - 1);  // 防止越界
		result[i] = original[nearestIdx];
	}
	return result;
}


bool BindToCores(long hex_long)
{
	DWORD_PTR affinityMask = hex_long;
	HANDLE hProcess = GetCurrentProcess();
	if (hProcess == NULL) {
		std::cerr << "获取进程句柄失败，错误码: " << GetLastError() << std::endl;
		return false;
	}
	DWORD_PTR processAffinity, systemAffinity;
	if (!GetProcessAffinityMask(hProcess, &processAffinity, &systemAffinity)) {
		std::cerr << "获取进程亲和力掩码失败，错误码: " << GetLastError() << std::endl;
		return false;
	}
	// 确保请求的掩码是系统亲和力掩码的子集
	if ((affinityMask & systemAffinity) != affinityMask) {
		std::cerr << "请求的亲和力掩码超出了系统可用核心范围" << std::endl;
		return false;
	}
	if (!SetProcessAffinityMask(hProcess, affinityMask)) {
		std::cerr << "设置核心亲和力失败，错误码: " << GetLastError() << std::endl;
		return false;
	}
	std::cout << "进程已成功绑定到核心" << std::endl;
	return true;
}


// 统计一个数的二进制表示中1的个数
int countNumberOfOnes(long num) {
	int count = 0;
	// 转换为无符号类型，避免右移时符号位扩展
	unsigned long n = static_cast<unsigned long>(num);

	while (n > 0) {
		// 检查最低位是否为1（与1做与运算）
		if (n & 1) {
			count++;
		}
		// 右移一位，处理下一位
		n >>= 1;
	}
	return count;
}
// 查找最后一个 '.'，返回从 '.' 到结尾的子串
string getSuffix(const string& s) {
	// 从末尾开始查找最后一个 '.' 的位置
	size_t dotPos = s.rfind('.');

	// 若找到 '.'（位置有效），返回从该位置到结尾的子串
	if (dotPos != string::npos) {
		return s.substr(dotPos);
	}
	else {
		// 未找到 '.'，返回空字符串
		return "";
	}
}


int DataProcessing_Meteorology(json& QcJson, json hardWareJson, string strFileType, string strFileName, string OutCanPath, string OutRawPath)
{
	JsonValidation::HardWareConfigCheck(hardWareJson);
	auto afterTime = steady_clock::now();
	string TimesRecord;
	/*雷达数据解析*/
	bool bDataFlag = ImplRadarAnalysisFunc(strFileType, strFileName);

	TimesRecord = RunTime::ELAPSEDTIME(afterTime);
	LOGINFO("[Process] -- Radar Data Analysis OK，Running Time is {:s}s", TimesRecord);

	//return 0;
	/*获取雷达数据*/
	SVariableData& data_RadarData = RadarData::get_cite_data();
	// 获取波束个数
	GlobalParam::beamNumList = RadarData::get_cite_beamNumList();

	// 获取hv速度、vv速度; 计算比值。获取最后一层的数据
	int Rhiaznum = RadarData::get_iAz();
	// 同时，分时的判断
	if (strFileType == "bin")
	{
		float finalhvVmax = 0;
		float finalvvVmax = 0;
		for (size_t az = 0; az < Rhiaznum; ++az)
		{
			if (data_RadarData.arrVel.size() == 0 || data_RadarData.arrVelV.size() == 0)
				break;
			const auto& velBack = data_RadarData.arrVel.back();
			const auto& velVBack = data_RadarData.arrVelV.back();
			float currentHvMax = *std::max_element(velBack[az].begin(), velBack[az].end());
			float currentVvMax = *std::max_element(velVBack[az].begin(), velVBack[az].end());
			finalhvVmax = std::max(finalhvVmax, currentHvMax);
			finalvvVmax = std::max(finalvvVmax, currentVvMax);
		}
		int findlhv = static_cast<int>(finalhvVmax);
		int findlvv = static_cast<int>(finalvvVmax);
		GlobalParam::RadarMode = (findlhv == findlvv and findlvv > 0) ? 1 : 0;
	}

	// 获取雷达扫描方式
	int RadarScanType = hardWareJson["Write"]["TASKCONFIGURATION"].value("ScanType", 0);
	LOGINFO("[Inside] --  Radar Scan Type [0:Vol,4:SEC,5:RHI] = {:d}", RadarScanType);

	if ((Rhiaznum == 1 and RadarScanType != 5))
		RadarScanType = 5;

#if 0
	//探测范围调整 当前是30m 要调整为75m
	//int TargetLogResolution = 75;
	int SourceLogResolution = 30;
	int SourceRange = RadarData::get_cite_el_rangeList()[0];
	//int TargetRange = SourceRange * TargetLogResolution / GlobalParam::LogResolution;
	int TargetRange = SourceRange * SourceLogResolution / GlobalParam::LogResolution;

	int Elnum = RadarData::get_iEl();
	RadarData::get_cite_iRange() = TargetRange;
	vector<int>& newbinnumlist = RadarData::get_cite_el_rangeList();
	newbinnumlist = vector<int>(newbinnumlist.size(), TargetRange);
#pragma omp parallel for 
	for (int elindex = 0; elindex < Elnum; elindex++)
	{
		for (int azindex = 0; azindex < Rhiaznum; azindex++)
		{
			data_RadarData.arrDbz[elindex][azindex] = nearestNeighborInterpolation(data_RadarData.arrDbz[elindex][azindex], TargetRange);
			data_RadarData.arrDbzV[elindex][azindex] = nearestNeighborInterpolation(data_RadarData.arrDbzV[elindex][azindex], TargetRange);
			data_RadarData.arrVel[elindex][azindex] = nearestNeighborInterpolation(data_RadarData.arrVel[elindex][azindex], TargetRange);
			data_RadarData.arrVelV[elindex][azindex] = nearestNeighborInterpolation(data_RadarData.arrVelV[elindex][azindex], TargetRange);
			data_RadarData.arrWid[elindex][azindex] = nearestNeighborInterpolation(data_RadarData.arrWid[elindex][azindex], TargetRange);
			data_RadarData.arrWidV[elindex][azindex] = nearestNeighborInterpolation(data_RadarData.arrWidV[elindex][azindex], TargetRange);
			data_RadarData.arrCc[elindex][azindex] = nearestNeighborInterpolation(data_RadarData.arrCc[elindex][azindex], TargetRange);
			data_RadarData.arrZdr[elindex][azindex] = nearestNeighborInterpolation(data_RadarData.arrZdr[elindex][azindex], TargetRange);
			data_RadarData.arrZdrV[elindex][azindex] = nearestNeighborInterpolation(data_RadarData.arrZdrV[elindex][azindex], TargetRange);
			data_RadarData.arrDp[elindex][azindex] = nearestNeighborInterpolation(data_RadarData.arrDp[elindex][azindex], TargetRange);
			data_RadarData.arrKdp[elindex][azindex] = nearestNeighborInterpolation(data_RadarData.arrKdp[elindex][azindex], TargetRange);
			data_RadarData.arrSnr[elindex][azindex] = nearestNeighborInterpolation(data_RadarData.arrSnr[elindex][azindex], TargetRange);
			data_RadarData.arrDbt[elindex][azindex] = nearestNeighborInterpolation(data_RadarData.arrDbt[elindex][azindex], TargetRange);
		}
	}
#endif

	cout << "Rhiaznum == " << Rhiaznum << "	RadarScanType == " << RadarScanType << endl;
	/*获取实际大小*/
	// ====================================== 写出Raw文件数据 开始======================================
	RadarDPPS Dpps(hardWareJson, QcJson);
	int OriginalRaw = hardWareJson["Write"]["OriginalRaw"];
	if (OutRawPath != "None")
	{
		if (RadarScanType == 5)
			OriginalRaw = 1;

		LOGINFO("[Inside] --  Radar Data Wirte Flag [1: Original, 0: Qc] = {:d}", OriginalRaw);
		if (OriginalRaw == 1)
		{
			ImplWriteRawDataFunc(data_RadarData, OutRawPath, hardWareJson["Write"]);
			TimesRecord = RunTime::ELAPSEDTIME(afterTime);
			LOGINFO("[Process] --  Radar Data  Wirte OriginalRaw，Running Time is {:s}s", TimesRecord);

		}
		else
		{
			SVariableData RawQc = QcPreprocesses(data_RadarData, QcJson, hardWareJson, Dpps);
			TimesRecord = RunTime::ELAPSEDTIME(afterTime);
			LOGINFO("[Process] --  Radar Raw Qc，Running Time is {:s}s", TimesRecord);

			ImplWriteRawDataFunc(RawQc, OutRawPath, hardWareJson["Write"]);

			TimesRecord = RunTime::ELAPSEDTIME(afterTime);
			LOGINFO("[Process] --  Radar Data  Wirte QcRaw，Running Time is {:s}s", TimesRecord);
		}
	}
	int isRadarDpps = QcJson["QCSwitch"]["isRadarDpps"];

	if (isRadarDpps == 0 and OriginalRaw == 0)
	{
		RadarDPPS DppsT(hardWareJson, QcJson);
		Dpps = DppsT;
	}

	if (isRadarDpps == 1)
	{
		data_RadarData.arrSnr = Dpps.Impl_RadarDPPS_Func(QcJson, data_RadarData.arrDbz);
		data_RadarData.arrDbt = data_RadarData.arrDbz;
#pragma omp parallel for 
		for (int i = 0; i < data_RadarData.arrDbz.size(); i++)
			for (int j = 0; j < data_RadarData.arrDbz[i].size(); j++)
				for (int k = 0; k < data_RadarData.arrDbz[i][j].size(); k++)
				{
					if (data_RadarData.arrSnr[i][j][k] == NanValue)
					{
						data_RadarData.arrCc[i][j][k] = NanValue;
						data_RadarData.arrDbt[i][j][k] = NanValue;
						data_RadarData.arrDbz[i][j][k] = NanValue;
						data_RadarData.arrDp[i][j][k] = NanValue;
						data_RadarData.arrVel[i][j][k] = NanValue;
						data_RadarData.arrVelV[i][j][k] = NanValue;
						data_RadarData.arrWid[i][j][k] = NanValue;
						data_RadarData.arrZdr[i][j][k] = NanValue;
						data_RadarData.arrKdp[i][j][k] = NanValue;
					}
				}
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isRadarDpps = {:d}  Finish，Running Time is {:s}s", isRadarDpps, TimesRecord);
	}
	else if (isRadarDpps == 0) /*不需要做数据预处理*/
	{
		/*写出raw时强度使用snr赋值*/
		data_RadarData.arrSnr = data_RadarData.arrDbz;
		data_RadarData.arrDbt = data_RadarData.arrDbz;
	}

	SVariableData QcRadarData = QcProcedure(data_RadarData, QcJson, RadarScanType);

	TimesRecord = RunTime::ELAPSEDTIME(afterTime);
	LOGINFO("[Process] --  Radar All Qc Finish，Running Time is {:s}s", TimesRecord);
	if (OutCanPath != "None")
	{
		ImplWriteCanDataFunc(QcRadarData, OutCanPath, hardWareJson["Write"], bDataFlag);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Data  Wirte Can，Running Time is {:s}s", TimesRecord);
	}
	return 0;
}


int main(int argc, char* argv[])
{
	spdlog::flush_every(std::chrono::seconds(1));
	spdlog::set_default_logger(console);
	spdlog::set_level(spdlog::level::info);

	//运行效率统计
	auto beforeTime = steady_clock::now();
	auto afterTime = steady_clock::now();
	string TimesRecord;
	string OutCanPath = "None";
	string OutRawPath = "None";
#if 0
	string inPath;
	string HardWareJsonPath;
	string QcJsonPath;
	string TimelogPath = "Qclogs\\log.txt";
	string settingPath;

	//参数个数判断
	if (argc < 6) //TODO：优化项
	{
		cout << "The number of arg is too little!!!" << endl;
		exit(-1);
	}
	//参数的接收
	for (int i = 1; i < argc; i++)
	{

		if (strcmp(argv[i], "-HardWareJsonPath") == 0)//输入文件路径
		{
			HardWareJsonPath = argv[++i];
		}
		else if (strcmp(argv[i], "-QcJsonPath") == 0)//输出文件路径
		{
			QcJsonPath = argv[++i];
		}
		else if (strcmp(argv[i], "-TimelogPath") == 0)//输出文件路径
		{
			TimelogPath = argv[++i];
		}
		else if (strcmp(argv[i], "-inPath") == 0)//输出文件路径
		{
			inPath = argv[++i];
		}
		else if (strcmp(argv[i], "-OutCanPath") == 0 or strcmp(argv[i], "-outCanPath") == 0)//输出文件路径
		{
			OutCanPath = argv[++i];
		}
		else if (strcmp(argv[i], "-OutRawPath") == 0 or strcmp(argv[i], "-outRawPath") == 0)//输出文件路径
		{
			OutRawPath = argv[++i];
		}
		else if (strcmp(argv[i], "-settingPath") == 0)//定标配置文档路径
		{
			settingPath = argv[++i];
			string DirPath = FileOperation::GetFileDirPath(settingPath);
			std::string prefix_QcJsonPath = "RadarQcConfig";
			std::string prefix_HardWareJsonPath = "RadarHardWareConfig";
			string filename_QcJsonPath = FileOperation::listFilesWithPrefix(DirPath, prefix_QcJsonPath);
			string filename_HardWareJsonPath = FileOperation::listFilesWithPrefix(DirPath, prefix_HardWareJsonPath);
			HardWareJsonPath = DirPath + "\\" + filename_HardWareJsonPath;
			QcJsonPath = DirPath + "\\" + filename_QcJsonPath;
			TimelogPath = DirPath + "\\" + "QcRuning.txt";
}
	}

#else


	//string TimelogPath = "G:\\QcTest\\log.txt";
	//string dirPath = "G:\\QcTest\\YeWuRadar\\";
	//string region = "nanxun";
	//string time = "Z_RADR_I_ZK405_20250811100500_O_DOR_YLX1-D_CAP_FMT_RAW"; //2024102114564000
	string TimelogPath = "G:\\QcTest\\log.txt";
	string dirPath = "G:\\";
	string region = "QcTest\\";
	string time = "Z_RADR_I_XB25310_20250314085300_O_DOR_YLX1-D_CAP_FMT_RAW"; //2024102114564000
	string inPath = dirPath + region + "\\" + time + ".bin";
	//OutRawPath = dirPath + region + "\\" + time + "_Original_H_60.raw";
	OutCanPath = dirPath + region + "\\" + time + "_Original_H_60.can";
	string HardWareJsonPath = dirPath + region + "\\" + "RadarHardWareConfig_10_ZK406.json";
	string QcJsonPath = dirPath + region + "\\" + "RadarQcConfig_10_ZK406.json";

#endif


	logger = spdlog::basic_logger_mt("logger", TimelogPath);
	logger->flush_on(spdlog::level::info);

	//long hex_long = 0xFFFF;  // 32位最大有符号长整数
	//// 程序启动时绑定
	//BindToCores(hex_long);
	//int countNum = countNumberOfOnes(hex_long);
	//std::cout << countNum << std::endl;
	//std::cout << "程序运行中..." << std::endl;
	//omp_set_num_threads(countNum);  // 设置为可用核心数的一半


	LOGINFO("[Welcome To Qc......]");


	// 增加命令行的打印
	LOGINFO(" ======================================== Command line information ======================================== ");
	LOGINFO(" -inPath {:s} -OutRawPath {:s} -OutCanPath {:s} -HardWareJsonPath {:s} -QcJsonPath {:s}", inPath, OutRawPath, OutCanPath, HardWareJsonPath, QcJsonPath);
	LOGINFO(" ======================================== Command line information ======================================== ");


	if (ACCESS(inPath.c_str(), 0) == -1) { LOGERROR("[FilePath] --  InputPath {:s} No exits !", inPath); exit(-1); };
	if (ACCESS(HardWareJsonPath.c_str(), 0) == -1) { LOGERROR("[FilePath] --  HardWareJsonPath {:s} No exits !", HardWareJsonPath); exit(-1); };
	if (ACCESS(QcJsonPath.c_str(), 0) == -1) { LOGERROR("[FilePath] --  QcJsonPath {:s} No exits !", QcJsonPath); exit(-1); };

	// 调用外部参数类
	ReadOutParam OutParam(HardWareJsonPath, QcJsonPath);
	// Qc外部参数接口
	json QcJson = OutParam.Impl_ReadOutParam_QcJsonObj();
	// 硬件外部参数接口 & 初始化部分全局变量
	json HardWareJson = OutParam.Impl_ReadOutParam_HardWareJsonObj();


	/*2、针对于文件名进行分析*/
	string Suffix = getSuffix(inPath);
	FileCompress compress;

	string decompressPath = inPath;
	bool compressflag = false;
	if (Suffix == ".zip" or Suffix == ".bz2")
	{
		compressflag = true;
		//string CompressFlag = HardWareJson["Write"]["CompressFlag"];
		string CompressFlag = Suffix;
		decompressPath = compress.Decompress(inPath, CompressFlag);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] -- Radar Data Decompress OK，Running Time is {:s}s", TimesRecord);
	}

	string TempFileName = decompressPath;

	string& TempTimeStamp = RadarData::get_cite_timeStamp();
	FileOperation TempFileOper;
	string TempFileType = TempFileOper.Judge_File_Type(decompressPath, TempTimeStamp);
	TimesRecord = RunTime::ELAPSEDTIME(afterTime);
	LOGINFO("[Process] --  Radar ReadOutParam Finish, Running Time is {:s}s", TimesRecord);
	DataProcessing_Meteorology(QcJson, HardWareJson, TempFileType, TempFileName, OutCanPath, OutRawPath);
	TimesRecord = RunTime::ELAPSEDTIME(afterTime);
	if (compressflag == true)
		compress.tryDeleteFile(decompressPath);
	LOGINFO("[Process] -- Radar Read Write Qc ALL Finish, Running Time is {:s}s", TimesRecord);
	spdlog::set_pattern("[%Y-%m-%d %H:%M:%S] [%l] [%n] - <%@>,%v");
	spdlog::drop_all();
	return 0;
}

