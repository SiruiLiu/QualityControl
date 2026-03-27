#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../Tools/cnpy.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../Tools/UtilInclude.h"
#include "../../../GlobalVariable/RadarSingleton.h"
using json = nlohmann::json;

class Resolution
{
public:
	Resolution(int el, int az, int bin, json& param);
	void RiseResolution(float srcResolution, SVariableData& srcData, std::vector<std::vector<float>>& el_azList, float newResolution, float resThreshold);
	void ReduceResolution(float srcResolution, SVariableData& srcData, std::vector<std::vector<float>>& el_azList, float newResolution);
public:
	std::tuple<int, float, int, float> get_az_index(vector<float>& srcAzList, float dstAzValue);
	float calculate_weight(float leftValue, float leftDistance, float rightValue, float rightDistance, float step);
	void changeRadialData(Vec3D<float>::Type& originalData, Vec3D<float>::Type& newdata, int elIndex, int azIndex, int rangeNum, int lAzIdx, int rAzIdx, float lDistance, float rDistance, float step);

	void changeRadialData_VelOrDp(Vec3D<float>::Type& originalData, Vec3D<float>::Type& newdata, int elIndex, int azIndex, int rangeNum, int lAzIdx, int rAzIdx, float lDistance, float rDistance, float step, float param);

	void changeRadialData_Vel(Vec3D<float>::Type& originalData, Vec3D<float>::Type& newdata, int elIndex, int azIndex, int rangeNum, int lAzIdx, int rAzIdx, float lDistance, float rDistance, float param);

	// reduce resolution
	std::vector<float> calc_bin_data(std::vector<int>& indexVec, Vec3D<float>::Type& srcData, int curEl, int MaxRange);
	std::vector<float> calc_bin_data_VelOrDp(std::vector<int>& indexVec, Vec3D<float>::Type& srcData, int curEl, int MaxRange, float param);
	std::vector<int> get_az_index_list(std::vector<float>& azList, float azAngle, float step);
	void initializeDataDimension(SVariableData& data, int el, int az, int range);
private:
	int _elNum;
	int _azNum;
	int _binNum;
	float _vel_sth;
	float _step;
	float _newResolution;
};