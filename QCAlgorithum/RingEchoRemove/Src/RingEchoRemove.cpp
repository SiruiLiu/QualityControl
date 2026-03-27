#include "RingEchoRemove.h"



RingEchoRemove::RingEchoRemove(const json& param, const std::vector<int>& rangeList)
{
	_RangeList = rangeList;
	_config.range_th = param.value("range_th", _config.range_th);
	_config.win_az = param.value("win_az", _config.win_az);
	_config.win_range = param.value("win_range", _config.win_range);
	_config.min_dpth = param.value("min_dp_std", _config.min_dpth);
	_config.max_dpth = param.value("max_dp_std", _config.max_dpth);
	_config.snr_th = param.value("snr_th", _config.snr_th);
	_MaxbinNum = _RangeList[0];
}

Vec3D<unsigned char>::Type RingEchoRemove::Impl_RingEchoRemove(const Vec3D<float>::Type& arrDp, const Vec3D<float>::Type& arrSnr)
{
	_elNum = arrDp.size();
	_azNum = arrDp[0].size();
	int32_t range = _config.range_th > 0 ? _config.range_th : _MaxbinNum;
	_dpLimit = genericThresholdList(_config.min_dpth, _config.max_dpth, range);
	this->_removeFlagList = vector<vector<vector<unsigned char>>>(_elNum, vector<vector<unsigned char>>(_azNum, vector<unsigned char>(range, 0)));
	genericSinCosList(arrDp);
	return echoRemove(arrSnr);
}

void RingEchoRemove::genericSinCosList(const Vec3D<float>::Type& inDp, float high, float low)
{
	int32_t range = _config.range_th > 0 ? _config.range_th : _MaxbinNum;
	this->_sinList = vector<vector<vector<float>>>(_elNum, vector<vector<float>>(_azNum, vector<float>(range + _config.win_range, NanValue)));
	this->_cosList = vector<vector<vector<float>>>(_elNum, vector<vector<float>>(_azNum, vector<float>(range + _config.win_range, NanValue)));
	int32_t tmpRange = range + _config.win_range;
#pragma omp parallel for
	for (int32_t el = 0; el < _elNum; ++el)
	{
		for (int32_t az = 0; az < _azNum; ++az)
		{
			for (int32_t bin = 0; bin < tmpRange; ++bin)
			{
				float value = inDp[el][az][bin];

				if (value != NanValue)
				{
					float tmpValue = (value - low) * 2 * PI / (high - low);
					_sinList[el][az][bin] = std::sin(tmpValue);
					_cosList[el][az][bin] = std::cos(tmpValue);
				}
			}
		}
	}
}

std::vector<float> RingEchoRemove::genericThresholdList(float min, float max, int32_t pointNum)
{
	std::vector<float> thresholds(pointNum, 0);
	float step = (max - min) / (pointNum - 1);
	// 生成均分的阈值数组
	for (int i = 0; i < pointNum; ++i)
	{
		thresholds[i] = min + i * step;
	}
	// 确保最后一个值为 max
	thresholds.back() = max;
	return thresholds;
}

float RingEchoRemove::calcTraitCircStd(const Vec3D<float>::Type& inSnr, int32_t el, int32_t az, int32_t bin)
{
	auto afterTime = std::chrono::steady_clock::now();
	int32_t azStart = az >= _config.win_az ? (az - _config.win_az) : 0;
	int32_t azEnd = (az + _config.win_az) < _azNum ? (az + _config.win_az) : (_azNum - 1);

	int32_t binStart = bin >= _config.win_range ? (bin - _config.win_range) : 0;
	int32_t binEnd = (bin + _config.win_range) < _RangeList[el] ? (bin + _config.win_range) : (_RangeList[el] - 1);
	float total_sin = 0, total_cos = 0;
	int32_t sin_cnt = 0, cos_cnt = 0;

	for (int32_t azidx = azStart; azidx <= azEnd; ++azidx)
	{
		for (int32_t binIdx = binStart; binIdx <= binEnd; ++binIdx)
		{
			float sinv = _sinList[el][azidx][binIdx], cosv = _cosList[el][azidx][binIdx];
			if (sinv != NanValue)
			{
				total_sin += sinv;
				++sin_cnt;
				total_cos += cosv;
				++cos_cnt;
			}
		}
	}
	float sin_mean = 0, cos_mean = 0;
	if (sin_cnt > 0 && cos_cnt > 0)
	{
		sin_mean = total_sin / sin_cnt;
		cos_mean = total_cos / cos_cnt;
	}

	double hypotenuse = std::sqrt(sin_mean * sin_mean + cos_mean * cos_mean);
	float R = std::min(1.0, hypotenuse);
	float circstdValue = std::sqrt(-2 * std::log(R)); 1;
	return circstdValue;
}

Vec3D<unsigned char>::Type RingEchoRemove::echoRemove(const Vec3D<float>::Type& arrSnr)
{
	int32_t range = _config.range_th > 0 ? _config.range_th : _MaxbinNum;
	Vec3D<unsigned char>::Type RemoveFlag(_elNum, Vec2D<unsigned char>::Type(_azNum, std::vector<unsigned char>(_MaxbinNum, 0)));
#pragma omp parallel for
	for (int32_t el = 0; el < _elNum; ++el)
	{
		for (int32_t az = 0; az < _azNum; ++az)
		{
			for (int32_t bin = 0; bin < range; ++bin)
			{
				if (arrSnr[el][az][bin] != NanValue)
				{
					float ret = calcTraitCircStd(arrSnr, el, az, bin);
					if (ret >= _dpLimit[bin] && arrSnr[el][az][bin] <= _config.snr_th)
					{
						_removeFlagList[el][az][bin] = 1;
						RemoveFlag[el][az][bin] = 1;
					}

				}
			}
		}
	}
	return RemoveFlag;
}