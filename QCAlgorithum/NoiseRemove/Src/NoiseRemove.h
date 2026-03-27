#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"


struct parameters_velDifferRemove
{
	int medianRange = 3;
	int medianThreshold = 6;
	float medianRatio = 0.14;
};

struct parameters_snrVelRemove
{
	float st1 = 0;
	float st2 = 0;
	float vt = 9;
	int azWinds = 1;
	int binWinds = 5;
};

#define PI 3.1415926
typedef unsigned char uint8_t;

using json = nlohmann::json;

class NoiseRemove
{
public:
	NoiseRemove() {};
	NoiseRemove(json & noiseparameters);

	NoiseRemove(json& noiseparameters, int Switch);

	/*速度差值滤除*/
	void Impl_VelDifferRemoveAll(SVariableData& radar_data);

	/*信噪比滤除*/
	//对一个特定图进行信噪滤除
	int Impl_SnrRemoveSingle(vector<vector<vector<float>>>& inArr);
	//对一个图及所有其他图统一进行信噪滤除(加速）
	int Impl_SnrRemoveAll(SVariableData& radar_data);
	//进行比例阈值滤除
	void Impl_RatioThrRemoveAll(SVariableData& radar_data);

	//混合方法
	void Impl_SnrVelStd_Remove(vector<vector<vector<float>>>& inVelnoGrob, vector<vector<vector<float>>>& inDbznoGrob,SVariableData& radar_data);

private:
	std::vector<std::vector<std::vector<float>>> GetOptimalVelStd(std::vector<std::vector<std::vector<float>>>& inVel);

private:
	int _noiseOffset = 5;
	std::vector<short> _noiseList;
	parameters_snrVelRemove _parameterSnrVelRemove;
	parameters_velDifferRemove _parameterVelDifRemove;

	int _elnum;
	int _aznum;
	int _binnum;

};

