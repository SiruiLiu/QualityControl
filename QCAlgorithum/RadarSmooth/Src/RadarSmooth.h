#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../GlobalVariable/RadarSingleton.h"

using json = nlohmann::json;



class RadarSmooth
{
public:
	RadarSmooth(json QcJson);
	~RadarSmooth();
	int Impl_RadarSmooth_Func(SVariableData& radar_data, const vector<vector<vector <float>>>& hvMax, const vector<vector<vector <float>>>& PhidpMax, bool zdrsmooth = true);

private:
	float _pim = 3.141592653;
	int _az_winds = 0;
	int _bin_winds = 5;
	int _SnrVpt1 = 10;
	int _SnrVpt2 = 20;
	map<string, float> _DataMeanDiffVpt;
	map<string, float> _DataMeanDiffOffset;

	/*复数平滑内部接口*/
		/* 复数 转雷达数据*/
	std::vector<std::vector<std::vector<float>>> ComplexSmoothImpl(
		const std::vector<std::vector<std::vector<float>>>& radar_data,
		const std::vector<std::vector<std::vector<float>>>& Snrdata,
		float MeanDiff, float DiffOffset, const vector<vector<vector <float>>>& Max);
	/*vel、Phidp转复数*/
	std::vector<std::vector<std::vector<std::complex<double>>>> RadarComplex(const std::vector<std::vector<std::vector<float>>>& radar_data, const vector<vector<vector <float>>>& Max);
	/* 复数 转雷达数据*/
	std::vector<std::vector<std::vector<float>>> ComplexRadar(
		const std::vector<std::vector<std::vector<std::complex<double>>>>& complex_data,
		const std::vector<std::vector<std::vector<float>>>& radar_data, const vector<vector<vector <float>>>& Max);
	/*复数平滑*/
	std::vector<std::vector<std::vector<std::complex<double>>>> complexDataSmooth(const std::vector<std::vector<std::vector<std::complex<double>>>>& complex_data,
		const std::vector<std::vector<std::vector<float>>>& radar_data,
		const std::vector<std::vector<std::vector<float>>>& Snrdata,
		float MeanDiff, float DiffOffset, const vector<vector<vector <float>>>& Max);
	/*正常数据平滑-Snr*/
	std::vector<std::vector<std::vector<float>>> BasicDataSmooth_Snr(const std::vector<std::vector<std::vector<float>>>& radardata);
	/*使用snr对齐做限制*/
	std::vector<std::vector<std::vector<float>>> BasicDataSmooth(const std::vector<std::vector<std::vector<float>>>& radar_data, const std::vector<std::vector<std::vector<float>>>& Snrdata, float MeanDiff, float DiffOffset);
};