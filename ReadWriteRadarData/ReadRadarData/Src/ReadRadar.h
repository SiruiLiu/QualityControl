#pragma once

#include "../Config/ReadFormatConfig.h"
#include "../../WriteRadarData/Config/WriteFormatConfig.h"
#include "../../ReadWriteCommonModule/Config/CommonStruct.h"
#include "../../ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../ReadWriteCommonModule/Src/RadarData.h"
#include "../../../Tools/UtilInclude.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "ReadRadarBin.h"
#include "../../../GlobalVariable/RadarSingleton.h"

template <typename T>
void InitializeVec3(vector<vector<vector<T>>>& vec3, int x, int y, int z)
{
	vec3.resize(x);
	for (auto& vec2 : vec3)
	{
		vec2.resize(y);
		for (auto& vec1 : vec2)
		{
			vec1.resize(z,NanValue);
		}
	}
}

template <typename T>
void InitializeVec3(vector<vector<vector<T>>>& vec3, int x, int y)
{
	vec3.resize(x);
	for (auto& vec2 : vec3)
	{
		vec2.resize(y, NanValue);
	}
}

class ReadRadarData : public RadarData
{
public:
	/* .bin 文件解析接口函数*/
	void Impl_ReadRadarData_ReadBin(string fileName, int polar);
	/* .bin 文件解析接口函数 -- New Analysis*/
	void Impl_ReadRadarData_ReadBin(const string fileName);
	/* .raw 标准格式数据解析接口函数*/
	void Impl_ReadRadarData_ReadStandard(string fileName);
	/* .raw 新标准格式数据解析接口函数*/
	void Impl_ReadRadarData_ReadNewStandard(string fileName);
};
