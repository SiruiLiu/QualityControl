#include "RadarRWProcedure.h"
/// <summary>
/// 数据解析模块
/// </summary>
/// <param name="strFileType">待解析的数据类型，Raw or bin</param>
/// <param name="strFileName"></param>
/// <returns>格式判断标志</returns>
bool ImplRadarAnalysisFunc(string strFileType, string strFileName)
{
	auto afterTime = std::chrono::steady_clock::now();
	string TimesRecord;
	ReadRadarData readRadar;
	bool bDataFlag;
	if (strFileType == "bin") //TODO：修改，待优化项目
	{
		//readRadar.Impl_ReadRadarData_ReadBin(strFileName, 1);
		readRadar.Impl_ReadRadarData_ReadBin(strFileName);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Read Original bin Finish, Running Time is {:s}s", TimesRecord);

	}
	else
	{
		RadarData::set_beamNumList(GlobalParam::beamNumList);
		FILE* TempFile = fopen(strFileName.c_str(), "rb");
		GenericHeader TempGenericHeader;
		fread(&TempGenericHeader, sizeof(GenericHeader), 1, TempFile);
		fclose(TempFile); TempFile = nullptr;
		bool bDataFlag = TempGenericHeader.Flag == 0x4D545353;
		LOGINFO("[Inside] -- Read Standard Data Flag = {:d} [1-New,0-Old]", bDataFlag);
		if (bDataFlag)
		{
			readRadar.Impl_ReadRadarData_ReadNewStandard(strFileName);
			TimesRecord = RunTime::ELAPSEDTIME(afterTime);
			LOGINFO("[Process] --  Read NewStandard Format, Running Time is {:s}s", TimesRecord);
		}
		else
		{
			readRadar.Impl_ReadRadarData_ReadStandard(strFileName);
			TimesRecord = RunTime::ELAPSEDTIME(afterTime);
			LOGINFO("[Process] -- Read OldStandard Format, Running Time is {:s}s", TimesRecord);
		}
	}
	return bDataFlag;
}

/// <summary>
/// 雷达Raw数据写出模块，包含压缩功能
/// </summary>
/// <param name="data_RadarData">雷达数据集合</param>
/// <param name="OutRawPath">输出路径</param>
/// <param name="hardWareJson">写出所需要的配置json</param>
/// <returns>正常返回0</returns>
int ImplWriteRawDataFunc(SVariableData& data_RadarData, string OutRawPath, json hardWareJson)
{
	auto afterTime = std::chrono::steady_clock::now();
	string TimesRecord;
	WriteRadarData writeRadar;
	if (hardWareJson["CompressFlag"] == "None")
	{
		writeRadar.Impl_WriteRadarData_WriteRawNewStandard(data_RadarData, hardWareJson, OutRawPath, "raw");
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Inside] -- Wirte Raw Data Finish, Running Time is {:s}s", TimesRecord);
	}
	else if (hardWareJson["CompressFlag"] == ".zip")
	{
		SVariableData data_RadarData1 = data_RadarData;
		writeRadar.Impl_WriteRadarData_WriteRawNewStandard_zip(data_RadarData1, hardWareJson, OutRawPath, "raw");
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Inside] -- Compree is [{:s}] Wirte Raw Data  Finish, Running Time is {:s}s", hardWareJson["CompressFlag"], TimesRecord);
	}
	else
	{
		SVariableData data_RadarData1 = data_RadarData;
		writeRadar.Impl_WriteRadarData_WriteRawNewStandard_FromCache(data_RadarData1, hardWareJson, OutRawPath, "raw");
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Inside] -- Compree is [{:s}] Wirte Raw Data  Finish, Running Time is {:s}s", hardWareJson["CompressFlag"], TimesRecord);
	}


	return 0;
}

/// <summary>
/// 雷达Can数据写出模块，包含压缩功能
/// </summary>
/// <param name="data_RadarData">质控后的雷达数据集合</param>
/// <param name="OutCanPath">输出路径</param>
/// <param name="hardWareJson">写出所需要的配置json</param>
/// <param name="bDataFlag">新旧偏移的判断标志</param>
/// <returns>>正常返回0</returns>
int ImplWriteCanDataFunc(SVariableData& data_RadarData, string OutCanPath, json hardWareJson, bool bDataFlag)
{
	auto afterTime = std::chrono::steady_clock::now();
	string TimesRecord;
	WriteRadarData writeRadar;
	if (hardWareJson["CompressFlag"] == "None")
	{
		writeRadar.Impl_WriteRadarData_WriteCanNewStandard(data_RadarData, hardWareJson, bDataFlag, OutCanPath, "can");

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Inside] -- Wirte Can Data Finish, Running Time is {:s}s", TimesRecord);
	}
	else if (hardWareJson["CompressFlag"] == ".zip")
	{
		
		writeRadar.Impl_WriteRadarData_WriteCanNewStandard_zip(data_RadarData, hardWareJson, OutCanPath, "can");
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Inside] -- Compree is [{:s}] Wirte Can Data  Finish, Running Time is {:s}s", hardWareJson["CompressFlag"], TimesRecord);
	}
	else
	{

		writeRadar.Impl_WriteRadarData_WriteCanNewStandard_FromCache(data_RadarData, hardWareJson, bDataFlag, OutCanPath, "can");
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Inside] -- Compree is [{:s}] Wirte Can Data  Finish, Running Time is {:s}s", hardWareJson["CompressFlag"], TimesRecord);
	}
	return 0;
}
