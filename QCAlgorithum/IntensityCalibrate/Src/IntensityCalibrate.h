#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../Tools/json.hpp"
using json = nlohmann::json;

class Calibrate
{
public:
	Calibrate(json QcJson);
	void Impl_DbzCalibrate(std::vector<std::vector<std::vector<float>>>& inDbz, std::vector<std::vector<std::vector<float>>>& inDbt);

private:
	float _factor = -70.0;
};

