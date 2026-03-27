#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"

using json = nlohmann::json;


class AttenuationCorrection
{

public:
	AttenuationCorrection() {};

	void Impl_DbzAttCorrection(std::vector<std::vector<std::vector<float>>>& inDbz);

	void Impl_AttCorrectionByKdp(json QcJson,
		std::vector<std::vector<std::vector<float>>>& inDbz,
		std::vector<std::vector<std::vector<float>>>& inZdr,
		std::vector<std::vector<std::vector<float>>>& inKdp);

private:
	std::vector<std::vector<std::vector<float>>> CalculatePIA(const std::vector<std::vector<std::vector<float>>>& inDbz);

	void PIASmoothProcess(const std::vector<std::vector<std::vector<float>>>& inDbz, std::vector<std::vector<std::vector<float>>>& piaList);

	void AddAttenuationToDbz(std::vector<std::vector<std::vector<float>>>& inDbz,
		std::vector<std::vector<std::vector<float>>>& piaList);


private:

	int _isAttCorrection = 0;


	int _elnum{ 0 };
	int _aznum{ 0 };
	int _binnum{ 0 };

};