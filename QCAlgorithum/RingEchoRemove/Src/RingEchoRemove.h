#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../Tools/cnpy.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../Tools/UtilInclude.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../../../Tools/RunTimeRecord.h"
#include "../Config/RingEchoRemoveConfig.h"

using json = nlohmann::json;




class RingEchoRemove
{
public:
	RingEchoRemove(const json& param, const std::vector<int>& rangeList);
	~RingEchoRemove() {}
public:

	Vec3D<unsigned char>::Type Impl_RingEchoRemove(const Vec3D<float>::Type& arrDp, const Vec3D<float>::Type& arrSnr);

private:
	std::vector<float> genericThresholdList(float min, float max, int32_t pointNum);
	float calcTraitCircStd(const Vec3D<float>::Type& inSnr, int32_t el, int32_t az, int32_t bin);
	Vec3D<unsigned char>::Type echoRemove(const Vec3D<float>::Type& arrSnr);
	void genericSinCosList(const Vec3D<float>::Type& inDp, float high = 180, float low = -180);
private:
	int32_t _elNum;
	int32_t _azNum;
	int32_t _MaxbinNum;
	vector<int> _RangeList;
	RemoveConfig _config;
	std::vector<float> _dpLimit;
	std::vector<std::vector<std::vector<unsigned char>>> _removeFlagList; // ÂË³ý±ê¼Ç
	std::vector<std::vector<std::vector<float>>> _sinList;
	std::vector<std::vector<std::vector<float>>> _cosList;
};