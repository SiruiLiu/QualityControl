#include "SidelobeFilter.h"

SidelobeFilter::SidelobeFilter(const json& parameters, const Vec1D<int32_t>::Type& Rangelist, const std::vector<float>& elList, const Vec3D<float>::Type& vmax)
{
	_BadThereParam = parameters;
	_Rangelist = Rangelist;
	_Ellist = elList;
	_Maxbinnum = _Rangelist[0];
	_vmax = vmax;
	initialize();
}

SidelobeFilter::~SidelobeFilter()
{
}


void SidelobeFilter::initialize()
{
	json paramObj = _BadThereParam["isBadThreeWave_01"];
	_param.el = paramObj.value("el_limit", _param.el);
	_param.useFlag = paramObj.value("useCcOrPhidp", _param.useFlag);
	_param.snrMax_th = paramObj.value("snrMax_limit", _param.snrMax_th);
	_param.snrValidSum_th = paramObj.value("snrValidSum_limit", _param.snrValidSum_th);
	_param.snrDiff_min = paramObj.value("snrDiff_min", _param.snrDiff_min);
	_param.snrDiff_max = paramObj.value("snrDiff_max", _param.snrDiff_max);
	_param.vertical_valid_th = paramObj.value("vertical_valid_limit", _param.vertical_valid_th);
	_param.height = paramObj.value("height_limit", _param.height);
	_param.range_validnum_th = paramObj.value("range_validnum_limit", _param.range_validnum_th);
	_param.vel_std_th = paramObj.value("vel_std_limit", _param.vel_std_th);
	_param.phidp_std_th = paramObj.value("phidp_std_limit", _param.phidp_std_th);
	_param.cc_std_th = paramObj.value("cc_std_limit", _param.cc_std_th);


	_param.L_easing = paramObj.value("L_easing", _param.L_easing);
	_param.el_limit = paramObj.value("el_limit_1", _param.el_limit);
	_param.N_RANGE_easing = paramObj.value("N_RANGE_easing", _param.N_RANGE_easing);
	_param.RANGE_FRAC_LIM_easing = paramObj.value("RANGE_FRAC_LIM_easing", _param.RANGE_FRAC_LIM_easing);
	_param.connectivity = paramObj.value("connectivity", _param.connectivity);
	_param.AreaLimit1 = paramObj.value("AreaLimit1", _param.AreaLimit1);
	_param.AreaLimit2 = paramObj.value("AreaLimit2", _param.AreaLimit2);




	_window.snrWin.init(2, 5);
	_window.phidpWin.init(3, 20);
	_window.velWin.init(3, 20);
	_window.ccWin.init(1, 5);
	_window.snrValidWin.init(0, 200);
	_window.expandZoneWin.init(2, 5);
}


/// <summary>
/// 三波位滤除
/// </summary>
/// <param name="inData">输入数据</param>
/// <param name="elList">仰角数据</param>
/// <param name="param">参数[json格式]</param>
/// param 格式：{"el_limit":17,"useCcOrPhidp":2,"snrMax_limit" : 30,"snrValidSum_limit" : 10,"snrDiff_min" : 20,"snrDiff_max" : 100,"vel_std_limit" : 5,"phidp_std_limit" : 50,"cc_std_limit" : 0.25,"vertical_valid_limit" : 0.3,"height_limit" : 0,"range_validnum_limit" : 100}
/// <param name="windowConfig">窗口大小</param>
/// parameters_window结构:struct parameters_window{SWindow	snrWin; SWindow phidpWin; SWindow velWin; SWindow ccWin; SWindow snrValidWin; SWindow expandZoneWin};其中 struct SWindow{ int az_win; int bin_win};其中az_win与bin_win表示其在仰角和径向上的开窗大小
/// <returns>滤除后数据</returns>
Vec3D<unsigned char>::Type  SidelobeFilter::Impl_BadThreeWaveNew_Remove(
	const Vec3D<float>::Type& arrSnr,
	const Vec3D<float>::Type& arrDp,
	const Vec3D<float>::Type& arrVel,
	const Vec3D<float>::Type& arrCc, parameters_window windowConfig)
{
/*	auto startTime = std::chrono::steady_clock::now();*/
	_elnum = arrSnr.size();
	_aznum = arrSnr[0].size();

	Vec3D<unsigned char>::Type RemoveFlag(_elnum, Vec2D<unsigned char>::Type(_aznum, std::vector<unsigned char>(_Maxbinnum, 0)));

	_window = windowConfig;

	calcFilter(arrSnr, arrDp, arrVel, arrCc);
// 	auto timeStr = RunTime::ELAPSEDTIME(startTime);
// 	LOGINFO("[Process] ----[SidelobeFilter] calcFilter, Running Time is {:s}s", timeStr);

#pragma omp parallel for
	for (int el = _param.el; el < _elnum; ++el)
	{
		float dis = 30 * sin(PI * _Ellist[el] / 180);
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _Rangelist[el]; ++bin)
			{
				if (_uniteZone[el][az][bin] && (bin * dis > _param.height * 1000))
				{
					RemoveFlag[el][az][bin] = 1;
				}
			}
		}
	}
// 	timeStr = RunTime::ELAPSEDTIME(startTime);
// 	LOGINFO("[Process] ----[SidelobeFilter] HeightLimit, Running Time is {:s}s", timeStr);

	Vec3D<float>::Type TemparrSnr = arrSnr;
	Vec3D<float>::Type TemparrDp = arrDp;

	// 2.2 尖峰滤波器
	Vec3D<bool>::Type SpikeRemoveFlag = spikeRFIFilter(TemparrSnr, 40, _param.el_limit, _param.L_easing, _param.N_RANGE_easing, _param.RANGE_FRAC_LIM_easing);

#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _Maxbinnum; ++bin)
			{
				if (SpikeRemoveFlag[el][az][bin] == true or RemoveFlag[el][az][bin] == 1)
				{
					TemparrSnr[el][az][bin] = NanValue;
					TemparrDp[el][az][bin] = NanValue;
					RemoveFlag[el][az][bin] = 1;
				}

			}
		}
	}

// 	timeStr = RunTime::ELAPSEDTIME(startTime);
// 	LOGINFO("[Process] ----[SidelobeFilter] spikeRFIFilter, Running Time is {:s}s", timeStr);
	// 调用Phidp
	Vec3D<bool>::Type sidelobeLsdRemoveFlag = sidelobeLsd(TemparrDp, 3, 20, _param.el_limit, _param.AreaLimit1, _param.AreaLimit2, _param.phidp_std_th, _param.connectivity);

#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _Maxbinnum; ++bin)
			{
				if (sidelobeLsdRemoveFlag[el][az][bin] == true)
				{
					RemoveFlag[el][az][bin] = 1;
				}
			}
		}
	}
// 	timeStr = RunTime::ELAPSEDTIME(startTime);
// 	LOGINFO("[Process] ----[SidelobeFilter] sidelobeLsd, Running Time is {:s}s", timeStr);
	return RemoveFlag;
}


/// <summary>
/// 计算所有仰角层最大值SNRMax
/// </summary>
/// <param name="inSnr">信造数据</param>
/// <returns></returns>
Vec2D<float>::Type SidelobeFilter::getSNRMax(const Vec3D<float>::Type& inSnr, float threshold)
{
	Vec2D<float>::Type snrMax(_aznum, std::vector<float>(_Maxbinnum, NanValue));
#pragma omp parallel for collapse(2) schedule(dynamic)
	for (int az = 0; az < _aznum; ++az)
	{
		for (int bin = 0; bin < _Maxbinnum; ++bin)
		{
			float temp_max = invalid_float;
			bool found_valid = false;
			// 连续访问内存（按仰角顺序）
			for (int el = 0; el < _elnum; ++el)
			{
				const float snr = inSnr[el][az][bin];
				if (snr != NanValue)
				{
					found_valid = true;
					if (snr > temp_max)
					{
						temp_max = snr;
					}
				}
			}
			snrMax[az][bin] = found_valid ? temp_max : NanValue;
		}
	}
	return snrMax;
}


/// <summary>
/// 计算所有仰角有效点个数
/// </summary>
/// <param name="">信造数据</param>
/// <returns>有效点个数数组</returns>
Vec2D<float>::Type SidelobeFilter::getSNRValidSum(const Vec3D<float>::Type& inSnr, float threshold)
{
	Vec2D<float>::Type validVec(_aznum, vector<float>(_Maxbinnum, 0));

#pragma omp parallel for
	for (int az = 0; az < _aznum; ++az)
	{
		for (int bin = 0; bin < _Maxbinnum; ++bin)
		{
			int tempCnt = 0;
			float& cnt = validVec[az][bin];
			for (int el = 0; el < _elnum; ++el)
			{
				if (inSnr[el][az][bin] != NanValue)
				{
					cnt += 1.0;
				}
			}

		}
	}
	return validVec;
}


Vec2D<float>::Type SidelobeFilter::getUniteZone(Vec2D<float>::Type& maxVec, Vec2D<float>::Type& sumVec)
{
	Vec2D<float>::Type zone(_aznum, vector<float>(_Maxbinnum, NanValue));
	if (maxVec.empty() || sumVec.empty())
		return zone;
#pragma omp parallel for
	for (int az = 0; az < _aznum; ++az)
	{
		for (int bin = 0; bin < _Maxbinnum; ++bin)
		{
			if (maxVec[az][bin] != NanValue && maxVec[az][bin] >= _param.snrMax_th &&
				sumVec[az][bin] > 0 && sumVec[az][bin] >= _param.snrValidSum_th)
				zone[az][bin] = UniteAreaFlag;
		}
	}
	return zone;
}

Vec3D<float>::Type SidelobeFilter::getMeanData(const Vec3D<float>::Type& inData, Vec3D<float>::Type& zoneUnite, int elLimit, int azWin, int binWin, float delta)
{
	Vec3D<float>::Type retVec(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));
	if (elLimit >= _elnum - 1)
		return retVec;
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			int minaz = az - azWin < 0 ? 0 : az - azWin;
			int maxaz = az + azWin > _aznum - 1 ? _aznum - 1 : az + azWin;
			for (int bin = 0; bin < _Rangelist[el]; ++bin)
			{
				if (inData[el][az][bin] == NanValue)
					continue;
				if (zoneUnite[el][az][bin] != UniteAreaFlag)
					continue;
				int minbin = bin - binWin < 0 ? 0 : bin - binWin;
				int maxbin = bin + binWin > _Rangelist[el] - 1 ? _Rangelist[el] - 1 : bin + binWin;
				float sum = 0.0f, sumEx = 0.0f, resultStd = 0.0f;
				int cnt = 0;
				for (int azIndex = minaz; azIndex <= maxaz; ++azIndex)
				{
					for (int binIndex = minbin; binIndex <= maxbin; ++binIndex)
					{
						float tempValue = inData[el][azIndex][binIndex];
						if (tempValue == NanValue)
							continue;

						cnt++;
						sum += tempValue;
					}
				}
				if (0 != cnt)
				{
					retVec[el][az][bin] = sum / cnt;
				}
			}
		}
	}
	return retVec;
}

Vec3D<float>::Type SidelobeFilter::calcMeanDiff(Vec3D<float>::Type& inData1, Vec3D<float>::Type& inData2)
{
	Vec3D<float>::Type retVec(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));

#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _Rangelist[el]; ++bin)
			{
				float va = inData1[el][az][bin];
				float vb = inData2[el][az][bin];
				if ((va != NanValue) && (vb != NanValue))
				{
					retVec[el][az][bin] = inData1[el][az][bin] - inData2[el][az][bin];
				}
			}
		}
	}
	return retVec;
}

Vec3D<float>::Type SidelobeFilter::getStdData(const Vec3D<float>::Type& inData, Vec3D<float>::Type& zoneUnite, int elLimit, int azWin, int binWin, bool negatives, float extra, std::vector<float>& extraVec)
{
	Vec3D<float>::Type retVec(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));
	if (elLimit >= _elnum - 1)
		return retVec;
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		float add = extraVec.empty() ? extra : extraVec[el];
		for (int az = 0; az < _aznum; ++az)
		{
			int minaz = az - azWin < 0 ? 0 : az - azWin;
			int maxaz = az + azWin > _aznum - 1 ? _aznum - 1 : az + azWin;
			for (int bin = 0; bin < _Rangelist[el]; ++bin)
			{
				if (inData[el][az][bin] == NanValue)
					continue;
				if (zoneUnite[el][az][bin] != UniteAreaFlag)
					continue;
				int minbin = bin - binWin < 0 ? 0 : bin - binWin;
				int maxbin = bin + binWin > _Rangelist[el] - 1 ? _Rangelist[el] - 1 : bin + binWin;
				float sum = 0.0f, sumEx = 0.0f, resultStd = 0.0f;
				int cnt = 0;
				for (int azIndex = minaz; azIndex <= maxaz; ++azIndex)
				{
					for (int binIndex = minbin; binIndex <= maxbin; ++binIndex)
					{
						float tempValue = inData[el][azIndex][binIndex];
						if (tempValue == NanValue)
							continue;

						if (negatives && tempValue < 0)
						{
							float tempValueEx = tempValue + add;
							if (tempValueEx != NanValue)
							{
								cnt++;
								sum += tempValueEx;
								sumEx += tempValueEx * tempValueEx;
								continue;
							}
						}
						cnt++;
						sum += tempValue;
						sumEx += tempValue * tempValue;
					}
				}
				if (0 != cnt)
				{
					float delta = sumEx / cnt - std::powf(sum / cnt, 2);
					resultStd = std::sqrtf(std::max(delta, 0.0f));
				}
				retVec[el][az][bin] = resultStd;
			}
		}
	}
	return retVec;
}



Vec3D<float>::Type SidelobeFilter::getStdData(const Vec3D<float>::Type& inData, Vec3D<float>::Type& zoneUnite, int elLimit, int azWin, int binWin, bool negatives, const std::vector<vector<vector<float>>>& extraVec)
{
	Vec3D<float>::Type retVec(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));
	if (elLimit >= _elnum - 1)
		return retVec;
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			int minaz = az - azWin < 0 ? 0 : az - azWin;
			int maxaz = az + azWin > _aznum - 1 ? _aznum - 1 : az + azWin;
			for (int bin = 0; bin < _Rangelist[el]; ++bin)
			{
				if (inData[el][az][bin] == NanValue)
					continue;
				if (zoneUnite[el][az][bin] != UniteAreaFlag)
					continue;
				int minbin = bin - binWin < 0 ? 0 : bin - binWin;
				int maxbin = bin + binWin > _Rangelist[el] - 1 ? _Rangelist[el] - 1 : bin + binWin;
				float sum = 0.0f, sumEx = 0.0f, resultStd = 0.0f;
				int cnt = 0;
				for (int azIndex = minaz; azIndex <= maxaz; ++azIndex)
				{
					for (int binIndex = minbin; binIndex <= maxbin; ++binIndex)
					{
						float tempValue = inData[el][azIndex][binIndex];
						if (tempValue == NanValue)
							continue;

						if (negatives && tempValue < 0)
						{
							float tempValueEx = tempValue + extraVec[el][az][bin];
							if (tempValueEx != NanValue)
							{
								cnt++;
								sum += tempValueEx;
								sumEx += tempValueEx * tempValueEx;
								continue;
							}
						}
						cnt++;
						sum += tempValue;
						sumEx += tempValue * tempValue;
					}
				}
				if (0 != cnt)
				{
					float delta = sumEx / cnt - std::powf(sum / cnt, 2);
					resultStd = std::sqrtf(std::max(delta, 0.0f));
				}
				retVec[el][az][bin] = resultStd;
			}
		}
	}
	return retVec;
}


Vec3D<std::pair<int, int>>::Type SidelobeFilter::getSnrValidNum(const Vec3D<float>::Type& inData, Vec3D<float>::Type& zoneUnite, int elLimit, int binWin)
{
	if (elLimit >= _elnum - 1)
		return Vec3D<std::pair<int, int>>::Type();
	Vec3D<std::pair<int, int>>::Type retVec(_elnum, Vec2D<std::pair<int, int>>::Type(_aznum, std::vector<std::pair<int, int>>(_Maxbinnum, std::make_pair(0, 0))));
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _Rangelist[el]; ++bin)
			{
				if ((zoneUnite[el][az][bin] != UniteAreaFlag) || (inData[el][az][bin] == NanValue))
					continue;
				int minbin = bin - binWin < 0 ? 0 : bin - binWin;
				int maxbin = bin + binWin > _Rangelist[el] - 1 ? _Rangelist[el] - 1 : bin + binWin;
				int cntL = 0, cntR = 0;
				cntL = std::count_if(inData[el][az].begin() + minbin, inData[el][az].begin() + bin + 1, [](float value) {
					return value != NanValue;
					});
				cntR = std::count_if(inData[el][az].begin() + bin, inData[el][az].begin() + maxbin + 1, [](float value) {
					return value != NanValue;
					});
				retVec[el][az][bin] = std::make_pair(cntL, cntR);
			}
		}
	}
	return retVec;
}



Vec3D<float>::Type SidelobeFilter::calc_min(Vec3D<float>::Type& inData1, Vec3D<float>::Type& inData2)
{
	if (inData1.empty() && inData2.empty())
		return Vec3D<float>::Type();
	Vec3D<float>::Type retvec(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _Rangelist[el]; ++bin)
			{
				float data1 = inData1[el][az][bin];
				float data2 = inData2[el][az][bin];
				if ((data1 != NanValue) && (data2 != NanValue))
					retvec[el][az][bin] = std::min(data1, data2);
			}
		}
	}
	return retvec;
}

int SidelobeFilter::countVaildNum(const Vec3D<float>::Type& inData, int beginEl, int az, int bin)
{
	int cnt = 0;
#pragma omp parallel for reduction(+:cnt)
	for (int el = beginEl; el < _elnum; ++el)
	{
		if ((inData[el][az][bin] != NanValue))
		{
			++cnt;
		}
	}
	return cnt;
}

int SidelobeFilter::countZoneVaildNum(int beginEl, int az, int bin)
{
	int cnt = 0;
#pragma omp parallel for reduction(+:cnt)
	for (int el = beginEl; el < _elnum; ++el)
	{
		if (_uniteZone[el][az][bin])
		{
			++cnt;
		}
	}
	return cnt;
}
void SidelobeFilter::calcZoneByValidNumRate(const Vec3D<float>::Type& inData)
{
#pragma omp parallel for
	for (int az = 0; az < _aznum; ++az)
	{
		for (int bin = 0; bin < _Maxbinnum; ++bin)
		{
			for (int el = 0; el < _elnum; ++el)
			{
				auto& flag = _uniteZone[el][az][bin];
				if (!flag)
					continue;
				float cnt = 0, cntTotal = 0, percent = 0.0f;
				//int tmpel = std::max(el, _param.el + 1);
				cnt = countZoneVaildNum(_param.el + 1, az, bin);
				cntTotal = countVaildNum(inData, _param.el + 1, az, bin);
				if (cntTotal > 0)
				{
					percent = cnt * 1.0 / cntTotal;
				}
				flag = flag && (percent >= _param.vertical_valid_th);
			}
		}
	}
}

void SidelobeFilter::filterZoneByCondition(const Vec3D<float>::Type& snrDiff, const Vec3D<float>::Type& phidpStd, const Vec3D<float>::Type& velStd, const Vec3D<float>::Type& ccStd, const Vec3D<std::pair<int, int>>::Type& validnum)
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		int range = _Rangelist[el];
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < range; ++bin)
			{
				if (!_uniteZone[el][az][bin])
					continue;
				bool flag = false;
				if (0 == _param.useFlag)
				{
					flag = (phidpStd[el][az][bin] >= _param.phidp_std_th);
				}
				else if (1 == _param.useFlag)
				{
					flag = (ccStd[el][az][bin] >= _param.cc_std_th);
				}
				else
				{
					flag = ((phidpStd[el][az][bin] >= _param.phidp_std_th || ccStd[el][az][bin] >= _param.cc_std_th));
				}

				float tempSnrDiff = snrDiff[el][az][bin];
				bool isValidVel = velStd[el][az][bin] >= _param.vel_std_th;
				bool isValidSnr = tempSnrDiff >= _param.snrDiff_min && tempSnrDiff <= _param.snrDiff_max;
				bool isValidNum = validnum[el][az][bin].first < _param.range_validnum_th || validnum[el][az][bin].second < _param.range_validnum_th;

				if (!flag || !isValidVel || !isValidSnr || !isValidNum)
					_uniteZone[el][az][bin] = false;
			}
		}
	}
}

Vec3D<float>::Type SidelobeFilter::getFilterZone(Vec3D<float>::Type& zone, Vec3D<float>::Type& percent)
{
	Vec3D<float>::Type retVec(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _Rangelist[el]; ++bin)
			{
				if ((zone[el][az][bin] == UniteAreaFlag) && (percent[el][az][bin] >= _param.vertical_valid_th))
				{
					retVec[el][az][bin] = UniteAreaFlag;
				}
			}
		}
	}
	return retVec;
}

void SidelobeFilter::expandFilterZone(int elWin, int binWin)
{
	Vec3D<bool>::Type zoneCopy(_elnum, Vec2D<bool>::Type(_aznum, std::vector<bool>(_Maxbinnum, false)));
#pragma omp parallel for
	for (int el = _param.el; el < _elnum; ++el)
	{
		const int maxel = std::min(el + elWin, _elnum - 1);
		const int maxBin = _Rangelist[el];
		for (int az = 0; az < _aznum; ++az)
		{
			const auto& azSlice = _uniteZone[el][az];
			for (int bin = 0; bin < maxBin; ++bin)
			{
				if (!azSlice[bin])
					continue;
				const int minbin = std::max(0, bin - binWin);
				const int maxbin = std::min(maxBin - 1, bin + binWin);

				for (int tempel = el; tempel <= maxel; ++tempel)
				{
					auto& targetAzSlice = zoneCopy[tempel][az];
					std::fill(targetAzSlice.begin() + minbin, targetAzSlice.begin() + maxbin + 1, true);
				}
				//bin = maxbin; // 直接跳到当前处理区间的末尾
			}
		}
	}
	_uniteZone = std::move(zoneCopy);
}



// 三波位算法的尖峰滤波器
Vec3D<bool>::Type SidelobeFilter::spikeRFIFilter(const Vec3D<float>::Type& inSnr,
	int level_limit, int _elLimit,
	int L_easing, int N_RANGE_easing,
	float RANGE_FRAC_LIM_easing
)
{
	Vec3D<bool>::Type spikeFlag(_elnum, Vec2D<bool>::Type(_aznum, std::vector<bool>(_Maxbinnum, false)));
	if (_elLimit >= _elnum)
		return spikeFlag;
	Vec3D<float>::Type validRecalcRate_easing_data(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));
	float RANGE_FRAC_LIM_easing_diff = 1 - RANGE_FRAC_LIM_easing;
	// 10公里阈值
	int RangeYz = 10.0 / 0.03;

	cout << "RangYz == " << RangeYz << endl;
	// 窗口大小
	int el_step = L_easing + 1;
	int az_step = 1;
	int bin_step = N_RANGE_easing;


#pragma omp parallel for
	for (int az = 0; az < _aznum; ++az)
	{
		for (int el = _elLimit; el < _elnum; ++el)
		{
			// 超出限制不处理
			if (el > level_limit)
				break;
			int start_el = std::max(0, el - el_step);
			int end_el = std::min(_elnum, el + el_step);
			int start_az = std::max(0, az - az_step);
			int end_az = std::min(_aznum - 1, az + az_step);
			for (int bin = 0; bin < _Maxbinnum; ++bin)
			{
				if (inSnr[el][az][bin] != NanValue)
				{
					bool lower_sparse_flag = false, upper_sparse_flag = false;

					int start_range = std::max(0, bin - bin_step);
					int end_range = std::min(_Maxbinnum - 1, bin + bin_step);
					int N_RANGE = end_range + 1 - start_range;


					int count = std::count_if(inSnr[el][az].begin() + start_range, inSnr[el][az].begin() + end_range + 1, [](float num) {
						return num != NanValue;
						});
					float snr_validR_i = count * 1.0 / N_RANGE * 1.0;
					validRecalcRate_easing_data[el][az][bin] = snr_validR_i;

					if (snr_validR_i >= RANGE_FRAC_LIM_easing_diff)
					{

						// 开窗区间下方寻早稀疏径向
						Vec1D<float>::Type lower_sparse_el;
						// 开窗区间上方寻早稀疏径向
						Vec1D<float>::Type upper_sparse_el;

						for (int lowerIdx = start_el; lowerIdx < el; ++lowerIdx)
						{
							int snr_validR_Num = std::count_if(inSnr[lowerIdx][az].begin() + start_range, inSnr[lowerIdx][az].begin() + end_range + 1, [](float num) {
								return num != NanValue;
								});
							float snr_validR_lower_i = snr_validR_Num * 1.0 / N_RANGE * 1.0;
							validRecalcRate_easing_data[lowerIdx][az][bin] = snr_validR_lower_i;
							if (snr_validR_lower_i < RANGE_FRAC_LIM_easing)
							{
								lower_sparse_flag = true;
								lower_sparse_el.push_back(lowerIdx);
							}
						}
						if (lower_sparse_el.empty())
							continue;
						if (lower_sparse_flag == true)
						{
							for (int uperIdx = el + 1; uperIdx <= end_el; ++uperIdx)
							{
								if (uperIdx >= _elnum)
								{
									upper_sparse_flag = true;
									upper_sparse_el.push_back(_elnum - 1);
									//cout << "超出上边界" << endl;
									break;
								}
								int snr_validR_Num = std::count_if(inSnr[uperIdx][az].begin() + start_range, inSnr[uperIdx][az].begin() + end_range + 1, [](float num) {
									return num != NanValue;
									});
								float snr_validR_lower_i = snr_validR_Num * 1.0 / N_RANGE * 1.0;
								validRecalcRate_easing_data[uperIdx][az][bin] = snr_validR_lower_i;
								if (snr_validR_lower_i < RANGE_FRAC_LIM_easing)
								{
									upper_sparse_flag = true;
									upper_sparse_el.push_back(uperIdx);
								}
							}
						}
						// 如果上下都有
						if (lower_sparse_flag == true and upper_sparse_flag == true)
						{
							int32_t lower_el = lower_sparse_el.back();
							int32_t	upper_el = upper_sparse_el.front();
							bool all_solid_flag = true;
							for (int allerIdx = lower_el + 1; allerIdx < upper_el; ++allerIdx)
							{
								int snr_validR_Num = std::count_if(inSnr[allerIdx][az].begin() + start_range, inSnr[allerIdx][az].begin() + end_range + 1, [](float num) {
									return num != NanValue;
									});
								float snr_validR_lower_i = snr_validR_Num * 1.0 / N_RANGE * 1.0;
								validRecalcRate_easing_data[allerIdx][az][bin] = snr_validR_lower_i;
								if (snr_validR_lower_i < RANGE_FRAC_LIM_easing)
								{
									all_solid_flag = false;
									break;
								}
							}
							if (all_solid_flag == true)
							{
								if (bin > RangeYz) {
									// 提前计算循环边界
									int max_el = upper_el + 1;
									int max_az = end_az + 1;
									for (int i = lower_el + 1; i < max_el; ++i) {
										std::vector<std::vector<bool>>& row = spikeFlag[i];
										for (int j = start_az; j < max_az; ++j) {
											std::vector<bool>& col = row[j];
											for (int k = start_range; k < _Maxbinnum; ++k) {
												col[k] = true;
											}
										}
									}
								}
								else {
									// 提前计算循环边界
									int max_i = upper_el + 1;
									for (int i = lower_el + 1; i < max_i; ++i) {
										std::vector<std::vector<bool>>& row = spikeFlag[i];
										std::vector<bool>& col = row[az];
										for (int k = start_range; k <= end_range; ++k) {
											col[k] = true;
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
	return spikeFlag;

}


Vec3D<bool>::Type SidelobeFilter::sidelobeLsd(const Vec3D<float>::Type& inPhidp, int pdp_az_step, int pdp_range_step, int el_limit, int AreaLimit1, int AreaLimit2, float pdpstd_th, int connectivity)
{
	auto afterTime = std::chrono::steady_clock::now();
	Vec3D<float>::Type dpstd = staticData(inPhidp, pdp_az_step, pdp_range_step, el_limit); 

// 	Vec3D<float>::Type dpstd(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));
// #pragma omp parallel for schedule(dynamic)
// 	for (int el = el_limit; el < _elnum; ++el)
// 	{
// 		for (int az = 0; az < _aznum; ++az)
// 		{
// 			for (int bin = 0; bin < _Rangelist[el]; ++bin)
// 			{
// 				if (/*!_uniteZone[el][az][bin] || */(inPhidp[el][az][bin] == NanValue))
// 					continue;
// 				dpstd[el][az][bin] = get_std(inPhidp, el, az, bin, pdp_az_step, pdp_range_step, _param.Cycle);
// 			}
// 		}
// }

#if 0
	string PrePath = "G:\\QcTest\\BadThreeWayRemove\\Cnpy\\";
	string TempTimeStamp = RadarData::get_cite_timeStamp();
	string Oringnal_Phidp = PrePath + TempTimeStamp + "_2-4-sidelobeLsd-Flag_Dpstd.npy";
	WriteNpyInit(dpstd, _elnum, _aznum, _Maxbinnum, NanValue, Oringnal_Phidp);
#endif
	auto ret = calcCCArea(inPhidp, dpstd, el_limit, AreaLimit1, AreaLimit2, pdpstd_th, connectivity);
	return ret;
}


const Vec3D<float>::Type SidelobeFilter::staticData(const Vec3D<float>::Type& inPhidp, int pdp_az_step, int pdp_range_step, int el_limit)
{

	Vec3D<float>::Type inPhidp360 = inPhidp;
#pragma omp parallel for
	for (int el = el_limit; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _Maxbinnum; ++bin)
			{
				if (inPhidp360[el][az][bin] < 0)
				{
					inPhidp360[el][az][bin] += 360;
				}
			}
		}
	}
	Vec3D<float>::Type dpStd(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));

#pragma omp parallel for 
	for (int el = el_limit; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			/*确定边界范围*/
			int min_az = std::max(0, az - pdp_az_step);
			int max_az = std::min(_aznum - 1, az + pdp_az_step);
			for (int bin = 0; bin < _Maxbinnum; ++bin)
			{
				if (inPhidp[el][az][bin] != NanValue)
				{
					/*确定边界范围*/
					int min_bin = std::max(0, bin - pdp_range_step);
					int max_bin = std::min(_Maxbinnum - 1, bin + pdp_range_step);
					int countvalue = 0;
					float snrExEx = 0, snrExx = 0;
					float snrExEx360 = 0, snrExx360 = 0;
					for (int az_index = min_az; az_index <= max_az; az_index++)
					{
						for (int bin_index = min_bin; bin_index <= max_bin; bin_index++)
						{
							if (inPhidp[el][az_index][bin_index] != NanValue)
							{
								countvalue++;
								snrExEx += inPhidp[el][az_index][bin_index];
								snrExx += inPhidp[el][az_index][bin_index] * inPhidp[el][az_index][bin_index];
								// 360
								snrExEx360 += inPhidp360[el][az_index][bin_index];
								snrExx360 += inPhidp360[el][az_index][bin_index] * inPhidp360[el][az_index][bin_index];
							}
						}
					}
					if (countvalue > 0)
					{
						float Dpstd = std::sqrt(snrExx / countvalue - (snrExEx / countvalue) * (snrExEx / countvalue));
						Dpstd = std::max(Dpstd, 0.0f);
						float Dpstd360 = std::sqrt(snrExx360 / countvalue - (snrExEx360 / countvalue) * (snrExEx360 / countvalue));
						Dpstd360 = std::max(Dpstd360, 0.0f);
						dpStd[el][az][bin] = Dpstd <= Dpstd360 ? Dpstd : Dpstd360;
					}
				}
			}
		}
	}
	return dpStd;
}


Vec3D<bool>::Type SidelobeFilter::calcCCArea(const Vec3D<float>::Type& inPhidp, const Vec3D<float>::Type& dpstd, int el_limit, int AreaLimit1, int AreaLimit2, float pdpstd_th, int connectivity)
{
	Vec3D<bool>::Type RemoveFlag = Vec3D<bool>::Type(_elnum, Vec2D<bool>::Type(_aznum, std::vector<bool>(_Maxbinnum, false)));

	// 数据二值化
#pragma omp parallel for 
	for (int el = el_limit; el < _elnum; ++el)
	{
		cv::Mat src(_aznum, _Maxbinnum, CV_8UC1);
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _Maxbinnum; ++bin)
			{
				src.at<uchar>(az, bin) = inPhidp[el][az][bin] != NanValue ? 255 : 0;
			}
		}
		cv::Mat labels, stats, centroids;
		int num_labels = cv::connectedComponentsWithStats(src, labels, stats, centroids, connectivity);
		cv::Mat connected_component_sizes = cv::Mat::zeros(labels.size(), CV_32F);
		for (int az = 0; az < _aznum; ++az) {
			for (int bin = 0; bin < _Maxbinnum; ++bin) {
				int label = labels.at<int>(az, bin);
				connected_component_sizes.at<float>(az, bin) = label < 1 ? NanValue : static_cast<float>(stats.at<int>(label, cv::CC_STAT_AREA));
			}
		}
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _Maxbinnum; bin++)
			{
				float CCArea = connected_component_sizes.at<float>(az, bin);
				if ((CCArea > AreaLimit1 and CCArea < AreaLimit2) and dpstd[el][az][bin] > pdpstd_th)
				{
					RemoveFlag[el][az][bin] = true;
				}
			}
		}
	}
	return RemoveFlag;
}

void SidelobeFilter::calcZone(const Vec3D<float>::Type& inSnr)
{
	Vec2D<float>::Type snrMaxVec2D(_aznum, std::vector<float>(_Maxbinnum, NanValue));
	Vec2D<int>::Type validVec2D(_aznum, std::vector<int>(_Maxbinnum, 0));
	Vec2D<bool>::Type zoneVec2D(_aznum, std::vector<bool>(_Maxbinnum, 0));

	//this->_uniteZone = vector<vector<vector<unsigned char>>>(_elnum, vector<vector<unsigned char>>(_aznum, vector<unsigned char>(_Maxbinnum, 0)));
	//this->_snrMax = vector<vector<vector<float>>>(_elnum, vector<vector<float>>(_aznum, vector<float>(_Maxbinnum, NanValue)));

#pragma omp parallel for collapse(2) schedule(dynamic)
	for (int az = 0; az < _aznum; ++az)
	{
		for (int bin = 0; bin < _Maxbinnum; ++bin)
		{
			float temp_max = invalid_float;
			bool found_valid = false;
			int& cnt = validVec2D[az][bin];
			for (int el = 0; el < _elnum; ++el)
			{
				const float snr = inSnr[el][az][bin];
				if (snr != NanValue)
				{
					cnt++;
					found_valid = true;
					if (snr > temp_max)
					{
						temp_max = snr;
					}
				}
			}

			if (found_valid)
			{
				snrMaxVec2D[az][bin] = temp_max;
				zoneVec2D[az][bin] = temp_max >= _param.snrMax_th && cnt >= _param.snrValidSum_th;
			}
			//snrMaxVec2D[az][bin] = found_valid ? temp_max : NanValue;
		}
	}
	this->_uniteZone = vector<vector<vector<bool>>>(_elnum, zoneVec2D);
	this->_snrMax = vector<vector<vector<float>>>(_elnum, snrMaxVec2D);
}


float  SidelobeFilter::get_mean(const Vec3D<float>::Type& inData, const int elIndex, const int azIndex, const int rangeIndex, int az_winds, int range_winds)
{
	int minaz = std::max(0, azIndex - az_winds);
	int maxaz = std::min(azIndex + az_winds, _aznum - 1);
	int minbin = std::max(0, rangeIndex - range_winds);
	int maxbin = std::min(_Rangelist[elIndex] - 1, rangeIndex + range_winds);

	float sum = 0.0f;
	int cnt = 0;
	for (int az = minaz; az <= maxaz; ++az)
	{
		for (int bin = minbin; bin <= maxbin; ++bin)
		{
			float tempValue = inData[elIndex][az][bin];
			if (tempValue == NanValue)
				continue;

			cnt++;
			sum += tempValue;
		}
	}
	if (0 != cnt)
	{
		return sum / cnt;
	}
	return 0.0f;
}

std::pair<int, int> SidelobeFilter::get_validNum(const Vec3D<float>::Type& inData, const int elIndex, const int azIndex, const int rangeIndex, const int range_winds)
{
	int minbin = std::max(0, rangeIndex - range_winds);
	int maxbin = std::min(_Rangelist[elIndex] - 1, rangeIndex + range_winds);

	int cntL = 0, cntR = 0;
	for (int idxL = minbin; idxL <= rangeIndex; ++idxL)
	{
		float tempValue = inData[elIndex][azIndex][idxL];
		if (tempValue != NanValue)
			++cntL;
	}
	for (int idxR = rangeIndex; idxR <= maxbin; ++idxR)
	{
		float tempValue = inData[elIndex][azIndex][idxR];
		if (tempValue != NanValue)
			++cntR;
	}
	return std::make_pair(cntL, cntR);
}

Vec3D<float>::Type  SidelobeFilter::calcSnrMeanDiff(const Vec3D<float>::Type& inSnr)
{
	int azWin = _window.snrWin.az_win;
	int rangeWin = _window.snrWin.bin_win;
	Vec3D<float>::Type retVec(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));
	_snrValid = Vec3D<std::pair<int, int>>::Type(_elnum, Vec2D<std::pair<int, int>>::Type(_aznum, std::vector<std::pair<int, int>>(_Maxbinnum)));
#pragma omp parallel for schedule(dynamic)
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _Rangelist[el]; ++bin)
			{
				if(!_uniteZone[el][az][bin] || inSnr[el][az][bin] == NanValue)
					continue;
				_snrValid[el][az][bin] = get_validNum(inSnr, el, az, bin, _window.snrValidWin.bin_win);
				if (_snrMax[el][az][bin] == NanValue)
					continue;
				float snrMean = get_mean(inSnr, el, az, bin, azWin, rangeWin);
				float snrMeanMax = get_mean(_snrMax, el, az, bin, azWin, rangeWin);
				retVec[el][az][bin] = snrMeanMax - snrMean;
				// 考虑在此进行 getSnrValidNum

			}
		}
	}
	return retVec;
}

float SidelobeFilter::get_std(const Vec3D<float>::Type& inData, const int elIndex, const int azIndex, const int rangeIndex, int az_winds, int range_winds, float add)
{
	int minaz = std::max(0, azIndex - az_winds);
	int maxaz = std::min(azIndex + az_winds, _aznum - 1);
	int minbin = std::max(0, rangeIndex - range_winds);
	int maxbin = std::min(_Rangelist[elIndex] - 1, rangeIndex + range_winds);

	float sum = 0.0f, sumEx = 0.0f, resultStd = 0.0f;
	float sum2 = 0.0f, sumEx2 = 0.0f, resultStd2 = 0.0f;
	int cnt = 0, cnt2 = 0;
	for (int az = minaz; az <= maxaz; ++az)
	{
		for (int bin = minbin; bin <= maxbin; ++bin)
		{
			float tempValue = inData[elIndex][az][bin];
			if (tempValue == NanValue)
				continue;
			cnt++;
			sum += tempValue;
			sumEx += tempValue * tempValue;
			if (tempValue < 0)
				tempValue += add;
			cnt2++;
			sum2 += tempValue;
			sumEx2 += tempValue * tempValue;
		}
	}
	if (0 != cnt)
	{
		float delta = sumEx / cnt - std::powf(sum / cnt, 2);
		resultStd = std::sqrtf(std::max(delta, 0.0f));
	}
	if (0 != cnt2)
	{
		float delta2 = sumEx2 / cnt2 - std::powf(sum2 / cnt2, 2);
		resultStd2 = std::sqrtf(std::max(delta2, 0.0f));
	}
	return std::min(resultStd, resultStd2);
}


// void SidelobeFilter::calcPhidpAndVelStd(const Vec3D<float>::Type& inDp, const Vec3D<float>::Type& inVel, Vec3D<float>::Type& velStd, Vec3D<float>::Type& dpStd)
// {
// 	int azWin = _window.phidpWin.az_win;
// 	int rangeWin = _window.phidpWin.bin_win;
// 	dpStd = Vec3D<float>::Type(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));
// 	velStd = Vec3D<float>::Type(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));
// #pragma omp parallel for schedule(dynamic)
// 	for (int el = 0; el < _elnum; ++el)
// 	{
// 		for (int az = 0; az < _aznum; ++az)
// 		{
// 			for (int bin = 0; bin < _Rangelist[el]; ++bin)
// 			{
// 				if (!_uniteZone[el][az][bin] || (inDp[el][az][bin] == NanValue))
// 					continue;
// 				dpStd[el][az][bin] = get_std(inDp, el, az, bin, azWin, rangeWin, _param.Cycle);
// 				velStd[el][az][bin] = get_std(inVel, el, az, bin, azWin, rangeWin, _vmax[el][az][bin]);
// 			}
// 		}
// 	}
// }

void SidelobeFilter::calcPhidpAndVelStd(const Vec3D<float>::Type& inDp, const Vec3D<float>::Type& inVel,
	Vec3D<float>::Type& velStd, Vec3D<float>::Type& dpStd)
{
	const int azWin = _window.phidpWin.az_win;
	const int rangeWin = _window.phidpWin.bin_win;

	dpStd = Vec3D<float>::Type(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));
	velStd = Vec3D<float>::Type(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));

#pragma omp parallel for schedule(dynamic)
	for (int el = 0; el < _elnum; ++el)
	{
		const auto& elDp = inDp[el];
		const auto& elVel = inVel[el];
		const auto& elZone = _uniteZone[el];
		auto& elDpStd = dpStd[el];
		auto& elVelStd = velStd[el];
		const int rangeLimit = _Rangelist[el];
		const float dpCycle = _param.Cycle;

		for (int az = 0; az < _aznum; ++az)
		{
			const auto& azDp = elDp[az];
			const auto& azVel = elVel[az];
			const auto& azZone = elZone[az];
			auto& azDpStd = elDpStd[az];
			auto& azVelStd = elVelStd[az];

			const int minaz = std::max(0, az - azWin);
			const int maxaz = std::min(_aznum - 1, az + azWin);
			for (int bin = 0; bin < rangeLimit; ++bin)
			{
				if (!azZone[bin] || azDp[bin] == NanValue)
					continue;

				// Calculate window boundaries once
				const int minbin = std::max(0, bin - rangeWin);
				const int maxbin = std::min(rangeLimit - 1, bin + rangeWin);

				// Variables for Phidp std calculation
				float dpSum = 0.0f, dpSumSq = 0.0f;
				float dpSum360 = 0.0f, dpSumSq360 = 0.0f;

				// Variables for Vel std calculation
				float velSum = 0.0f, velSumSq = 0.0f;
				float velSumAdj = 0.0f, velSumSqAdj = 0.0f;

				int count = 0;

				// Single pass through window for both calculations
				for (int az_idx = minaz; az_idx <= maxaz; ++az_idx)
				{
					const auto& winDp = elDp[az_idx];
					const auto& winVel = elVel[az_idx];

					for (int bin_idx = minbin; bin_idx <= maxbin; ++bin_idx)
					{
						const float dpVal = winDp[bin_idx];
						const float velVal = winVel[bin_idx];

						if (dpVal == NanValue || velVal == NanValue)
							continue;

						count++;

						// Phidp calculations
						dpSum += dpVal;
						dpSumSq += dpVal * dpVal;

						float dpVal360 = dpVal;
						if (dpVal < 0)
							dpVal360 += dpCycle;
						dpSum360 += dpVal360;
						dpSumSq360 += dpVal360 * dpVal360;

						// Velocity calculations
						velSum += velVal;
						velSumSq += velVal * velVal;

						float velValAdj = velVal;
						if (velVal < 0)
							velValAdj += _vmax[el][az][bin];
						velSumAdj += velValAdj;
						velSumSqAdj += velValAdj * velValAdj;
					}
				}

				if (count > 0)
				{
					// Calculate Phidp std (min of regular and 360-adjusted)
					float dpVar = (dpSumSq / count) - std::pow(dpSum / count, 2);
					float dpStdVal = std::sqrt(std::max(dpVar, 0.0f));

					float dpVar360 = (dpSumSq360 / count) - std::pow(dpSum360 / count, 2);
					float dpStdVal360 = std::sqrt(std::max(dpVar360, 0.0f));

					azDpStd[bin] = std::min(dpStdVal, dpStdVal360);

					// Calculate Velocity std (min of regular and adjusted)
					float velVar = (velSumSq / count) - std::pow(velSum / count, 2);
					float velStdVal = std::sqrt(std::max(velVar, 0.0f));

					float velVarAdj = (velSumSqAdj / count) - std::pow(velSumAdj / count, 2);
					float velStdValAdj = std::sqrt(std::max(velVarAdj, 0.0f));

					azVelStd[bin] = std::min(velStdVal, velStdValAdj);
				}
			}
		}
	}
}

Vec3D<float>::Type SidelobeFilter::calcCcStd(const Vec3D<float>::Type& inData)
{
	int azWin = _window.ccWin.az_win;
	int rangeWin = _window.ccWin.bin_win;
	Vec3D<float>::Type ret(_elnum, Vec2D<float>::Type(_aznum, std::vector<float>(_Maxbinnum, NanValue)));
#pragma omp parallel for schedule(dynamic)
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _Rangelist[el]; ++bin)
			{
				if (!_uniteZone[el][az][bin] || (inData[el][az][bin] == NanValue))
					continue;
				ret[el][az][bin] = get_std(inData, el, az, bin, azWin, rangeWin, _param.Cycle);
			}
		}
	}
	return ret;
}


void SidelobeFilter::calcFilter(const Vec3D<float>::Type& inSnr, const Vec3D<float>::Type& inPhidp, const Vec3D<float>::Type& inVel, const Vec3D<float>::Type& inCc)
{
	auto startTime = std::chrono::steady_clock::now();
	string timeStr;

	calcZone(inSnr);

	Vec3D<float>::Type snrDiff = calcSnrMeanDiff(inSnr);

	Vec3D<float>::Type dpstd, velstd;
	calcPhidpAndVelStd(inPhidp, inVel, velstd, dpstd);

	Vec3D<float>::Type cc_std = calcCcStd(inCc);

	filterZoneByCondition( snrDiff, dpstd, velstd, cc_std, _snrValid);

	calcZoneByValidNumRate(inSnr);

	expandFilterZone(_window.expandZoneWin.az_win, _window.expandZoneWin.bin_win);
}
