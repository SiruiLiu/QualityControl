#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"

using json = nlohmann::json;


class SuperResolution
{
public:
	SuperResolution(const json& QcJson, const std::vector<std::vector<std::vector<float>>>& inDbz);


public:
	/*对所有7个常规特征量进行超分辨*/
	std::vector<std::vector<float>> Impl_ProcessAll(SVariableData& radar_data, int method);

	/*单一一个特征量进行超分辨 (自定义超分辨）*/
	void Impl_ProcessSingle(std::vector<std::vector<std::vector<float>>>& inData, int method);


private:

	int _elnum;
	int _aznum;
	int _binnum;
	std::string _type;
	float _minAngleDiff{ 0.0 };
	std::vector<std::vector<std::vector<float>>> _originalDbz;

	bool SignCheck(float a, float b);

	void DataSuperResolution_Mean_All_CAN(SVariableData& radar_data);

	void DataSuperResolution_Cc_Mean(SVariableData& radar_data);

	void DataSuperResolution_Mean_Dbz_All_CAN(SVariableData& radar_data);

	std::vector<std::vector<float>> DataSuperResolution_Complex_All_CAN(const std::vector<std::vector<std::vector<float>>>& inVel,
		const std::vector<std::vector<std::vector<float>>>& inDp,
		const std::vector<std::vector<std::vector<float>>>& inDbz, SVariableData& radar_data);

	void DataSuperResolution_Dbt_CAN(SVariableData& radar_data);

	void DataSuperResolution_Mean_Dbz_All_RAW(SVariableData& radar_data);

	std::vector<std::vector<float>> DataSuperResolution_Complex_All_RAW(const std::vector<std::vector<std::vector<float>>>& inVel,
		const std::vector<std::vector<std::vector<float>>>& inDp,
		const std::vector<std::vector<std::vector<float>>>& inDbz, SVariableData& radar_data);

	/*超分辨-均值法-RAW文件(CC,WID, DBZ, SNR, ZDR, KDP, DBT)*/
	void DataSuperResolution_Mean_All_RAW(SVariableData& radar_data);

	/*对DBT进行单独超分辨-RAW文件*/
	void DataSuperResolution_Dbt_RAW(SVariableData& radar_data);


private:
	/*单一一个特征量进行超分辨 (自定义超分辨）- 复数域方法*/
	void DataSuperResolution_Complex_Single(std::vector<std::vector<std::vector<float>>>& inData);

	/*单一一个特征量进行超分辨 (自定义超分辨）- 均值方法*/
	void DataSuperResolution_Mean_Single(std::vector<std::vector<std::vector<float>>>& inData);


};