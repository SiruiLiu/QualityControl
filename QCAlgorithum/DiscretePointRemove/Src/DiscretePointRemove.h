#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"

using json = nlohmann::json;
typedef unsigned char uint8_t;

class DiscretePointRemove
{

public:
	DiscretePointRemove(json Qcjson);

	/*对所有面一次滤除接口函数*/
	void Impl_RemoveAll(SVariableData& radarData);

	int Impl_RemoveAll_AzEl(SVariableData& radarData);

	/*对Dp面单一滤除并转float类型接口函数*/
	std::vector<std::vector<std::vector<float>>> Impl_RemoveDp(vector<vector<vector<float>>>& inDp);

private:
	/*小范围连通域除去函数*/
	void SmallRegionPointsRemove(cv::Mat& Src, cv::Mat& Dst, int AreaLimit, int CheckMode, int NeihborMode);
private:

	int _elnum;
	int _aznum;
	int _discrete_area;
};
