#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"

using json = nlohmann::json;


class BeamCorrect
{
public:
	BeamCorrect(json & Qcjson);
	~BeamCorrect();
	int Impl_BeamCorrect_Func(vector<vector<vector<float>>>& indbz, vector<vector<vector<float>>>& inCc, vector<vector<vector<float>>>& inZdr);

private:
	int _isDbzCalibrate = 1;
	int _isZdrCalibrate = 1;
	int _isCcCorrecte = 1;
};