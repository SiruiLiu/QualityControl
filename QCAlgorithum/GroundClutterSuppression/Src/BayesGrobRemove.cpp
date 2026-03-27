#include "BayesGrobRemove.h"


//-------------------------------------------------------------------------------------------------------------
BayesGrobRemove::BayesGrobRemove(const json& jsonObj, float Factor, int bCalibrate, const vector<vector<float>>& NoiseList, const Vec1D<int32_t>::Type& rangeList)
{
	_Factor = Factor;
	_bBeforeCalibrate = bCalibrate;
	json paramObj = jsonObj["isGrobRemove_01"];

	_distanceLimit = paramObj.value("DistanceLimit", _distanceLimit);
	_angle = paramObj.value("Angle", _angle);
	_lowRangeLimit = paramObj.value("LowRangeLimit", _lowRangeLimit);
	_highRangeLimit = paramObj.value("HighRangeLimit", _highRangeLimit);
	_weightRemoveSpikeOrWide = paramObj.value("WeightRemoveSpikeOrWide", _weightRemoveSpikeOrWide);
	// 开窗大小参数  TODO：杨注释：暂无法赋予默认值
	_textureWind.AzWind = paramObj["Window"].value("TextureWindAz", 2);
	_textureWind.BinWind = paramObj["Window"].value("TextureWindBin", 5);
	_phidpWind.AzWind = paramObj["Window"].value("PhidpWindAz", 0);
	_phidpWind.BinWind = paramObj["Window"].value("PhidpWindBin", 5);
	_velvWind.AzWind = paramObj["Window"].value("VelvWindAz", 0);
	_velvWind.BinWind = paramObj["Window"].value("VelvWindBin", 10);
	_zdrWind.AzWind = paramObj["Window"].value("ZdrWindAz", 2);
	_zdrWind.BinWind = paramObj["Window"].value("ZdrWindBin", 5);
	_zdrBeamDiffWind.AzWind = paramObj["Window"].value("ZdrBeamDiffWindAz", 5);
	_zdrBeamDiffWind.BinWind = paramObj["Window"].value("ZdrBeamDiffWindBin", 5);
	_phidpBeamDiffWind.AzWind = paramObj["Window"].value("DpBeamDiffWindAz", 5);
	_phidpBeamDiffWind.BinWind = paramObj["Window"].value("DpBeamDiffWindBin", 5);

	// 不饱和脉压相关参数
	_pulseParam.ZdrStdValue = paramObj["UnsaturatedPulsePressure"].value("ZdrStd", _pulseParam.ZdrStdValue);
	_pulseParam.ValidPoint = paramObj["UnsaturatedPulsePressure"].value("ValidPoint", _pulseParam.ValidPoint);
	_pulseParam.MinZdrThreshold = paramObj["UnsaturatedPulsePressure"].value("ZdrMinThresholdValue", _pulseParam.MinZdrThreshold);
	_pulseParam.MaxZdrThreshold = paramObj["UnsaturatedPulsePressure"].value("ZdrMaxThresholdValue", _pulseParam.MaxZdrThreshold);
	_pulseParam.PhidpThreshold = paramObj["UnsaturatedPulsePressure"].value("PhidpThresholdValue", _pulseParam.PhidpThreshold);
	_pulseParam.Cycle = paramObj["UnsaturatedPulsePressure"].value("Cycle", _pulseParam.Cycle);
	_pulseParam.StandardThreshold = paramObj["UnsaturatedPulsePressure"].value("StandardThresholdValue", _pulseParam.StandardThreshold);

	//阈值
	json thresholdObj = paramObj["BayesParam"];

	_lowSpikeRemoveThreshold = thresholdObj["spike"].value("LowRemoveThresholdValue", _lowSpikeRemoveThreshold);
	_highSpikeRemoveThreshold = thresholdObj["spike"].value("HighRemoveThresholdValue", _highSpikeRemoveThreshold);
	_lowWideRemoveThreshold = thresholdObj["wide"].value("LowRemoveThresholdValue", _lowWideRemoveThreshold);
	_highWideRemoveThreshold = thresholdObj["wide"].value("HighRemoveThresholdValue", _highWideRemoveThreshold);


	// TODO：杨注释：暂无法赋予默认值
	json weightObj = paramObj["Weight"];
	initializeWeight(weightObj, _lowspikeWeight, "spike");
	initializeWeight(weightObj, _lowwideWeight, "wide");
	json highweightObj = paramObj["HighWeight"];
	initializeWeight(highweightObj, _highspikeWeight, "spike");
	initializeWeight(highweightObj, _highwideWeight, "wide");

	_noiseList = NoiseList;
	_RangeList = rangeList;
	_maxRange = _RangeList[0];

}

void BayesGrobRemove::initializeWeight(json weightObj, ThresholdWeight& data, std::string name)
{
	data.TextureWeight = weightObj["Texture"][name];
	data.RvaWeight = weightObj["Rva"][name];
	data.VgzWeight = weightObj["Vgz"][name];
	data.ZdrWeight = weightObj["ZdrStd"][name];
	data.PhidpWeight = weightObj["PhidpStd"][name];
	data.VelvWeight = weightObj["VelvStd"][name];
}



/// <summary>
/// 地物滤除
/// </summary>
/// <param name="arrDbz">强度</param>
/// <param name="arrZdr">差分反射率</param>
/// <param name="arrDp">差分相移</param>
/// <param name="arrVelV">速度垂直分量</param>
/// <param name="elList">仰角列表</param>
/// <param name="rangeList">径向数据</param>
/// <param name="arrDbzV">强度分量</param>
/// <param name="arrVel">速度</param>
/// <param name="arrWid">谱宽</param>
/// <param name="arrWidV">谱宽</param>
/// <param name="arrKdp">差分相移率</param>
/// <param name="arrSnr">信噪比</param>
/// <param name="arrDbt">反射率</param>
Vec3D<unsigned char>::Type BayesGrobRemove::Impl_BayesGrobRemove(const Vec3D<float>::Type& arrDbz, const Vec3D<float>::Type& arrZdr, const Vec3D<float>::Type& arrDp, const Vec3D<float>::Type& arrVelV,
	const std::vector<float>& elList, const Vec3D<float>::Type& Vmax)
{
	_elnum = arrDbz.size();
	_aznum = arrDbz[0].size();
	auto time = std::chrono::steady_clock::now();
	_elDst = _RangeList;
	if (_distanceLimit > 0)
	{
		for (int el = 0; el < elList.size(); ++el)
		{
			_elDst[el] = std::min(_maxRange, int((_distanceLimit * 1000) / (30 * sin(PI * elList[el] / 180))));
		}
	}

	initialize();
	calcTrait(arrDbz, arrZdr, arrDp, arrVelV, elList, Vmax);
	//calcTrait_new(arrDbz, arrZdr, arrDp, arrVelV, elList, Vmax);
	return _removePointVec;
// 	Vec3D<unsigned char>::Type ret = grobRemove(elList, _distanceLimit);
// 	timeStr = RunTime::ELAPSEDTIME(time);
// 	LOGINFO("[Process] ----[BayesGrobRemove grobRemove, Running Time is {:s}s  ---- ]", timeStr);
// 	return ret;
}

/// <summary>
/// 计算特征量
/// </summary>
/// <param name="arrDbz"></param>
/// <param name="arrZdr"></param>
/// <param name="arrDp"></param>
/// <param name="arrVelV"></param>
/// <param name="elList"></param>
/// <param name="rangeList"></param>
/// <param name="testData"></param>
void BayesGrobRemove::calcTrait(const Vec3D<float>::Type& arrDbz, const Vec3D<float>::Type& arrZdr, const Vec3D<float>::Type& arrDp,
	const Vec3D<float>::Type& arrVelV, const std::vector<float>& elList, const Vec3D<float>::Type& Vmax)
{
	int el_limit_index = get_el_index_by_angle(_angle, elList);
	int az_winds = _textureWind.AzWind;
	int range_winds = _textureWind.BinWind;

#pragma omp parallel for schedule(dynamic) //guided
	for (int elIndex = 0; elIndex < _elnum; ++elIndex)
	{
		for (int azIndex = 0; azIndex < _aznum; ++azIndex)
		{
			for (int bin = 0; bin < _elDst[elIndex]/*_RangeList[elIndex]*/; ++bin)
			{
				if (arrDbz[elIndex][azIndex][bin] == NanValue )
					continue;

				float Dbzstd, Zdrstd, Phidpstd, PhidpExstd, VelVstd, VelVExstd, Rva, Vgz, minpdp, minvelv;
				float texture_log, rva_log, vgz_log, zdr_log, dp_log, velv_log, total_log;

				Dbzstd = this->get_std_data(arrDbz, _aznum, _RangeList[elIndex], elIndex, azIndex, bin, _textureWind.AzWind, _textureWind.BinWind, false);
				Zdrstd = this->get_std_data(arrZdr, _aznum, _RangeList[elIndex], elIndex, azIndex, bin, _zdrWind.AzWind, _zdrWind.BinWind, false);
				Phidpstd = this->get_std_data(arrDp, _aznum, _RangeList[elIndex], elIndex, azIndex, bin, _phidpWind.AzWind, _phidpWind.BinWind, false);
				PhidpExstd = this->get_std_data(arrDp, _aznum, _RangeList[elIndex], elIndex, azIndex, bin, _phidpWind.AzWind, _phidpWind.BinWind, true, _pulseParam.Cycle);
				VelVstd = this->get_std_data(arrVelV, _aznum, _RangeList[elIndex], elIndex, azIndex, bin, _velvWind.AzWind, _velvWind.BinWind, false);
				VelVExstd = this->get_std_data(arrVelV, _aznum, _RangeList[elIndex], elIndex, azIndex, bin, _velvWind.AzWind, _velvWind.BinWind, true, 2 * 1 * Vmax[elIndex][azIndex][bin]);
				Rva = arrVelV[elIndex][azIndex][bin];
				Vgz = this->get_vgz_data(arrDbz, _elnum, elList, _bottom_noise_dbz, elIndex, azIndex, bin);

				texture_log = findHistProb(Dbzstd, "texture_std");
				rva_log = findHistProb(Rva, "rva");
				vgz_log = findHistProb(Vgz, "vgz");
				zdr_log = findHistProb(Zdrstd, "zdr_std");
				minpdp = Phidpstd <= PhidpExstd ? Phidpstd : PhidpExstd;
				dp_log = findHistProb(minpdp, "dp_std");
				minvelv = VelVstd <= VelVExstd ? VelVstd : VelVExstd;
				velv_log = findHistProb(minvelv, "vel_std");
				velv_log = velv_log < 0 ? 0 : velv_log;
				bool bCheckZdr = check_diff_avg_zdr(Zdrstd, _pulseParam.ZdrStdValue, arrZdr, _aznum, _RangeList[elIndex], elIndex, azIndex, bin, _zdrBeamDiffWind.AzWind,
					_zdrBeamDiffWind.BinWind, el_limit_index, _lowRangeLimit, _highRangeLimit, _pulseParam.MinZdrThreshold, _pulseParam.MaxZdrThreshold, _pulseParam.ValidPoint);
				bool bCheckDp = check_diff_median_dp(arrDp, _aznum, _RangeList[elIndex], elIndex, azIndex, bin, _phidpBeamDiffWind.AzWind,
					_phidpBeamDiffWind.BinWind, el_limit_index, _lowRangeLimit, _highRangeLimit, _pulseParam.PhidpThreshold, _pulseParam.Cycle);
				total_log = get_sum_log_of_trait(elIndex, bin, el_limit_index, _weightRemoveSpikeOrWide, texture_log, rva_log, vgz_log, zdr_log, dp_log, velv_log, bCheckZdr, bCheckDp);
				float removeValue = 0;
				if (elIndex < el_limit_index) // 低仰角
				{
					removeValue = bin < _weightRemoveSpikeOrWide ? _lowSpikeRemoveThreshold : _lowWideRemoveThreshold;
				}
				else
				{
					removeValue = bin < _weightRemoveSpikeOrWide ? _highSpikeRemoveThreshold : _highWideRemoveThreshold;
				}
				// 认为你是地物点  总和 < 阈值
				_removePointVec[elIndex][azIndex][bin] = total_log > removeValue ? 1 : 0;
			}
		}
	}
}
//-------------------------------------------------------------------------------------------------------------------------------------------------------------------------

// 滤除各参量
Vec3D<unsigned char>::Type BayesGrobRemove::grobRemove(const std::vector<float>& elList, const int distance)
{
	Vec3D<unsigned char>::Type RemoveFlag(_elnum, Vec2D<unsigned char>::Type(_aznum, std::vector<unsigned char>(_maxRange, 0)));
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			bool bRemove = false;
			for (int bin = 0; bin < _elDst[el]; ++bin)
			{
				bRemove = distance > 0 ? (_removePointVec[el][az][bin] == 1 && (bin * 30 * sin(PI * elList[el] / 180) < distance * 1000)) : (_removePointVec[el][az][bin] == 1);
				if (bRemove)
				{
					RemoveFlag[el][az][bin] = 1;
				}
			}
		}
	}
	return RemoveFlag;
}


void BayesGrobRemove::initialize()
{
	this->_allHistSumVec = vector<vector<vector<float>>>(_elnum, vector<vector<float>>(_aznum, vector<float>(_maxRange, NanValue)));
	// 申请滤除点数标记
	this->_removePointVec = vector<vector<vector<unsigned char>>>(_elnum, vector<vector<unsigned char>>(_aznum, vector<unsigned char>(_maxRange, 0)));
	this->_bottom_noise_dbz.resize(_elnum * _aznum * _maxRange);
	bool bReSet = false;
	if (_bBeforeCalibrate == 0)
	{
		if (_noiseList.size() >= 2 && !_noiseList[1].empty())
		{
			std::fill(_bottom_noise_dbz.begin(), _bottom_noise_dbz.end(), _noiseList[1][0]);
			return;
		}
		else
			bReSet = true;
	}
	if (_bBeforeCalibrate > 0 || bReSet)
	{
		for (int i = 0; i < _maxRange; ++i)
		{
			_bottom_noise_dbz[i] = 20.0 * log10(double((i + 1) * 30.0)) + this->_Factor;
		}
	}


}

/// <summary>
/// zdr波束间查验
/// </summary>
/// <param name="std_zdr">zdr标准差</param>
/// <param name="std_Threshold">zdr标准差阈值</param>
/// <param name="arrZdr">zdr数据</param>
/// <param name="maxAz">方位角最大值</param>
/// <param name="maxRange">径向点数最大值</param>
/// <param name="elIndex">仰角下标</param>
/// <param name="azIndex">方位角下标</param>
/// <param name="rangeIndex">径向下标</param>
/// <param name="az_winds">方位角开窗大小</param>
/// <param name="range_winds">径向开窗大小</param>
/// <param name="elLimit">仰角数据</param>
/// <param name="lowElRangeLimit">低仰角径向点限制</param>
/// <param name="highElRangeLimit">高仰角径向点限制</param>
/// <param name="minThreshold">最小阈值</param>
/// <param name="maxThreshold">最大阈值</param>
/// <param name="azPointLimit">有效点数限制</param>
/// <returns></returns>
bool BayesGrobRemove::check_diff_avg_zdr(float std_zdr, float std_Threshold, const Vec3D<float>::Type& arrZdr, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
	int az_winds, int range_winds, int elLimit, int lowElRangeLimit, int highElRangeLimit, float minThreshold, float maxThreshold, int azPointLimit)
{
	int rangeLimit = 0;
	rangeLimit = elIndex < elLimit ? lowElRangeLimit : highElRangeLimit;
	if (rangeIndex >= rangeLimit && rangeLimit > 0)
		return false;
	if (std_zdr > std_Threshold)
		return true;
	int az_start_index = az_winds != 0 ? azIndex - az_winds : azIndex;
	int az_end_index = az_winds != 0 ? azIndex + az_winds : azIndex;
	//az_start_index = std::max(az_start_index, 0);
	//az_end_index = std::min(az_end_index, maxAz - 1);

	int range_start_index = range_winds != 0 ? rangeIndex - range_winds : rangeIndex;
	int range_end_index = range_winds != 0 ? rangeIndex + range_winds : rangeIndex;
	range_start_index = std::max(range_start_index, 0);
	range_end_index = std::min(range_end_index, maxRange - 1);

	float sum_az(0.0f), sum_bin(0.0f);
	int count_az(0), count_bin(0);
	for (int az_index = az_start_index; az_index <= az_end_index; ++az_index)
	{
		float tempAzIndex = (az_index + maxAz) % maxAz;
		float value = arrZdr[elIndex][tempAzIndex][rangeIndex];
		if (value != NanValue)
		{
			sum_az += value;
			count_az++;
		}
	}
	if (count_az < azPointLimit)
		return true;
	for (int bin_index = range_start_index; bin_index <= range_end_index; ++bin_index)
	{
		float value = arrZdr[elIndex][azIndex][bin_index];
		if (value != NanValue)
		{
			sum_bin += value;
			count_bin++;
		}
	}
	float delta = sum_bin / count_bin - sum_az / count_az;
	if (delta < minThreshold || delta > maxThreshold)
		return true;
	return false;
}

bool BayesGrobRemove::check_diff_median_dp(const Vec3D<float>::Type& arrDp, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
	int az_winds, int range_winds, int elLimit, int lowElRangeLimit, int highElRangeLimit, float threshold, float cycle)
{
	int rangeLimit = 0;
	rangeLimit = elIndex < elLimit ? lowElRangeLimit : highElRangeLimit;
	if (rangeIndex >= rangeLimit && rangeLimit > 0)
		return false;
	int az_start_index = az_winds != 0 ? azIndex - az_winds : azIndex;
	int az_end_index = az_winds != 0 ? azIndex + az_winds : azIndex;
	//az_start_index = std::max(az_start_index, 0);
	//az_end_index = std::min(az_end_index, maxAz - 1);

	int range_start_index = range_winds != 0 ? rangeIndex - range_winds : rangeIndex;
	int range_end_index = range_winds != 0 ? rangeIndex + range_winds : rangeIndex;
	range_start_index = std::max(range_start_index, 0);
	range_end_index = std::min(range_end_index, maxRange - 1);

	float radial_median = get_dp_median_on_range(arrDp, elIndex, azIndex, range_start_index, range_end_index, cycle);
	float az_median = get_dp_median_on_az(arrDp, maxAz, elIndex, rangeIndex, az_start_index, az_end_index, cycle);
	float delta = radial_median - az_median;
	float halfCycle = cycle / 2;
	if (delta >= halfCycle)
	{
		delta -= cycle;
	}
	else if (delta <= -halfCycle)
	{
		delta += cycle;
	}
	return std::fabs(delta) > threshold;
}

float BayesGrobRemove::get_dp_median_on_az(const Vec3D<float>::Type& arrDp, const int maxAz, const int elIndex, const int rangeIndex, int minAzIndex, int maxAzIndex, float cycle)
{
	if (arrDp.empty())
		return 0.0f;
	std::vector<float> tempValue, tempExValue;
	tempValue.reserve(maxAzIndex - minAzIndex + 1);
	tempExValue.reserve(maxAzIndex - minAzIndex + 1);
	for (int az_index = minAzIndex; az_index <= maxAzIndex; az_index++)
	{
		float tempIndex = (az_index + maxAz) % maxAz;
		float temp = arrDp[elIndex][tempIndex][rangeIndex];
		if (temp != NanValue)
		{
			tempValue.emplace_back(temp);
			if (temp < 0)
			{
				tempExValue.emplace_back(temp + cycle);
			}
			else
			{
				tempExValue.emplace_back(temp);
			}
		}
	}
	float result = 0.0f;
	float dp_std = calc_std_deviation_new(tempValue);
	float dp_std_ex = calc_std_deviation_new(tempExValue);
	if (dp_std < dp_std_ex)
	{
		result = CalculateMedian(tempValue);
	}
	else
	{
		result = CalculateMedian(tempExValue);
	}
	return result;
}

float BayesGrobRemove::get_dp_median_on_range(const Vec3D<float>::Type& arrDp, const int elIndex, const int azIndex, int minRangeIndex, int maxRangeIndex, float cycle)
{
	if (arrDp.empty())
		return 0.0f;
	std::vector<float> tempValue, tempExValue;
	tempValue.reserve(maxRangeIndex - minRangeIndex + 1);
	tempExValue.reserve(maxRangeIndex - minRangeIndex + 1);
	for (int bin_index = minRangeIndex; bin_index <= maxRangeIndex; ++bin_index)
	{
		float temp = arrDp[elIndex][azIndex][bin_index];
		if (temp != NanValue)
		{
			tempValue.emplace_back(temp);
			if (temp < 0)
			{
				tempExValue.emplace_back(temp + cycle);
			}
			else
			{
				tempExValue.emplace_back(temp);
			}
		}
	}
	float result = 0.0f;
	float dp_std = calc_std_deviation_new(tempValue);
	float dp_std_ex = calc_std_deviation_new(tempExValue);
	if (dp_std < dp_std_ex)
	{
		result = CalculateMedian(tempValue);
	}
	else
	{
		result = CalculateMedian(tempExValue);
	}
	return result;
}


float BayesGrobRemove::get_sum_log_of_trait(int elIndex, int rangeIndex, int elLimit, int rangeLimit, float texture, float rva, float vgz, float zdr, float dp, float velv, bool bExtremeZdr, bool bExtremeDp)
{
	ThresholdWeight weightObj;
	if (elIndex < elLimit) // 低仰角
	{
		weightObj = rangeIndex < rangeLimit ? _lowspikeWeight : _lowwideWeight;
	}
	else
	{
		weightObj = rangeIndex < rangeLimit ? _highspikeWeight : _highwideWeight;
	}

	float zdrlog = bExtremeZdr ? _pulseParam.StandardThreshold : weightObj.ZdrWeight * zdr;
	float dplog = bExtremeDp ? _pulseParam.StandardThreshold : weightObj.PhidpWeight * dp;


	return weightObj.TextureWeight * texture + weightObj.RvaWeight * rva + weightObj.VgzWeight * vgz + zdrlog + dplog + weightObj.VelvWeight * velv;
}

float BayesGrobRemove::get_vgz_data(const Vec3D<float>::Type& arrDbz, const int maxEl, vector<float> elList, const vector<float>& bottomNoistList,
	const int elIndex, const int azIndex, const int rangeIndex)
{

	float Vgz = 0.0f;
	int el_end_index = std::min(elIndex + 4, maxEl - 1);
	float endValue = arrDbz[el_end_index][azIndex][rangeIndex];
	if (endValue == NanValue)
		endValue = bottomNoistList[rangeIndex];
	if (el_end_index != elIndex)
		Vgz = (endValue - arrDbz[elIndex][azIndex][rangeIndex]) / (elList[el_end_index] - elList[elIndex]);
	else
		Vgz = NanValue;
	return Vgz;
}

/// <summary>
/// 
/// </summary>
/// <param name="data">要处理的数据</param>
/// <param name="maxAz">最大方位角</param>
/// <param name="maxRange">最大径向值</param>
/// <param name="elIndex">仰角下标</param>
/// <param name="azIndex">方位角下标</param>
/// <param name="rangeIndex">径向下标</param>
/// <param name="az_winds">方位角开窗口大小</param>
/// <param name="range_winds">径向开创大小</param>
/// <param name="negatives">是否处理负数</param>
/// <param name="extra">负数改变额外值</param>
/// <returns>标准差</returns>
float BayesGrobRemove::get_std_data(const Vec3D<float>::Type& data, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
	int az_winds, int range_winds, bool negatives, float extra)
{
	if (az_winds + range_winds <= 0)
	{
		return 0.0f;
	}
	int az_start_index = az_winds != 0 ? azIndex - az_winds : azIndex;
	int az_end_index = az_winds != 0 ? azIndex + az_winds : azIndex;

	int range_start_index = range_winds != 0 ? rangeIndex - range_winds : rangeIndex;
	int range_end_index = range_winds != 0 ? rangeIndex + range_winds : rangeIndex;
	range_start_index = std::max(range_start_index, 0);
	range_end_index = std::min(range_end_index, maxRange - 1);
	float sum = 0.0f, sumEx = 0.0f, resultStd = 0.0f;
	int count = 0;

	for (int az_index = az_start_index; az_index <= az_end_index; az_index++)
	{
		float tempindex = (az_index + maxAz) % maxAz;
		for (int bin_index = range_start_index; bin_index <= range_end_index; bin_index++)
		{
			float tempValue = data[elIndex][tempindex][bin_index];
			if (tempValue == NanValue)
				continue;
			if (negatives && tempValue < 0)
			{
				float tempValueEx = tempValue + extra;
				if (tempValueEx != NanValue)
				{
					count++;
					sum += tempValueEx;
					sumEx += tempValueEx * tempValueEx;
					continue;
				}
			}
			count++;
			sum += tempValue;
			sumEx += tempValue * tempValue;
		}
	}
	if (0 != count)
	{
		float delta = sumEx / count - std::powf(sum / count, 2);
		resultStd = std::sqrtf(std::max(delta, 0.0f));
	}
	return resultStd;
}

void BayesGrobRemove::markRemovePoint(const vector<int>& rangeList, int elLimit, int rangeLimit)
{
	int iRange = rangeList[0];
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{

			for (int bin = 0; bin < iRange; ++bin)
			{
				if (_allHistSumVec[el][az][bin] != NanValue)
				{
					float RemoveYZ = 0;
					if (el < elLimit) // 低仰角
					{
						RemoveYZ = bin < rangeLimit ? _lowSpikeRemoveThreshold : _lowWideRemoveThreshold;
					}
					else
					{
						RemoveYZ = bin < rangeLimit ? _highSpikeRemoveThreshold : _highWideRemoveThreshold;
					}
					// 认为你是地物点  总和 < 阈值
					_removePointVec[el][az][bin] = _allHistSumVec[el][az][bin] > RemoveYZ ? 1 : 0;
				}
			}
		}
	}
}

float BayesGrobRemove::findHistProb(const float histData, const string& name)
{
	if (name == "vgz" && histData > NanValue - 1)
		return 0;

	// 一次查找并缓存引用
	const auto& histInfo = HistDataMap[name];
	float ret = 0.0;
	int logindex = static_cast<int>((histData - histInfo.BegValue) / histInfo.step);
	const auto& log_data = histInfo.log_data;

	if (logindex >= log_data.size() || histData >= histInfo.EndValue)
		ret = log_data.back();
	else if (histData < histInfo.BegValue)
		ret = log_data.front();
	else
		ret = log_data[logindex];
	return ret;
}

float BayesGrobRemove::calc_std_deviation(const std::vector<float>& data)
{
	if (data.empty())
		return 0.0f;
	std::vector<float> filteredData;
	for (float value : data)
	{
		if (value != NanValue)
			filteredData.emplace_back(value);
	}

	if (filteredData.empty())
		return 0.0f;
	float mean = std::accumulate(filteredData.begin(), filteredData.end(), 0.0f) / filteredData.size();
	float sum_squared_diff = 0.0f;
	for (float value : filteredData)
	{
		float diff = value - mean;
		sum_squared_diff += diff * diff;
	}
	return std::sqrtf(sum_squared_diff / filteredData.size());
}

float BayesGrobRemove::calc_std_deviation_new(const std::vector<float>& data)
{
	if (data.empty())
		return 0.0f;
	std::vector<float> filteredData;
	filteredData.reserve(data.size());
	for (float value : data)
	{
		if (value != NanValue)
			filteredData.emplace_back(value);
	}
	if (filteredData.empty())
		return 0.0f;
	float sum = 0.0f;
	float squareSum = 0.0f;

	for (float value : filteredData)
	{
		sum += value;
		squareSum += value * value;
	}
	float count = static_cast<float>(filteredData.size());
	float mean = sum / count;
	float delta = squareSum / count - mean * mean;
	float resultStd = std::sqrtf(std::max(delta, 0.0f));
	return resultStd;
}

int BayesGrobRemove::get_el_index_by_angle(float angle, const std::vector<float>& elList)
{
	if (elList.empty())
		return -1;
	int index = -1;
	for (int i = 0; i < elList.size(); ++i)
	{
		if (elList[i] >= angle)
		{
			index = i;
			break;
		}
	}
	if (-1 == index)
	{
		index = elList.size() - 1;
	}
	return index;
}

inline float BayesGrobRemove::CalculateMedian(std::vector<float>& values) {
	const std::size_t size = values.size();

	if (size == 0) {
		return 0.0f;
	}

	const size_t middle = size / 2;

	if (size % 2 == 0) {
		std::nth_element(values.begin(), values.begin() + middle, values.end());
		const float upper_median = values[middle];
		const float lower_median = *std::max_element(values.begin(), values.begin() + middle);
		return (lower_median + upper_median) / 2.0f;
	}
	else {
		std::nth_element(values.begin(), values.begin() + middle, values.end());
		return values[middle];
	}
}