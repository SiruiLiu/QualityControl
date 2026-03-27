#pragma once

#include "../Config/WriteFormatConfig.h"
#include "../../ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../ReadWriteCommonModule/Config/CommonStruct.h"
#include "../../ReadWriteCommonModule/Src/RadarData.h"
#include "../../ReadRadarData/Config/ReadFormatConfig.h"
#include "../../../Tools/UtilInclude.h"
#include "../../FileCompress/Src/FileCompress.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../../ReadRadarData/Src/ReadRadar.h"
#include "../../../Tools/RunTimeRecord.h"

#include "../../../Tools/json.hpp"
using json = nlohmann::json;
template <typename T>
vector<vector<vector<T>>> ConvertVector(const vector<vector<vector<T>>>& src)
{
	if (src.empty())
		return vector<vector<vector<T>>>();;
	size_t x = src.size();
	size_t y = src[0].size();
	size_t z = src[0][0].size();
	vector<vector<vector<T>>> dst(y, vector<vector<T>>(x, vector<T>(z, 0)));

	for (size_t i = 0; i < y; i++)
	{
		for (size_t j = 0; j < x; j++)
		{
			for (size_t k = 0; k < z; k++)
			{
				dst[i][j][k] = src[j][i][k];
			}
		}
	}
	return dst;
}

struct  PosELBegEnd
{
	int Begindex = 0;
	int Endindex = 0;
};


class WriteRadarData : public RadarData
{
public:
	/* 新标准格式公共信息头*/
	bool Impl_WriteRadarData_WriteNewDataFormat(
		NewGenericHeader& genericheader,
		NewSiteConfig& siteConfig,
		NewTaskConfig& taskConfig,
		vector < NewBeamConfig>& beamConfig,
		NewSubPulseConfig& subpulseConfig,
		vector<NewCutConfig>& allnewcutconfig,
		json WriteJsonObj, string fileType);

	/* Can 新标准格式输出接口函数 */
	void Impl_WriteRadarData_WriteCanNewStandard(SVariableData& data_RadarData, json writeJsonObj, bool isFormNew, string fileName, string fileType);

	/* Raw 新标准格式输出接口函数 */
	void Impl_WriteRadarData_WriteRawNewStandard(SVariableData& data_RadarData, json writeJsonObj, string fileName, string fileType);

	/*检查写出参量类型*/
	bool Impl_WriteRadarData_CheckCharacterParam(string& strParam);

	/* 距离库限制 */
	void Impl_WriteRadarData_RangeFilter(vector<float>& elData, vector<int>& rangeData, int iLimit);

	/* Can 新标准格式输出接口函数[无can文件] */
	void Impl_WriteRadarData_WriteCanNewStandard_FromCache(SVariableData& data_RadarData, json writeJsonObj, bool isFormNew, string fileName, string fileType);

	/* Can 新标准格式输出接口函数 */
	void Impl_WriteRadarData_WriteRawNewStandard_FromCache(SVariableData& data_RadarData, json writeJsonObj, string fileName, string fileType);



	void Impl_WriteRadarData_WriteCanNewStandard_FromCache_zip(SVariableData& data_RadarData, json writeJsonObj, string fileName, string fileType);

	void Impl_WriteRadarData_WriteCanNewStandard_zip(SVariableData& data_RadarData, json writeJsonObj, string fileName, string fileType);

	void Impl_WriteRadarData_WriteRawNewStandard_zip(SVariableData& data_RadarData, json writeJsonObj, string fileName, string fileType);

};
