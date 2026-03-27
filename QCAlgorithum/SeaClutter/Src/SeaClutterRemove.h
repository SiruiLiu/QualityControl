#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../Tools/cnpy.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../Tools/UtilInclude.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../Config/SeaClutterRemoveConfig.h"


using json = nlohmann::json;



class SeaClutterRemove
{
public:
	SeaClutterRemove(const json& paramJson, const Vec1D<int>::Type& rangeList, const Vec1D<float>::Type& elList, const Vec2D<float>::Type& azList, float resolution);
	~SeaClutterRemove() {};

public:
	Vec3D<unsigned char >::Type Impl_SeaClutterRemove(const Vec3D<float>::Type& arrDbz, const Vec3D<float>::Type& arrVelV,
		const Vec3D<float>::Type& arrCc, const Vec3D<float>::Type& arrDp);
private:
	void paresJson(const json& paramJosn);

	void initialize();

	void calcTrait(const Vec3D<float>::Type& arrDbz, const Vec3D<float>::Type& arrVelV,
		const Vec3D<float>::Type& arrCc, const Vec3D<float>::Type& arrDp);

	float findHistProb(const float histData, const string& name);
	std::pair<int, int> get_range(int cur, int max, int step);
	float get_std_data(const Vec3D<float>::Type& data, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
		int az_winds, int range_winds, bool negatives, float extra = 360.0f);
	float get_avg_data(const Vec3D<float>::Type& data, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
		int az_winds, int range_winds);
	float get_fobp_data(const Vec3D<float>::Type& indBz, const Vec3D<float>::Type& inVelv, const int maxEl, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
		int az_winds, int range_winds, float resolution);
	float get_fobp_type(std::vector<std::vector<std::vector<float>>>& indBz, std::vector<std::vector<std::vector<float>>>& inVelv, const int maxEl, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
		int az_winds, int range_winds, float resolution);
	int get_index_by_angle(float angle, const std::vector<float>& dataList);
	float get_logdata(float dp_std, float cc_avg, float fobp);

	int _elnum;
	int _aznum;
	int _Maxbinnum;
	vector<int > _Rangelist;
	vector<float> _ElList;
	vector<vector<float>> _AzList;
	float _resolution = 30;

	STWindow _fobpWind{ 2,5 };
	STWindow _phidpWind{ 0,5 };
	STWindow _cc_avgWind{ 2,5 };
	int _isRestrictAz = 1;
	float _startAz = 30;
	float _endAz = 220;
	float _elAngleLimit = 4;
	SWeight _weight;
	float _filterThreshold = 0;


	int _elLimitIndex;
	std::vector<std::vector<std::vector<unsigned char>>> _removePointVec;
};