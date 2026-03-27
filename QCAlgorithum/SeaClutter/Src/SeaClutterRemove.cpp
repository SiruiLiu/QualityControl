#include "SeaClutterRemove.h"


SeaClutterRemove::SeaClutterRemove(const json& paramJson, const Vec1D<int>::Type& rangeList, const Vec1D<float>::Type& elList, const Vec2D<float>::Type& azList, float resolution)
{
	_Rangelist = rangeList;
	_ElList = elList;
	_AzList = azList;
	_resolution = resolution;
	_Maxbinnum = _Rangelist[0];
	_elLimitIndex = 0;
	// json 赋值操作
	json _paramJson = paramJson["isSeaClutter_01"];
	paresJson(_paramJson);
}


Vec3D<unsigned char >::Type SeaClutterRemove::Impl_SeaClutterRemove(
	const Vec3D<float>::Type& arrDbz, const Vec3D<float>::Type& arrVelV,
	const Vec3D<float>::Type& arrCc, const Vec3D<float>::Type& arrDp)
{
	_elnum = arrDbz.size();
	_aznum = arrDbz[0].size();
	initialize();
	calcTrait(arrDbz, arrVelV, arrCc, arrDp);
	return _removePointVec;
}

void SeaClutterRemove::calcTrait(const Vec3D<float>::Type& arrDbz, const Vec3D<float>::Type& arrVelV,
	const Vec3D<float>::Type& arrCc, const Vec3D<float>::Type& arrDp)
{
#pragma omp parallel for
	for (int elIndex = 0; elIndex < _elnum; ++elIndex)
	{
		for (int azIndex = 0; azIndex < _aznum; ++azIndex)
		{
			for (int bin = 0; bin < _Rangelist[elIndex]; ++bin)
			{
				if (arrDbz[elIndex][azIndex][bin] == NanValue)
					continue;
				if (_isRestrictAz == 1 && (_AzList[elIndex][azIndex] > _endAz || _AzList[elIndex][azIndex] < _startAz))
					continue;
				if (elIndex >= _elLimitIndex)
					continue;
				float cc_avg, Phidpstd, PhidpExstd, fobp, phidp_std, fobptype;
				float cc_avg_log, dp_log, fobp_log, total_log;
				Phidpstd = this->get_std_data(arrDp, _aznum, _Rangelist[elIndex], elIndex, azIndex, bin, _phidpWind.AzWind, _phidpWind.BinWind, false);
				PhidpExstd = this->get_std_data(arrDp, _aznum, _Rangelist[elIndex], elIndex, azIndex, bin, _phidpWind.AzWind, _phidpWind.BinWind, true);
				phidp_std = Phidpstd <= PhidpExstd ? Phidpstd : PhidpExstd;
				cc_avg = get_avg_data(arrCc, _aznum, _Rangelist[elIndex], elIndex, azIndex, bin, _cc_avgWind.AzWind, _cc_avgWind.BinWind);
				fobp = get_fobp_data(arrDbz, arrVelV, _elnum, _aznum, _Rangelist[elIndex], elIndex, azIndex, bin, _fobpWind.AzWind, _fobpWind.BinWind, _resolution);
				dp_log = findHistProb(phidp_std, "dp_std");
				cc_avg_log = findHistProb(cc_avg, "cc_avg");
				fobp_log = findHistProb(fobp, "fobp");
				total_log = get_logdata(dp_log, cc_avg_log, fobp_log);
				_removePointVec[elIndex][azIndex][bin] = total_log > _filterThreshold ? 1 : 0;
			}
		}
	}
}


void SeaClutterRemove::initialize()
{
	//根据仰角度数，计算仰角限制层数
	_elLimitIndex = get_index_by_angle(_elAngleLimit, _ElList);
	// 初始化删除标记
	this->_removePointVec = std::vector<std::vector<std::vector<unsigned char>>>(_elnum, std::vector<std::vector<unsigned char>>(_aznum, std::vector<unsigned char>(_Maxbinnum, 0)));
}

void SeaClutterRemove::paresJson(const json& paramJosn)
{
	_isRestrictAz = paramJosn.value("isRestrictAzimuth", _isRestrictAz);
	_startAz = paramJosn["azimuth"].value("start_az", _startAz);
	_endAz = paramJosn["azimuth"].value("end_az", _endAz);
	_elAngleLimit = paramJosn.value("elLimit", _elAngleLimit);
	_weight.dp_std = paramJosn["weight"].value("dp_std", _weight.dp_std);
	_weight.cc_avg = paramJosn["weight"].value("cc_avg", _weight.cc_avg);
	_weight.fobp = paramJosn["weight"].value("fobp", _weight.fobp);
	_filterThreshold = paramJosn.value("filterValue", _filterThreshold);

	cout << endl;
}

float SeaClutterRemove::findHistProb(const float histData, const string& name)
{
	float ret = 0.0;
	int logindex = static_cast<int>((histData - SeaClutterHistDataMap[name].BegValue) / SeaClutterHistDataMap[name].step);
	auto& log_data = SeaClutterHistDataMap[name].log_data;
	if (logindex >= log_data.size() || histData >= SeaClutterHistDataMap[name].EndValue)
		ret = log_data.back();
	else if (histData < SeaClutterHistDataMap[name].BegValue)
		ret = log_data.front();
	else
		ret = log_data[logindex];
	return ret;
}

std::pair<int, int> SeaClutterRemove::get_range(int cur, int max, int step)
{
	int start = step != 0 ? cur - step : cur;
	int end = step != 0 ? cur + step : cur;
	start = std::max(start, 0);
	end = std::min(end, max - 1);
	return std::make_pair(start, end);
}

float SeaClutterRemove::get_std_data(const Vec3D<float>::Type& data, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
	int az_winds, int range_winds, bool negatives, float extra)
{
	if (az_winds + range_winds <= 0)
	{
		return 0.0f;
	}
	std::pair<int, int> azindexRet = get_range(azIndex, maxAz, az_winds);
	std::pair<int, int> rrangeindexRet = get_range(rangeIndex, maxRange, range_winds);
	int az_start_index = azindexRet.first, az_end_index = azindexRet.second;
	int range_start_index = rrangeindexRet.first, range_end_index = rrangeindexRet.second;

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

float SeaClutterRemove::get_avg_data(const Vec3D<float>::Type& data, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
	int az_winds, int range_winds)
{
	if (az_winds + range_winds <= 0)
	{
		return 0.0f;
	}
	std::pair<int, int> azindexRet = get_range(azIndex, maxAz, az_winds);
	std::pair<int, int> rrangeindexRet = get_range(rangeIndex, maxRange, range_winds);
	int az_start_index = azindexRet.first, az_end_index = azindexRet.second;
	int range_start_index = rrangeindexRet.first, range_end_index = rrangeindexRet.second;

	float sum = 0.0f, avg = 0.0f;
	int count = 0;
	for (int az_index = az_start_index; az_index <= az_end_index; az_index++)
	{
		float tempindex = (az_index + maxAz) % maxAz;
		for (int bin_index = range_start_index; bin_index <= range_end_index; bin_index++)
		{
			float tempValue = data[elIndex][tempindex][bin_index];
			if (tempValue == NanValue)
				continue;
			sum += tempValue;
			++count;
		}
	}
	if (0 != count)
	{
		avg = sum / count;
	}
	return avg;
}

float SeaClutterRemove::get_fobp_data(const Vec3D<float>::Type& indBz, const Vec3D<float>::Type& inVelv, const int maxEl, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
	int az_winds, int range_winds, float resolution)
{
	if (az_winds + range_winds <= 0)
	{
		return 0.0f;
	}
	std::pair<int, int> azindexRet = get_range(azIndex, maxAz, az_winds);
	std::pair<int, int> rrangeindexRet = get_range(rangeIndex, maxRange, range_winds);
	int az_start_index = azindexRet.first, az_end_index = azindexRet.second;
	int range_start_index = rrangeindexRet.first, range_end_index = rrangeindexRet.second;

	int count = 0, countSc = 0, countW = 0;
	float ditance = maxRange * resolution / 1000;
	int nextEl = std::min(elIndex + 1, maxEl);
	float retfobp = 0.0;
	for (int az_index = az_start_index; az_index <= az_end_index; az_index++)
	{
		float tempindex = (az_index + maxAz) % maxAz;
		for (int bin_index = range_start_index; bin_index <= range_end_index; bin_index++)
		{
			float dBZ1 = indBz[elIndex][tempindex][bin_index];
			float dBZ2 = indBz[nextEl][tempindex][bin_index];
			float velv = inVelv[elIndex][tempindex][bin_index];
			if ((dBZ1 == NanValue) || (velv == NanValue))
				continue;
			++count;
			if (((dBZ2 == NanValue) || (dBZ1 < 30 && dBZ2 < 0) || (dBZ1 >= 30 && (dBZ1 - dBZ2 > 15))) && (velv > -10 && velv < 5))
			{
				countSc += 1;
			}
			else if (((dBZ2 == NanValue) || (ditance < 50 && dBZ2 < 10) || (ditance >= 50 && ditance < 100 && dBZ2 < 5) || (ditance >= 100 && dBZ2 < 0)) && (velv<5 && velv>-15))
			{
				countSc += 1;
			}
			else
			{
				countW += 1;
			}
		}
	}
	if (0 != count)
	{
		retfobp = countW / (1.0 * count);
	}
	return retfobp;
}

float SeaClutterRemove::get_fobp_type(std::vector<std::vector<std::vector<float>>>& indBz, std::vector<std::vector<std::vector<float>>>& inVelv, const int maxEl, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
	int az_winds, int range_winds, float resolution)
{
	float ditance = maxRange * resolution / 1000;
	int nextEl = std::min(elIndex + 1, maxEl);
	float Fobp_type = 0.0;
	float dBZ1 = indBz[elIndex][azIndex][rangeIndex];
	float dBZ2 = indBz[nextEl][azIndex][rangeIndex];
	float velv = inVelv[elIndex][azIndex][rangeIndex];
	if (((dBZ2 == NanValue) || (dBZ1 < 30 && dBZ2 < 0) || (dBZ1 >= 30 && (dBZ1 - dBZ2 > 15))) && (velv > -10 && velv < 5))
	{
		Fobp_type = 25;
	}
	else if (((dBZ2 == NanValue) || (ditance < 50 && dBZ2 < 10) || (ditance >= 50 && ditance < 100 && dBZ2 < 5) || (ditance >= 100 && dBZ2 < 0)) && (velv<5 && velv>-15))
	{
		Fobp_type = 50;
	}
	else
	{
		Fobp_type = 0.0;
	}
	return Fobp_type;
}


float SeaClutterRemove::get_logdata(float dp_std, float cc_avg, float fobp)
{
	return _weight.dp_std * dp_std + _weight.cc_avg * cc_avg + _weight.fobp * fobp;
}

int SeaClutterRemove::get_index_by_angle(float angle, const std::vector<float>& dataList)
{
	if (dataList.empty())
		return -1;
	int index = -1;
	for (int i = 0; i < dataList.size(); ++i)
	{
		if (dataList[i] >= angle)
		{
			index = i;
			break;
		}
	}
	if (-1 == index)
	{
		index = dataList.size() - 1;
	}
	return index;
}