#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../Tools/json.hpp"

struct Parameters_DbzRemovingBurr1
{
	int isRemovingBurr = 0;
	float ratioAll = 0.7;
	float ratioR = 0.5;
	float ratioAz = 0.5;
	int box_az = 2;
	int box_r = 11;
};

using json = nlohmann::json;

class RadarCcQc
{
public:


	RadarCcQc(json& Qcjson, int CcSwitch);

	std::vector<std::vector<std::vector<float>>> Impl_RadarCcQc_func(const std::vector<std::vector<std::vector<float>>>& inSnr, std::vector<std::vector<std::vector<float>>>& rawCc);
	std::vector<std::vector<std::vector<float>>> Impl_RadarCcQc_func2(std::vector<std::vector<std::vector<float>>>& rawCc);

private:
	int _elnum;			//仰角层数
	int _aznum;			//方位角个数
	int _binnum;		//距离库数

	int _CcSqrt = 1;
	float _SnrCorrectCc = 0.9;

	int _SubjectivityFlag = 0;

	//新版仅异常点处理参数
	float _RemoveThr = 0.9;
	float _RemoveRatio = 0.7;

	vector<float> _CCException;
	vector<float> _CCStandard;
	vector<float> _zeorHeight;


	vector<float> _ellist;

	std::vector<std::vector<std::vector<float>>> Impl_BinRestrainShake(const std::vector<std::vector<std::vector<float>>>& boxCc);
	std::vector<std::vector<std::vector<float>>> Impl_RatioRemove(const std::vector<std::vector<std::vector<float>>>& boxCc);

	void Impl_CcCalibrateBySnr(const std::vector<std::vector<std::vector<float>>>& inSnr, std::vector<std::vector<std::vector<float>>>& rawCc);
	void Impl_CcSqtr(const std::vector<std::vector<std::vector<float>>>& inSnr, std::vector<std::vector<std::vector<float>>>& rawCc);
	std::vector<std::vector<std::vector<float>>> Subjectivity(std::vector<std::vector<std::vector<float>>>& Cc);
	float ConstrainCount(float DataValue, float DataMin, float DataMax, float StandardMin, float StandardMax);
};