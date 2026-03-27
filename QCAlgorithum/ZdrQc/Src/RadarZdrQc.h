#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"

using json = nlohmann::json;

class RadarZdrQc
{
public:

	bool flag = true;
	RadarZdrQc(json &Qcjson);

	/*Zdr方位滤波*/
	std::vector<std::vector<std::vector<float>>> Impl_ZdrAzimuthFilter(
		const std::vector<std::vector<std::vector<float>>>& inZdr);

	void Impl_OverallOutliersFilter(std::vector<std::vector<std::vector<float>>>& inZdr);

	std::vector<std::vector<std::vector<float>>> Impl_OutliersHandler(const std::vector<std::vector<std::vector<float>>>& inZdr);

	std::vector<std::vector<std::vector<float>>> Impl_ZdrSmoothing(
		const std::vector<std::vector<std::vector<float>>>& inZdr,
		const std::vector<std::vector<std::vector<float>>>& inSnr);

	std::vector<std::vector<std::vector<float>>> Impl_ZdrSmoothing(const std::vector<std::vector<std::vector<float>>>& inZdr);

private:

	int _elnum;			//仰角层数
	int _aznum;			//方位角个数
	int _binnum;		//距离库数

	float _MeanDiffVpt = 0.5;
	float _VarVpt01 = 4;
	float _VarVpt02 = 6;
	float _VarVpt03 = 10;
};
