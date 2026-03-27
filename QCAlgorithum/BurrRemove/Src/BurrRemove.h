#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"



class BurrRemoval
{
public:
	std::vector<std::vector<std::vector<float>>> Impl_DbzRemovingBurr_All(SVariableData& radar_data);

	std::vector<std::vector<std::vector<float>>> Impl_DbzRemovingBurr_Single(const std::vector<std::vector<std::vector<float>>>& inArr);

};
