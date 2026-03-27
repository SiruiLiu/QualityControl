#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"



class GroundSuppression
{
public:
	GroundSuppression() {};

	void Impl_ClutterRemove_Zdr(std::vector<std::vector<std::vector<float>>> dpfloat, 
						SVariableData& radar_data, const std::vector<float>& elVList);

	//一元化
	template <typename T>
	static T GetLimits(std::vector<T>& var_list);


private:
	//计算dpfloat标准差
	std::vector<std::vector<std::vector<float>>> ComputeStdDeviation(const std::vector<std::vector<std::vector<float>>>& dpfloat);

	//计算zdr方差
	std::vector<std::vector<std::vector<float>>> ComputeVariance(const std::vector<std::vector<std::vector<float>>>& inZdr);

	//计算强度差
	std::vector<std::vector<std::vector<float>>> ComputeIntenseDiff(const vector<vector<vector<float>>>& inDbz, const std::vector<float>& elV);

private:
	int _elnum{ 0 };
	int _aznum{ 0 };
	int _binnum{ 0 };												

};



//可同时支持short和float类型的转换
template <typename T>
T GroundSuppression::GetLimits(std::vector<T>& var_list)
{
	std::sort(var_list.begin(), var_list.end());
	int mid_index = var_list.size() / 2;
	auto lHalf = std::next(var_list.begin(), mid_index / 2);
	auto rHalf = std::next(var_list.begin(), mid_index + mid_index / 2);

	T res;

	T left_mid = *lHalf;
	T right_mid = *rHalf;
	res = (right_mid - left_mid) * 1.5 + right_mid;
	cout << "res ==========  " << res << endl;
	return res;
}