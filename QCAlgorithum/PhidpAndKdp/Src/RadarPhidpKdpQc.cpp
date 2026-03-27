#include "RadarPhidpKdpQc.h"
#include "../Config/PhidpKdpQcConfig.h"
#include "../../../Tools/cnpy.h"

#if 0
int WriteNpyInit(Vec3D<float>::Type arrData, int tmpElNum, int tmpAzNum, int rangenum, float nanValue, string npypath)
{
	int32_t number = tmpElNum * tmpAzNum * rangenum;

	constexpr float Pynan = std::numeric_limits<float>::quiet_NaN();

	std::vector<float> dbzHist(number, nanValue);
	for (int el = 0; el < tmpElNum; ++el)
	{
		for (int az = 0; az < tmpAzNum; ++az)
		{
			for (int bin = 0; bin < rangenum; ++bin)
			{
				size_t index = el * tmpAzNum * rangenum + az * rangenum + bin;
				if (arrData[el][az][bin] != nanValue)
					dbzHist[index] = arrData[el][az][bin];
				else
					dbzHist[index] = Pynan;
			}
		}
	}
	cnpy::npy_save(npypath, &dbzHist[0], { (unsigned long long)tmpElNum, (unsigned long long)tmpAzNum, (unsigned long long)rangenum }, "w");
	return 0;
}


int WriteNpyInitshort(Vec3D<short>::Type arrData, int tmpElNum, int tmpAzNum, int rangenum, string npypath)
{
	int32_t number = tmpElNum * tmpAzNum * rangenum;

	constexpr float Pynan = std::numeric_limits<float>::quiet_NaN();

	std::vector<float> dbzHist(number, 0);
	for (int el = 0; el < tmpElNum; ++el)
	{
		for (int az = 0; az < tmpAzNum; ++az)
		{
			for (int bin = 0; bin < rangenum; ++bin)
			{
				size_t index = el * tmpAzNum * rangenum + az * rangenum + bin;
				dbzHist[index] = arrData[el][az][bin];
			}
		}
	}
	cnpy::npy_save(npypath, &dbzHist[0], { (unsigned long long)tmpElNum, (unsigned long long)tmpAzNum, (unsigned long long)rangenum }, "w");
	return 0;
}

#endif

RadarPhidpKdpQc::RadarPhidpKdpQc(const json& dpPara, const int RadarMode, const std::vector<std::vector<std::vector<float>>>& inDp,
	const std::vector<std::vector<std::vector<float>>>& inDbz)
	: _initialPhaseList(GlobalParam::PhidpInitList),
	_phidpSnrLimit(dpPara["phidp_snr_limit"]),
	_kdpSnrLimit(dpPara["kdp_snr_limit"]),
	_kdpDbzLimit(dpPara["kdp_dbz_limit"]),
	_windowSizeBase(dpPara["window_size_base"]),
	_kdpFilterThreshold(dpPara["kdp_filter_threshold"]),
	_zeroLayerHeight(dpPara["zeor_layer_height"]),
	_dbzMean(CalculateDbzMean(inDbz)),
	_elnum(inDp.size()),
	_aznum(inDp[0].size()),
	_binnum(inDp[0][0].size()),
	_RadarMode(RadarMode)
{
	_SnrStdVpt = dpPara["SnrStdVpt"];
}

float RadarPhidpKdpQc::CalculateThreshold(std::vector<double>& boxdata)
{
	std::sort(boxdata.begin(), boxdata.end());
	int mid_index = (boxdata.end() - boxdata.begin()) / 2;
	int lHalf = (boxdata.begin() + mid_index - 1 - boxdata.begin()) / 2;
	int rHalf = (boxdata.end() - (boxdata.begin() + mid_index + 1)) / 2;
	float left_mid = *(boxdata.begin() + lHalf);//
	float left_mid_1 = boxdata[lHalf];
	float Right_mid = *(boxdata.begin() + mid_index + rHalf);
	float Right_mid_2 = boxdata[mid_index + rHalf];
	float res = (Right_mid - left_mid) * 1.5 + Right_mid;
	cout << "res ==========  " << res << endl;

	return res;
}


void RadarPhidpKdpQc::BoxUpperLimit(const std::vector<std::vector<std::vector<float>>>& snrData,
	std::vector<std::vector<std::vector<float>>>& inDp)
{
	std::vector<std::vector<std::vector<float>>> snrstd(_elnum, std::vector<std::vector<float>>(_aznum, vector<float>(_binnum, NanValue)));
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (snrData[el][az][bin] != NanValue)
				{
					/*确定边界范围*/
					int mini = std::max(0, bin - BoxUpperLimit::bin_window);
					int maxi = std::min(_binnum - 1, bin + BoxUpperLimit::bin_window);
					int countvalue = 0;
					float snrExEx = 0;
					float snrExx = 0;
					for (int bin_index = mini; bin_index <= maxi; bin_index++)
					{
						// 认为所有量的有效点数一致
						if (snrData[el][az][bin_index] != NanValue)
						{
							countvalue++;
							snrExEx += snrData[el][az][bin_index];
							snrExx += snrData[el][az][bin_index] * snrData[el][az][bin_index];
						}
					}
					if (countvalue > 0)
					{
						float dbz_std = std::sqrt(snrExx / countvalue * 1.0 - (snrExEx / countvalue * 1.0) * (snrExEx / countvalue * 1.0));
						if (dbz_std < 0) dbz_std = 0;
						snrstd[el][az][bin] = dbz_std;
					}
				}
			}
		}
	}

	//float threshold = CalculateThreshold(box_data);

#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
		for (int az = 0; az < _aznum; ++az)
			for (int bin = 0; bin < _binnum; ++bin)
				// 此时 snrfloat 的有效点数 与 TempDpData一致
				if (snrstd[el][az][bin] > _SnrStdVpt /*and snrstd[el][az][bin] != NanValue*/)
					inDp[el][az][bin] = NanValue;

}

//利用相邻两个有效距离库的PhiDP差值去除异常点
std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::BinDiffRemove(const std::vector<std::vector<std::vector<float>>>& inDp,
	int lowerLimit, int upperLimit)
{
	std::vector<std::vector<std::vector<float>>> out_dp(inDp);
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum - 1; ++bin)
			{
				// 往后寻找第一个有效值
				if (inDp[el][az][bin] != NanValue)
				{
					int nextbin = bin + 1;

					while (inDp[el][az][nextbin] == NanValue && nextbin < _binnum - 1)
					{
						nextbin++;
					}
					if (inDp[el][az][nextbin] == NanValue)
					{
						continue;
					}
					float diff = std::fabs(inDp[el][az][nextbin] - inDp[el][az][bin]);
					if (diff > lowerLimit && diff < upperLimit)
					{
						out_dp[el][az][bin] = NanValue;
						out_dp[el][az][nextbin] = NanValue;
					}
				}
			}
		}
	}
	return out_dp;
}

//对有效距离库的数据预处理，即将原始输入的相位除以2，整合到正负90度
std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::DpNegation(
	const std::vector<std::vector<std::vector<float>>>& original_data)
{
	std::vector<std::vector<std::vector<float>>> out_dp(_elnum, std::vector<std::vector<float>>(_aznum, std::vector<float>(_binnum, NanValue)));

#pragma omp parallel for collapse(2)
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (original_data[el][az][bin] != NanValue)
				{
					out_dp[el][az][bin] = original_data[el][az][bin] * 0.5;
				}
			}
		}
	}
	return out_dp;
}

//将数据整合到0到180度，即对小于0的数据加180度，生成Plusephidp值
std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::UnfoldPhaseData(const std::vector<std::vector<std::vector<float>>>& dpData)
{

	std::vector<std::vector<std::vector<float>>> outDp(dpData);

#pragma omp parallel for collapse(2)
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (dpData[el][az][bin] < 0)
				{
					outDp[el][az][bin] = dpData[el][az][bin] + 180;
				}
			}
		}
	}
	return outDp;
}


//去折叠。使用原始的phidp和生成的Plusephidp分别计算两个斜率和标准差，选择标准差较小的斜率和上一个有效距离库的phidp值计算理论phidp值
//比较原始phidp与理论phidp的差值，如果大于80度，则原始phidp减去180，如果小于-80度，则加180度。需要知道phidp的初相值。
std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::ProcessUnFoldData(std::vector<std::vector<std::vector<float>>> originalPhiDp,
	const std::vector<std::vector<std::vector<float>>>& plusPhiDp,
	int windowSize)
{
#pragma omp parallel for collapse(2)
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			float initial_phase = _initialPhaseList[el];
			for (int bin = 2; bin < _binnum; ++bin)
			{
				if (originalPhiDp[el][az][bin] == NanValue)
					continue;

				double original_sum = 0.0, original_sumOfSquares = 0.0;
				double plus_sum = 0.0, plus_sumOfSquares = 0.0;
				double range_sum = 0.0, range_sumOfSquares = 0.0;
				double range_phidp_sum = 0.0, range_phidp_plus_sum = 0.0;

				double final_std = 0.0;
				double final_slope = 0.0;
				int count = 0;

				if (bin < windowSize - 1)
				{
					for (int i = 0; i < bin; ++i)
					{
						if (originalPhiDp[el][az][i] != NanValue)
						{
							count++;

							original_sum += originalPhiDp[el][az][i];
							original_sumOfSquares += originalPhiDp[el][az][i] * originalPhiDp[el][az][i];

							plus_sum += plusPhiDp[el][az][i];
							plus_sumOfSquares += plusPhiDp[el][az][i] * plusPhiDp[el][az][i];

							range_sum += i * _binResolution;
							range_sumOfSquares += i * _binResolution * i * _binResolution;

							range_phidp_sum += i * _binResolution * originalPhiDp[el][az][i];
							range_phidp_plus_sum += i * _binResolution * plusPhiDp[el][az][i];
						}
					}
				}
				else if (bin >= windowSize - 1)
				{
					for (int i = bin - windowSize + 1; i < bin; ++i)
					{
						if (originalPhiDp[el][az][i] != NanValue)
						{
							count++;
							original_sum += originalPhiDp[el][az][i];
							original_sumOfSquares += originalPhiDp[el][az][i] * originalPhiDp[el][az][i];

							plus_sum += plusPhiDp[el][az][i];
							plus_sumOfSquares += plusPhiDp[el][az][i] * plusPhiDp[el][az][i];

							range_sum += i * _binResolution;
							range_sumOfSquares += i * _binResolution * i * _binResolution;

							range_phidp_sum += i * _binResolution * originalPhiDp[el][az][i];
							range_phidp_plus_sum += i * _binResolution * plusPhiDp[el][az][i];
						}
					}
				}

				if (count <= 5)
					continue;
				
				double plusStd = std::sqrt(plus_sumOfSquares / count - (plus_sum / count) * (plus_sum / count));
				double originalStd = std::sqrt(original_sumOfSquares / count - (original_sum / count) * (original_sum / count));
				if (plusStd < 0) plusStd = 0;
				if (originalStd < 0) originalStd = 0;
				//double temp = count * range_sumOfSquares - range_sum * range_sum;
				//double originalSlope = (count * range_phidp_sum - range_sum * original_sum) / temp;
				//double plusSlope = (count * range_phidp_plus_sum - range_sum * plus_sum) / temp;
				double temp = range_sumOfSquares - count * range_sum * range_sum;
				double originalSlope = (range_phidp_sum - count * range_sum * original_sum) / temp;
				double plusSlope = (range_phidp_plus_sum - count * range_sum * plus_sum) / temp;

				if (originalStd < plusStd)
				{
					final_std = originalStd;
					final_slope = originalSlope;
				}
				else if (originalStd > plusStd)
				{
					final_std = plusStd;
					final_slope = plusSlope;
				}
				/*当originalStd和plusStd为double类型，在小数点后约15位时，2个数非常接近但不相同，大于小于判断将失效，进入以下条件*/
				else if (std::fabs(originalStd - plusStd) < _tolerance)
				{
					final_std = originalStd;
					final_slope = originalSlope;
				}

				if (final_std < UnFoldData::std_upper_limit && final_slope> UnFoldData::slope_lower_limit && final_slope < UnFoldData::slope_upper_limit)
				{
					initial_phase += final_slope * _binResolution;
					if (originalPhiDp[el][az][bin] - initial_phase < -UnFoldData::phidp_fold_range)
					{
						originalPhiDp[el][az][bin] += 180;
					}
					else if (originalPhiDp[el][az][bin] - initial_phase > UnFoldData::phidp_fold_range)
					{
						originalPhiDp[el][az][bin] -= 180;
					}
				}
				else
				{
					if (originalPhiDp[el][az][bin] - initial_phase < -UnFoldData::phidp_fold_range)
					{
						originalPhiDp[el][az][bin] += 180;
					}
					else if (originalPhiDp[el][az][bin] - initial_phase > UnFoldData::phidp_fold_range)
					{
						originalPhiDp[el][az][bin] -= 180;
					}
				}
				/*计算实际值, 减去初始相位*/
				//originalPhiDp[el][az][bin] -= initial_phase;
			}
		}
	}
	return originalPhiDp;
}

//以1 * 11的窗口内的强度均值作为当前距离库的强度值
std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::CalculateDbzMean(
	const std::vector<std::vector<std::vector<float>>>& inDbz)
{
	std::vector<std::vector<std::vector<float>>> meanDbz(inDbz);
	//此处有问题，需要跟python确认, 为什么不排除无效值
#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				int min_bin = std::max(0, bin - DbzMean::bin_window);
				int max_bin = std::min(_binnum - 1, bin + DbzMean::bin_window);
				float sum = 0;
				int count = 0;

				for (int bin_index = min_bin; bin_index <= max_bin; bin_index++)
				{
					if (inDbz[el][az][bin_index] != NanValue)
					{
						sum += inDbz[el][az][bin_index];
						count++;
					}
				}

				if (count > 0)
				{
					meanDbz[el][az][bin] = sum / count * 1.0;
				}
			}
		}
	}
	return std::move(meanDbz);
}

//以3 * 7前后左右开窗计算标准差，如果标准差大于15，反射率均值大于40，或者标准差大于5，反射率均值小于等于40，则去除。
std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::ErrorRemove(
	const std::vector<std::vector<std::vector<float>>>& unfoldDp)
{
	std::vector<std::vector<std::vector<float>>> out_dp(unfoldDp);

#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < ErrorRemove::abnormal_judgement_range; ++bin)
			{
				if (unfoldDp[el][az][bin] != NanValue)
				{
					/*确定边界范围*/
					int min_az = std::max(0, az - ErrorRemove::az_window);
					int max_az = std::min(_aznum - 1, az + ErrorRemove::az_window);

					int min_bin = std::max(0, bin - ErrorRemove::bin_window);
					int max_bin = bin + ErrorRemove::bin_window;

					int countvalue = 0;
					float snrExEx = 0, snrExx = 0;
					for (int az_index = min_az; az_index <= max_az; az_index++)
					{
						for (int bin_index = min_bin; bin_index <= max_bin; bin_index++)
						{
							if (unfoldDp[el][az_index][bin_index] != NanValue)
							{
								countvalue++;
								snrExEx += unfoldDp[el][az_index][bin_index];
								snrExx += unfoldDp[el][az_index][bin_index] * unfoldDp[el][az_index][bin_index];
							}
						}
					}
					if (countvalue > 0)
					{
						float Dpstd = std::sqrt(snrExx / countvalue - (snrExEx / countvalue) * (snrExEx / countvalue));
						//if (std::isnan(Dpstd)) Dpstd = 0;
						if (Dpstd < 0) Dpstd = 0;
						if ((Dpstd > ErrorRemove::phidp_std_limit_1 and _dbzMean[el][az][bin] > ErrorRemove::dbz_mean_limit)
							or (Dpstd > ErrorRemove::phidp_std_limit_2 and _dbzMean[el][az][bin] < ErrorRemove::dbz_mean_limit))
						{
							out_dp[el][az][bin] = NanValue;
						}
					}
				}
			}
		}
	}
	return out_dp;
}

 
std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::RemoveOutliers(const std::vector<std::vector<std::vector<float>>>& InDp, int range)
{
	std::vector<std::vector<std::vector<float>>> out_dp(InDp);
#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (InDp[el][az][bin] != NanValue)
				{
					/*确定边界范围*/
					int mini = std::max(0, bin - range);
					int maxi = std::min(_binnum - 1, bin + range);
					/*计算无效值个数*/
					int nannumber = std::count(InDp[el][az].begin() + mini, InDp[el][az].begin() + maxi + 1, NanValue);

					if ((nannumber * 1.0) / (range * 2.0 + 1) > 0.5 && InDp[el][az][mini] == NanValue && InDp[el][az][maxi] == NanValue)
					{
						out_dp[el][az][bin] = NanValue;
					}
				}
			}
		}
	}
	return out_dp;
}


std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::Db1LinearBinFill(const std::vector<std::vector<std::vector<float>>>& PhaseFoldp)
{
	// 输出出去的是全部填充后的值
	std::vector<std::vector<std::vector<float>>> FillPhidp(PhaseFoldp);

#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			/*没明白在处理什么*/
			int index_count = count_if(PhaseFoldp[el][az].begin(), PhaseFoldp[el][az].end(), [&](const float value) {return value != NanValue; });
			if (index_count < valid_azumith_size)
			{
				for (auto& i : FillPhidp[el][az])
				{
					i = NanValue;
				}
				continue;
			}
			for (int bin = 0; bin < _binnum - 1;)
			{
				int nextbin = bin; // 寻找第一个有效点的下标
				while (PhaseFoldp[el][az][nextbin] == NanValue && nextbin < _binnum - 1)
				{
					nextbin++;
				}
				if (nextbin >= _binnum - 1)
					break;
				int nanbin = nextbin + 1;// 寻找在有效点后的第一个无效点的位置
				while (PhaseFoldp[el][az][nanbin] != NanValue && nanbin < _binnum - 1)
				{
					nanbin++;
				}
				if (nanbin >= _binnum - 1)
					break;
				int followbin = nanbin + 1;// 寻找接下来有效点的位置
				while (PhaseFoldp[el][az][followbin] == NanValue && followbin < _binnum - 1 /*&& nanbin < _binnum*/)
				{
					followbin++;
				}
				if (followbin >= _binnum - 1)
					break;

				int front = nanbin - 1;
				if (followbin - front > 1 && PhaseFoldp[el][az][followbin] != NanValue)//PhaseFoldp[el][az][followbin] != NanValue排除是最后一个距离库的点
				{
					for (int i_temp = nanbin; i_temp < followbin; i_temp++)
					{
						float K = (PhaseFoldp[el][az][followbin] - PhaseFoldp[el][az][front]) / (followbin - front);//第一段最后一个有效值与第二段第一个有效值之间的斜率
						FillPhidp[el][az][i_temp] = K * (i_temp - front) + PhaseFoldp[el][az][front];//根据斜率对无效距离库进行插值
					}
				}
				bin = followbin;
			}

			int nextbin = 0; // 寻找第一个有效点的下标，将0到第一个有效值之间插入第一个有效值phiDP
			while (PhaseFoldp[el][az][nextbin] == NanValue && nextbin < _binnum - 1)
			{
				nextbin++;
			}
			if (PhaseFoldp[el][az][nextbin] != NanValue && nextbin < _binnum)
			{
				for (int i = 0; i < nextbin; i++)
				{
					FillPhidp[el][az][i] = PhaseFoldp[el][az][nextbin];
				}
			}
			// 寻找最后一个有效点的下标，将最后一个有效值之后的所有距离库插入最后一个有效值phiDP
			int overbin = _binnum - 1;
			while (PhaseFoldp[el][az][overbin] == NanValue && overbin > 0)
			{
				overbin--;
			}
			if (PhaseFoldp[el][az][overbin] != NanValue && overbin > 0)
			{
				for (int i = overbin + 1; i < _binnum; i++)
				{
					FillPhidp[el][az][i] = PhaseFoldp[el][az][overbin];
				}
			}
		}
	}
	return FillPhidp;
}

std::pair<std::vector<std::vector<std::vector<float>>>, std::vector<std::vector<std::vector<short>>>> RadarPhidpKdpQc::Db1LinearBinFill(
	const std::vector<std::vector<std::vector<float>>>& SmoothDp,
	const std::vector<std::vector<std::vector<short>>>& label)
{
	std::vector<std::vector<std::vector<float>>> returnDp = SmoothDp;
	std::vector<std::vector<std::vector<short>>> label_new = label;

#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> value;
			std::vector<int> data_index;
			initNonNaNValues(SmoothDp[el][az], value, data_index);//获取有效值下标和有效值数值

			if (data_index.size() > 2) {
				for (int i = 0; i < value.size() - 1; ++i)
				{
					if (data_index[i] - data_index[i + 1] < -1)
					{
						if (label[el][az][data_index[i]] == label[el][az][data_index[i + 1]])
						{
							// 位于每一段的中间
							float k = (value[i + 1] - value[i]) / (data_index[i + 1] - data_index[i]);
							for (int bin = data_index[i]; bin < data_index[i + 1]; ++bin)
							{
								returnDp[el][az][bin] = ((bin - data_index[i]) * k) + value[i];
							}
						}
						else {
							// 位于两段的中间
							for (int bin = data_index[i]; bin < data_index[i + 1]; ++bin)
							{
								if (bin - data_index[i] <= data_index[i + 1] - bin)
								{
									// 距离上一段更近，当前点插值为上一段的结尾点，同时修改分段标志
									returnDp[el][az][bin] = value[i];
									label_new[el][az][bin] = label[el][az][data_index[i]];
								}
								else
								{
									returnDp[el][az][bin] = value[i + 1];
									label_new[el][az][bin] = label[el][az][data_index[i + 1]];
								}
							}
						}
					}
				}
				// 处理起始段之前的插值
				for (int bin = 0; bin < data_index[0]; ++bin)
				{
					returnDp[el][az][bin] = value[0];
					label_new[el][az][bin] = label[el][az][data_index[0]];
				}
				// 处理结束段之后的插值
				for (int bin = data_index.back() + 1; bin < _binnum; ++bin)
				{
					returnDp[el][az][bin] = value.back();
					label_new[el][az][bin] = label[el][az][data_index.back()];
				}
			}
		}
	}
	return std::make_pair(returnDp, label_new);
}



#if 1
std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::KdpCalculationOnlyfit(
	const std::vector<std::vector<std::vector<float>>>& data,
	const std::vector<std::vector<std::vector<float>>>& dbzdata,
	const std::vector<std::vector<std::vector<short>>>& label,
	std::vector<std::vector<std::vector<float>>>& final_phidp)
{

	float KdpRatio = 0.5f;
	float PhidpRatio = 1.0f;

	if (_RadarMode == 1)
	{
		KdpRatio = 1.0f;
		PhidpRatio = 2.0f;
	}

	cout << "KdpRatio == " << KdpRatio << "	PhidpRatio == " << PhidpRatio << endl;
	auto fit_data(data);
	std::vector<std::vector<std::vector<float>>> kdp_data(_elnum, vector<vector<float>>(_aznum, vector<float>(_binnum, NanValue)));

#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> dp_nonan_value;
			std::vector<int> dp_nonan_index;
			// Populate dp_nonan_value and dp_nonan_index
			initNonNaNValues(data[el][az], dp_nonan_value, dp_nonan_index);//获取当前径向的有效

			int company = 10;

			for (int i = 0; i < dp_nonan_value.size(); ++i)
			{
				float A = 0, B = 0, C = 0, D = 0;
				int count = 0;

				if (dbzdata[el][az][dp_nonan_index[i]] >= 45)
				{
					company = _windowSizeBase;
				}
				else if (dbzdata[el][az][dp_nonan_index[i]] >= 35)
				{
					company = 2 * _windowSizeBase;
				}
				else if (dbzdata[el][az][dp_nonan_index[i]] < 35)
				{
					company = 3 * _windowSizeBase;
				}

				int window_size = company;
				for (int o = i - window_size; o <= i + window_size; ++o)
				{
					if (o < 0 || o >= dp_nonan_value.size() or label[el][az][dp_nonan_index[o]] != label[el][az][dp_nonan_index[i]])
					{
						continue;
					}
					count += 1;
					A += o * _binResolution * o * _binResolution;
					B += o * _binResolution;
					C += o * _binResolution * dp_nonan_value[o];
					D += dp_nonan_value[o];
				}

				float a = 0, b = 0, temp = 0;
				temp = count * A - B * B;
				if (temp != 0)
				{
					a = (count * C - B * D) / temp;
					b = (A * D - B * C) / temp;
				}
				else
				{
					a = 0;
					b = 0;
				}

				kdp_data[el][az][dp_nonan_index[i]] = a * KdpRatio;
				fit_data[el][az][dp_nonan_index[i]] = b + i * a * _binResolution + 30.0f;
				if (fit_data[el][az][dp_nonan_index[i]] < 0) 
					fit_data[el][az][dp_nonan_index[i]] = 0;
				fit_data[el][az][dp_nonan_index[i]] *= PhidpRatio;
			}
		}
	}


	auto& el_list = RadarData::get_cite_elList();
	std::vector<float> result(data.size());
	const float deg2rad = PI / 180.0f;
	const float output_scale = GlobalParam::LogResolution;

#pragma omp parallel for
	for (int i = 0; i < el_list.size(); ++i) {
		result[i] = output_scale * std::sin(el_list[i] * deg2rad);
	}


#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> fit_dp_nonan_value;
			std::vector<int> fit_dp_nonan_index;

			// Populate fit_dp_nonan_value and fit_dp_nonan_index
			initNonNaNValues(fit_data[el][az], fit_dp_nonan_value, fit_dp_nonan_index);

			for (int k = 1; k < fit_dp_nonan_value.size(); ++k)
			{
				if ((fit_dp_nonan_index[k] + 1) * result[el] < (_zeroLayerHeight - radar_height))
				{
					//if (fit_dp_nonan_value[k] < fit_dp_nonan_value[k - 1])
					if (kdp_data[el][az][fit_dp_nonan_index[k]] < 0)
					{
						kdp_data[el][az][fit_dp_nonan_index[k]] = 0;
					}
				}
			}
		}
	}
	final_phidp = std::move(fit_data);
	return kdp_data;
}

#endif



std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::ThreeWayMeanFilter(const std::vector<std::vector<std::vector<float>>>& inKdp)
{
	std::vector<std::vector<std::vector<float>>> out_kdp(inKdp);

#pragma omp parallel for 
	for (int el = 0; el < _elnum; el++)
	{
		int minel = std::max(0, el - ThreeWay::el_window);
		int maxel = std::min(_elnum - 1, el + ThreeWay::el_window);
		for (int az = 0; az < _aznum; az++)
		{
			int minaz = std::max(0, az - ThreeWay::az_window);
			int maxaz = std::min(_aznum - 1, az + ThreeWay::az_window);

			/*方位角翻转*/
			std::vector<int> az_list;
			if (az + ThreeWay::az_window > _aznum - 1)
			{
				int extra_max = az + ThreeWay::az_window - _aznum + 1;
				for (int i = az - ThreeWay::az_window; i < _aznum; i++)
				{
					az_list.push_back(i);
				}
				for (int i = 0; i < extra_max; i++)
				{
					az_list.push_back(i);
				}
			}
			else if (az - ThreeWay::az_window < 0)
			{
				int extra_min = ThreeWay::az_window - az;
				for (int i = az + ThreeWay::az_window; i > -1; i--)
				{
					az_list.push_back(i);
				}
				for (int i = _aznum - 1; i > _aznum - extra_min - 1; i--)
				{
					az_list.push_back(i);
				}
			}


			for (int bin = 0; bin < _binnum; bin++)
			{
				if (inKdp[el][az][bin] != NanValue)
				{
					/*确定边界范围*/
					int mini = std::max(0, bin - ThreeWay::bin_window);
					int maxi = std::min(_binnum - 1, bin + ThreeWay::bin_window);

					float sum = 0.0f;
					int number = 0;

					if (az_list.empty())
					{
						for (int el_index = minel; el_index <= maxel; el_index++)
						{
							for (int az_index = minaz; az_index <= maxaz; az_index++)
							{
								for (int bin_index = mini; bin_index <= maxi; bin_index++)
								{
									if (inKdp[el_index][az_index][bin_index] != NanValue)
									{
										sum += inKdp[el_index][az_index][bin_index];
										number++;
									}
								}
							}
						}
					}
					else
					{
						for (int el_index = minel; el_index <= maxel; el_index++)
						{
							for (const auto& az_index : az_list)
							{
								for (int bin_index = mini; bin_index <= maxi; bin_index++)
								{
									if (inKdp[el_index][az_index][bin_index] != NanValue)
									{
										sum += inKdp[el_index][az_index][bin_index];
										number++;
									}
								}
							}
						}
					}
					if (number > 0)
					{
						float mean = sum / number;
						if (std::fabs(mean - inKdp[el][az][bin]) > _kdpFilterThreshold)
						{
							out_kdp[el][az][bin] = mean;
						}
					}
				}
			}
		}
	}

	return out_kdp;
}


std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::RadialSpaceFilling(const std::vector<std::vector<std::vector<float>>>& PhaseFoldp,
	const std::vector<std::vector<std::vector<float>>>& OriginalDp)
{
	std::vector<std::vector<std::vector<float>>> BinFilldp = Db1LinearBinFill(PhaseFoldp);

	/*新增判断 -- 如果整根都是无效值，那么整根都填充为0*/

#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
		for (int az = 0; az < _aznum; ++az)
			for (int bin = 0; bin < _binnum; ++bin)
				if (BinFilldp[el][az][bin] == NanValue)
					BinFilldp[el][az][bin] = 0;


#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
		for (int az = 0; az < _aznum; ++az)
			for (int bin = 0; bin < _binnum; ++bin)
				if (OriginalDp[el][az][bin] == NanValue)
					BinFilldp[el][az][bin] = NanValue;

	return BinFilldp;
}



//异常点去除
std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::Impl_RemoveAnomalies(
	const std::vector<std::vector<std::vector<float>>>& snrData,
	std::vector<std::vector<std::vector<float>>> inDp)
{
	/*此处inDp直接引用传递，被修改*/
	BoxUpperLimit(snrData, inDp);
	auto dp_result = BinDiffRemove(inDp, 60, 300);
	return dp_result;
}

#if 0
void RadarPhidpKdpQc::SubtractInitialPhase(std::vector<std::vector<std::vector<float>>>& original_data,
	const std::vector<std::vector<std::vector<float>>>& inSnr)
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		auto initial_phase = _initialPhaseList[el];
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (inSnr[el][az][bin] < _phidpSnrLimit)
				{
					original_data[el][az][bin] = NanValue;
				}
				if (original_data[el][az][bin] != NanValue)
				{
					original_data[el][az][bin] -= initial_phase;
				}
			}
		}
	}
}
#endif

void RadarPhidpKdpQc::SubtractInitialPhase(std::vector<std::vector<std::vector<float>>>& original_data)
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		auto initial_phase = _initialPhaseList[el];
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (original_data[el][az][bin] != NanValue)
				{
					original_data[el][az][bin] -= initial_phase;
				}
			}
		}
	}

}


Vec3D<float>::Type RadarPhidpKdpQc::MovingAverage(const Vec3D<float>::Type& InDp, const Vec3D<short>::Type& label)
{
#if 0
	vector<float> out_dp(InDp);

	for (int bin = Begbin; bin < Endbin; ++bin)
	{
		if (InDp[bin] != NanValue)
		{
			// 往左边进行查找 
			int leftnum = 0, leftindex = bin - 1;
			float leftsum{};
			// 往右边进行查找 
			int rightnum = 0, rightindex = bin + 1;
			float rightsum{};
			// 往左边进行查找 -- 找够size个点，找不够获取实际个数
			while (leftnum < num_of_point)
			{
				if (leftindex < 0)
					break;
				if (InDp[leftindex] != NanValue)
				{
					leftsum += InDp[leftindex];
					leftnum++;
				}
				leftindex--;
			}
			// 往右边进行查找 -- 找够size个点，找不够获取实际个数
			while (rightnum < num_of_point)
			{
				if (rightindex >= Endbin)
					break;
				if (InDp[rightindex] != NanValue)
				{
					rightsum += InDp[rightindex];
					rightnum++;
				}
				rightindex++;
			}
			float allsum = leftsum + rightsum + InDp[bin];
			int allnum = rightnum + leftnum + 1;
			out_dp[bin] = allsum / allnum;
		}
	}
	return out_dp;
#endif

	// 初始化结果数组
	std::vector<std::vector<std::vector<float>>> gooddata = InDp;
	// 定义滑动窗口大小
	int bin_window = 30;
#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> dp_nonan_value;
			std::vector<int> dp_nonan_index;
			initNonNaNValues(InDp[el][az], dp_nonan_value, dp_nonan_index);
			int nonansize = dp_nonan_value.size();
			// 遍历非 NaN 值
			for (int i = 0; i < dp_nonan_value.size(); ++i) {
				int mini = i - bin_window;
				if (mini < 0) mini = 0;
				int maxi = i + bin_window;
				if (maxi > nonansize - 1)
				{
					maxi = nonansize - 1;
				}
				double total = 0;
				int count = 0;
				for (int bin = mini; bin <= maxi; ++bin) {
					if (label[el][az][dp_nonan_index[bin]] == label[el][az][dp_nonan_index[i]]) {
						++count;
						total += dp_nonan_value[bin];
					}
				}
				gooddata[el][az][dp_nonan_index[i]] = total / count * 1.0;
			}
		}
	}
	return gooddata;
}



// Endbin 记得加1
Vec3D<float>::Type RadarPhidpKdpQc::MovingAverage(const Vec3D<float>::Type& InDp, const Vec3D<float>::Type& snrData, const Vec3D<short>::Type& label)
{

#if 0
	vector<float> out_dp(InDp);
	for (int bin = Begbin; bin < Endbin; ++bin)
	{
		if (InDp[bin] != NanValue and snrData[bin] < 15 and bin < 200)
		{
			// 往左边进行查找 
			int leftnum = 0, leftindex = bin - 1;
			float leftsum{};
			// 往右边进行查找 
			int rightnum = 0, rightindex = bin + 1;
			float rightsum{};
			// 往左边进行查找 -- 找够size个点，找不够获取实际个数
			while (leftnum < num_of_point)
			{
				if (leftindex < 0)
					break;
				if (InDp[leftindex] != NanValue)
				{
					leftsum += InDp[leftindex];
					leftnum++;
				}
				leftindex--;
			}
			// 往右边进行查找 -- 找够size个点，找不够获取实际个数
			while (rightnum < num_of_point)
			{
				if (rightindex >= Endbin)
					break;
				if (InDp[rightindex] != NanValue)
				{
					rightsum += InDp[rightindex];
					rightnum++;
				}
				rightindex++;
			}
			float allsum = leftsum + rightsum + InDp[bin];
			int allnum = rightnum + leftnum + 1;
			out_dp[bin] = allsum / allnum;
		}
	}

	return out_dp;

#endif
	// 初始化结果数组
	std::vector<std::vector<std::vector<float>>> gooddata = InDp;
	// 定义滑动窗口大小
	int bin_window = 60;
	float Snrlimit = 15;
	int binlimit = 200;


#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> dp_nonan_value;
			std::vector<int> dp_nonan_index;
			initNonNaNValues(InDp[el][az], dp_nonan_value, dp_nonan_index);

			int nonansize = dp_nonan_value.size();

			// 遍历非 NaN 值
			for (int i = 0; i < dp_nonan_value.size(); ++i) {
				if (snrData[el][az][dp_nonan_index[i]] < Snrlimit || dp_nonan_index[i] < binlimit) {

					int mini = i - bin_window;
					if (mini < 0) mini = 0;
					int maxi = i + bin_window;
					if (maxi > nonansize - 1)
					{
						maxi = nonansize - 1;
					}

					double total = 0;
					int count = 0;
					for (int bin = mini; bin <= maxi; ++bin) {
						if (label[el][az][dp_nonan_index[bin]] == label[el][az][dp_nonan_index[i]]) {
							++count;
							total += dp_nonan_value[bin];
						}
					}
					gooddata[el][az][dp_nonan_index[i]] = total / count * 1.0;
				}
			}
		}
	}
	return gooddata;
}

// 单独计算Kdp -- 小范围计算
std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::kdpCalculationPre(const std::vector<std::vector<std::vector<float>>>& BinDiffReDp)
{
	int window_size = kdpCalculationPre::bin_window;
	std::vector<std::vector<std::vector<float>>> kdp_data(_elnum, vector<vector<float>>(_aznum, vector<float>(_binnum, NanValue)));

#pragma omp parallel for schedule(dynamic)
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> dp_nonan_value;//无效值
			std::vector<int> dp_nonan_index;//无效值对应的下标
			// Populate dp_nonan_value and dp_nonan_index
			initNonNaNValues(BinDiffReDp[el][az], dp_nonan_value, dp_nonan_index);//
			for (int i = 0; i < dp_nonan_value.size(); ++i)
			{
				float A = 0, B = 0, C = 0, D = 0;
				int count = 0;
				for (int o = i - window_size; o <= i + window_size; ++o)
				{
					if (o < 0 || o >= dp_nonan_value.size() or abs(dp_nonan_index[o] - dp_nonan_index[i] > 100))
					{
						continue;
					}
					count += 1;
					A += o * _binResolution * o * _binResolution;
					B += o * _binResolution;
					C += o * _binResolution * dp_nonan_value[o];
					D += dp_nonan_value[o];
				}

				float a = 0, b = 0, temp = 0;
				temp = count * 1.0 * A - B * B;//分母不等于0时
				if (temp != 0)
				{
					a = (count * C - B * D) / temp;
					b = (A * D - B * C) / temp;
				}
				else
				{
					a = 0;
					b = 0;
				}
				kdp_data[el][az][dp_nonan_index[i]] = a * 0.5;
			}
		}
	}
	return kdp_data;
}

// 计算Kdp的std，并根据此值进行Phidp的滤除
std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::CalKdpStd1d(const std::vector<std::vector<std::vector<float>>>& KdpData, const std::vector<std::vector<std::vector<float>>>& PhidpData)
{
	int bin_window = kdpCalculationPre::bin_window;
	float kdpstd = kdpCalculationPre::kdp_std_limit;

	std::vector<std::vector<std::vector<float>>> returnDP = PhidpData;

#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (KdpData[el][az][bin] != NanValue)
				{
					int min_bin = std::max(0, bin - bin_window);
					int max_bin = std::min(_binnum - 1, bin + bin_window);

					int countvalue = 0;
					float snrExEx = 0, snrExx = 0;
					for (int bin_index = min_bin; bin_index <= max_bin; bin_index++)
					{
						if (KdpData[el][az][bin_index] != NanValue)
						{
							countvalue++;
							snrExEx += KdpData[el][az][bin_index];
							snrExx += KdpData[el][az][bin_index] * KdpData[el][az][bin_index];
						}
					}
					if (countvalue > 0)
					{
						float Dpstd = std::sqrt(snrExx / countvalue - (snrExEx / countvalue) * (snrExEx / countvalue));

						if (Dpstd < 0) Dpstd = 0;
						if (Dpstd > kdpstd)
							returnDP[el][az][bin] = NanValue;
					}
				}
			}
		}
	}
	return returnDP;
}


std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::CalDpStdStd2d(const std::vector<std::vector<std::vector<float>>>& KdpStdReDp)
{
	int az_wins = CalDpStdStd2d::az_window;
	int bin_wins = CalDpStdStd2d::bin_window;
	std::vector<std::vector<std::vector<float>>> DpStd(_elnum, vector<vector<float>>(_aznum, vector<float>(_binnum, NanValue)));

#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)//_elnum表示波束指向
	{
		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<int> az_indices;
			az_indices.reserve((2 * az_wins + 1));
			//将
			for (int offset = -az_wins; offset <= az_wins; ++offset) {
				int index = (az + offset + _aznum) % _aznum;
				//az_indices.push_back(index);
				az_indices.emplace_back(index);
			}

			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (KdpStdReDp[el][az][bin] != NanValue)
				{
					int min_bin = std::max(0, bin - bin_wins);
					int max_bin = std::min(_binnum - 1, bin + bin_wins);

					int countvalue = 0;
					float snrExEx = 0, snrExx = 0;
					for (int az_index = 0; az_index < az_indices.size(); az_index++)
					{
						for (int bin_index = min_bin; bin_index <= max_bin; bin_index++)
						{
							if (KdpStdReDp[el][az_indices[az_index]][bin_index] != NanValue)
							{
								countvalue++;
								snrExEx += KdpStdReDp[el][az_indices[az_index]][bin_index];
								snrExx += KdpStdReDp[el][az_indices[az_index]][bin_index] * KdpStdReDp[el][az_indices[az_index]][bin_index];
							}
						}
					}
					if (countvalue > 0)
					{
						float Dpstdvalue = std::sqrt(snrExx / countvalue - (snrExEx / countvalue) * (snrExEx / countvalue));
						//if (std::isnan(Dpstdvalue)) Dpstdvalue = 0;
						if (Dpstdvalue < 0) Dpstdvalue = 0;
						DpStd[el][az][bin] = Dpstdvalue;
					}
				}
			}
		}
	}
	return DpStd;
}


std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::CalDpStdStd1d(const std::vector<std::vector<std::vector<float>>>& KdpStdReDp, const std::vector<std::vector<std::vector<float>>>& DpStd2D)
{
	int bin_window = CalDpStdStd1d::bin_window;
	float thres2d = CalDpStdStd1d::thres2d;

	std::vector<std::vector<std::vector<float>>> DpStd1D(_elnum, vector<vector<float>>(_aznum, vector<float>(_binnum, NanValue)));

#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (KdpStdReDp[el][az][bin] != NanValue)
				{
					int tempbinS = bin_window;
					if (DpStd2D[el][az][bin] < thres2d)
						tempbinS = tempbinS / 2;
					int min_bin = std::max(0, bin - tempbinS);
					int max_bin = std::min(_binnum - 1, bin + tempbinS);
					int countvalue = 0;
					float snrExEx = 0, snrExx = 0;
					for (int bin_index = min_bin; bin_index <= max_bin; bin_index++)
					{
						if (KdpStdReDp[el][az][bin_index] != NanValue)
						{
							countvalue++;
							snrExEx += KdpStdReDp[el][az][bin_index];
							snrExx += KdpStdReDp[el][az][bin_index] * KdpStdReDp[el][az][bin_index];
						}
					}
					if (countvalue > 0)
					{
						float Dpstd = std::sqrt(snrExx / countvalue - (snrExEx / countvalue) * (snrExEx / countvalue));
						//if (std::isnan(Dpstd)) Dpstd = 0;
						if (Dpstd < 0) Dpstd = 0;
						DpStd1D[el][az][bin] = Dpstd;
					}
				}
			}
		}
	}
	return DpStd1D;
}


std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::RmvRrroDp(const std::vector<std::vector<std::vector<float>>>& KdpStdReDp, const std::vector<std::vector<std::vector<float>>>& DpStd1D)
{
	int bin_window = RmvRrroDp::bin_window;
	float diff_thres = RmvRrroDp::diff_thres;
	float std_thres = RmvRrroDp::std_thres;

	std::vector<std::vector<std::vector<float>>> returnDP = KdpStdReDp;
#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (KdpStdReDp[el][az][bin] != NanValue)
				{
					int min_bin = std::max(0, bin - bin_window);
					int max_bin = std::min(_binnum - 1, bin + bin_window);

					int niose_num = 0;
					int niose_num1 = 0;
					float nioseSum = 0;
					int valid_num = 0;

					for (int bin_index = min_bin; bin_index <= max_bin; bin_index++)
					{
						if (KdpStdReDp[el][az][bin_index] != NanValue)
						{
							valid_num++;
							if (DpStd1D[el][az][bin_index] > std_thres)
							{
								niose_num++;
							}
							if (DpStd1D[el][az][bin_index] < std_thres)
							{
								niose_num1++;
								nioseSum += KdpStdReDp[el][az][bin_index];
							}
						}
					}

					if (valid_num > 0)
					{
						float ratio = niose_num * 1.0 / valid_num * 1.0;
						if (ratio > 0.8)
						{
							returnDP[el][az][bin] = NanValue;
						}
						else if (ratio <= 0.2)
						{
							if (niose_num1 > 0)
							{
								float mean_stable_data = nioseSum / niose_num1 * 1.0;
								if (fabs(KdpStdReDp[el][az][bin] - mean_stable_data) > diff_thres and niose_num1 > 5)
									returnDP[el][az][bin] = mean_stable_data;
							}
						}
						else
						{
							returnDP[el][az][bin] = NanValue;
						}
					}
				}
			}
		}
	}
	return returnDP;
}


std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::RmvIsoPointRadial(const std::vector<std::vector<std::vector<float>>>& RemoveOutDp)
{
	int bin_window = 30;
	int NumYZ = 5;
	int RemoveNum = 10;
	std::vector<std::vector<std::vector<float>>> returnDP = RemoveOutDp;
#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			int bin = 0;
			while (bin < _binnum)
			{
				if (RemoveOutDp[el][az][bin] != NanValue)
				{
					int start = bin;
					while (bin < _binnum and RemoveOutDp[el][az][bin] != NanValue)
					{
						bin++;
					}
					if (bin - start < NumYZ)
					{
						int min_bin = std::max(0, bin - bin_window);
						int max_bin = std::min(_binnum - 1, bin + bin_window);

						int valid_num = std::count_if(RemoveOutDp[el][az].begin() + min_bin, RemoveOutDp[el][az].begin() + max_bin + 1, [](float value) {
							return value != NanValue;
							});

						if (valid_num < RemoveNum)
						{
							fill(returnDP[el][az].begin() + start, returnDP[el][az].begin() + bin + 1, NanValue);
						}
					}
				}
				else
				{
					bin += 1;
				}

			}
		}
	}
	return returnDP;
}


std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::Impl_PhidpProcess(const std::vector<std::vector<std::vector<float>>>& PhidpData)
{
	/*Step0: 初始相位的处理*/
#pragma omp parallel for
	for (int idx = 0; idx < _initialPhaseList.size(); ++idx) {
		_initialPhaseList[idx] = _initialPhaseList[idx] * 0.5f;
	}

	std::vector<std::vector<std::vector<float>>> original_dp = DpNegation(PhidpData);

	/*Step1: 去折叠*/
	Vec3D<float>::Type plus_data = UnfoldPhaseData(original_dp);

	/*Step2: 折叠处理*/

	Vec3D<float>::Type unfoldDp = ProcessUnFoldData(original_dp, plus_data, UnFoldData::window_size);

	/*Step3: Phidp 整体减去初相*/
	SubtractInitialPhase(unfoldDp);
	return unfoldDp;
}


std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::Impl_PhidpRemoveError(const std::vector<std::vector<std::vector<float>>>& FoldDp)
{

	//string PrePath = "F:\\YouHuaTest\\Kdp\\PyParam\\CNpy\\";
	//string TempTimeStamp = RadarData::get_cite_timeStamp();
	//string Oringnal_Phidp = "";

	/*Step1: 相位标准差去除前200点的异常值（与业务一致）*/
	Vec3D<float>::Type dp_after_abnormal = ErrorRemove(FoldDp);
	//Oringnal_Phidp = PrePath + TempTimeStamp + "_3_1_Remove_200_std_dp.npy";
	//WriteNpyInit(dp_after_abnormal, _elnum, _aznum, _binnum, NanValue, Oringnal_Phidp);


	/*Step2: 相邻距离库去异常值（与业务一致）*/
	Vec3D<float>::Type dp_after_remove = BinDiffRemove(dp_after_abnormal, 30, 300);
	//Oringnal_Phidp = PrePath + TempTimeStamp + "_3_2_Remove_diff_dp.npy";
	//WriteNpyInit(dp_after_remove, _elnum, _aznum, _binnum, NanValue, Oringnal_Phidp);

	/*Step3: 单独计算Kdp -- 小范围计算*/
	Vec3D<float>::Type KdpValue = kdpCalculationPre(dp_after_remove);
	//Oringnal_Phidp = PrePath + TempTimeStamp + "_3_3_Remove_kdpvalue.npy";
	//WriteNpyInit(KdpValue, _elnum, _aznum, _binnum, NanValue, Oringnal_Phidp);

	/*Step4: 对kdp_std超过10 的区域进行去除*/
	Vec3D<float>::Type KdpStdReDp = CalKdpStd1d(KdpValue, dp_after_remove);
	//Oringnal_Phidp = PrePath + TempTimeStamp + "_3_3_Remove_kdp_std_dp.npy";
	//WriteNpyInit(KdpStdReDp, _elnum, _aznum, _binnum, NanValue, Oringnal_Phidp);

	/*Step5: 二维标准差的计算 以大小为3*21的窗口计算二维标准差std_2d */
	std::vector<std::vector<std::vector<float>>> DpStd2d = CalDpStdStd2d(KdpStdReDp);

	//Oringnal_Phidp = PrePath + TempTimeStamp + "_3_4_Remove_noise_dp-DpStd2d.npy";
	//WriteNpyInit(DpStd2d, _elnum, _aznum, _binnum, NanValue, Oringnal_Phidp);

	/*Step6: 对std_2d<25的数据以前后3个点的窗口计算一维标准差，对std_2d>=25的数据以前后7个点的窗口计算一维标准差std_1d */
	std::vector<std::vector<std::vector<float>>> DpStd1d = CalDpStdStd1d(KdpStdReDp, DpStd2d);
	//Oringnal_Phidp = PrePath + TempTimeStamp + "_3_4_Remove_noise_dp-DpStd1d.npy";
	//WriteNpyInit(DpStd1d, _elnum, _aznum, _binnum, NanValue, Oringnal_Phidp);

	/*Step7: 根据条件滤除 */
	std::vector<std::vector<std::vector<float>>>  RmvRrroDpData = RmvRrroDp(KdpStdReDp, DpStd1d);
	//Oringnal_Phidp = PrePath + TempTimeStamp + "_3_4_Remove_noise_dp.npy";
	//WriteNpyInit(RmvRrroDpData, _elnum, _aznum, _binnum, NanValue, Oringnal_Phidp);

	// 计算每一段连续有效值的点数，当点数满足小于5，同时当前点前后开窗30个点，有效点数满足小于10时，认为当前连续有效段为离散点，进行去除
	/*Step8: 去除孤立点*/
	std::vector<std::vector<std::vector<float>>> dp_after_outliers = RemoveOutliers(RmvRrroDpData, 7);
	std::vector<std::vector<std::vector<float>>> RmvIsoPointDp = RmvIsoPointRadial(dp_after_outliers);

	///*Step9: 滑动平均*/
	//auto final_dp = Impl_MovingAverage(dp_after_outliers, 30);

	return RmvIsoPointDp;
}


std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::ImplSmoothDpFunc(const std::vector<std::vector<std::vector<float>>>& InDp, int SnrSmoothNum)
{
	std::vector<std::vector<std::vector<float>>> SmoothDp = InDp;
#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (InDp[el][az][bin] != NanValue)
				{
					int min_bin = std::max(0, bin - SnrSmoothNum);
					int max_bin = std::min(_binnum - 1, bin + SnrSmoothNum);
					int countvalue = 0;
					float DpSum = 0;
					for (int bin_index = min_bin; bin_index <= max_bin; bin_index++)
					{
						if (InDp[el][az][bin_index] != NanValue)
						{
							countvalue++;
							DpSum += InDp[el][az][bin_index];
						}
					}
					if (countvalue > 0)
					{
						SmoothDp[el][az][bin] = DpSum / countvalue * 1.0;
					}
				}
			}
		}
	}
	return SmoothDp;
}

// 分段并合并满足条件的段，同时去除点数小于10的段
std::vector<Segment> RadarPhidpKdpQc::segmentAndMerge(const std::vector<float>& data) {
	std::vector<Segment> segments;
	int start = -1;
	int end = -1;
	int tag = 1;  // 初始化标记

	// 按照连续有效值进行分段
	for (size_t i = 0; i < data.size(); ++i) {
		if (data[i] != NanValue) {
			if (start == -1) {
				start = static_cast<int>(i);
			}
			end = static_cast<int>(i);
		}
		else {
			if (start != -1) {
				Segment seg;
				seg.start = start;
				seg.end = end;
				seg.tag = tag++;  // 为当前段分配标记并递增标记值
				segments.push_back(seg);
				start = -1;
				end = -1;
			}
		}
	}

	// 处理最后一段数据
	if (start != -1) {
		Segment seg;
		seg.start = start;
		seg.end = end;
		seg.tag = tag++;  // 为最后一段分配标记并递增标记值
		segments.push_back(seg);
	}



	if (segments.size() > 1)
	{
		// 合并满足条件的段
		for (size_t i = 0; i < segments.size() - 1; ++i) {
			int end1 = segments[i].end;
			int start2 = segments[i + 1].start;
			float dp_1 = data[end1];
			float dp_2 = data[start2];
			int range_diff = std::abs(start2 - end1);
			float dp_diff = std::abs(dp_2 - dp_1);//后一段起始和当前段的最后差值小于20， 距离库差值小于100，则合并
			if (range_diff <= 100 && dp_diff <= 20) {
				// 合并两段数据
				segments[i].end = segments[i + 1].end;
				segments[i].tag = std::min(segments[i].tag, segments[i + 1].tag);  // 合并后保留较小的标记
				// 移除合并后的第二段数据
				segments.erase(segments.begin() + i + 1);
				--i; // 因为移除了一个元素，所以需要回退索引
			}
		}
	}
	return segments;
}

std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::DpVolProc(const std::vector<std::vector<std::vector<float>>>& RmvIsoPointDp, std::vector<std::vector<std::vector<short>>>& Lable)
{
	std::vector<std::vector<std::vector<float>>> DpVolProcDp = RmvIsoPointDp;
#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			vector<Segment> TempSegment = segmentAndMerge(RmvIsoPointDp[el][az]);
			std::vector<Segment> validSegments;
			if (TempSegment.size() > 0)
			{
				int tag = 1;
				for (const auto& seg : TempSegment) {
					int pointCount = seg.end - seg.start + 1;
					if (pointCount >= 10) {
						Segment validSeg = seg;
						validSeg.tag = tag++;
						validSegments.push_back(validSeg);
					}
					else
					{
						fill(DpVolProcDp[el][az].begin() + seg.start, DpVolProcDp[el][az].begin() + seg.end + 1, NanValue);
					}
				}
			}
			if (validSegments.size() > 0)
				for (int Segindex = 0; Segindex < validSegments.size(); Segindex++)
					fill(Lable[el][az].begin() + validSegments[Segindex].start, Lable[el][az].begin() + validSegments[Segindex].end + 1, validSegments[Segindex].tag);
		}
	}
	return DpVolProcDp;
}

std::vector<std::vector<std::vector<float>>> RadarPhidpKdpQc::Impl_MovingAverage(
	const std::vector<std::vector<std::vector<float>>>& InDp,
	const std::vector<std::vector<std::vector<float>>>& snrData,
	std::vector<std::vector<std::vector<short>>>& label)
{
	Vec3D<float>::Type FirstSmoothDp = MovingAverage(InDp, snrData, label);
	Vec3D<float>::Type SecondSmoothDp = MovingAverage(FirstSmoothDp, label);
	return SecondSmoothDp;
}




std::pair<std::vector<std::vector<std::vector<float>>>, std::vector<std::vector<std::vector<float>>>> RadarPhidpKdpQc::Impl_KdpProcess(const std::vector<std::vector<std::vector<float>>>& inDpForKdp,
	SVariableData& radar_data,
	const std::vector<float>& elList)
{
	//string PrePath = "F:\\YouHuaTest\\Kdp\\PyParam\\CNpy\\";
	//string TempTimeStamp = RadarData::get_cite_timeStamp();
	//string Oringnal_Phidp = "";

	const auto& inSnr = radar_data.arrSnr;

	// 存储分段结果
	std::vector<std::vector<std::vector<short>>> label(_elnum, vector<vector<short>>(_aznum, vector<short>(_binnum, 0)));
	// 分段处理-- 我提前知道了每个径向的分段情况
	std::vector<std::vector<std::vector<float>>> DpSegmentDp = DpVolProc(inDpForKdp, label);

	//Oringnal_Phidp = PrePath + TempTimeStamp + "_4_2_Calculation_onlyfit_out_solitude_label.npy";
	//WriteNpyInitshort(label, _elnum, _aznum, _binnum, Oringnal_Phidp);
	//Oringnal_Phidp = PrePath + TempTimeStamp + "_4_2_Calculation_onlyfit_out_solitude.npy";
	//WriteNpyInit(DpSegmentDp, _elnum, _aznum, _binnum, NanValue, Oringnal_Phidp);

	// 径向平滑
	std::vector<std::vector<std::vector<float>>> SmoothDp = Impl_MovingAverage(DpSegmentDp, inSnr, label);


	// 填充 -- 注意分段的调整
	//Oringnal_Phidp = PrePath + TempTimeStamp + "_4_3_Calculation_onlyfit_sliding_mean.npy";
	//WriteNpyInit(SmoothDp, _elnum, _aznum, _binnum, NanValue, Oringnal_Phidp);



	// 填充
	auto [dp_meanFill, lableNew] = Db1LinearBinFill(SmoothDp, label);

	auto phidp_original = radar_data.arrDbz;
#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
		for (int az = 0; az < _aznum; ++az)
			for (int bin = 0; bin < _binnum; ++bin)
				if (phidp_original[el][az][bin] == NanValue)
				{
					dp_meanFill[el][az][bin] = NanValue;
					lableNew[el][az][bin] = 0;
				}


	//Oringnal_Phidp = PrePath + TempTimeStamp + "_4_4_Calculation_onlyfit_f_1.npy";
	//WriteNpyInit(dp_meanFill, _elnum, _aznum, _binnum, NanValue, Oringnal_Phidp);
	//Oringnal_Phidp = PrePath + TempTimeStamp + "_4_4_Calculation_onlyfit_f_1-label.npy";
	//WriteNpyInitshort(lableNew, _elnum, _aznum, _binnum, Oringnal_Phidp);


	std::vector<std::vector<std::vector<float>>> final_phidp;


	auto kdp = KdpCalculationOnlyfit(dp_meanFill, _dbzMean, lableNew, final_phidp);

	//Oringnal_Phidp = PrePath + TempTimeStamp + "_4_5_Calculation_kdp.npy";
	//WriteNpyInit(kdp, _elnum, _aznum, _binnum, NanValue, Oringnal_Phidp);

	//Oringnal_Phidp = PrePath + TempTimeStamp + "_4_6_Calculation_fit_dp_slope.npy";
	//WriteNpyInit(final_phidp, _elnum, _aznum, _binnum, NanValue, Oringnal_Phidp);

	/*med_data的三值滤波*/
	auto mean_kdp = ThreeWayMeanFilter(kdp);

	//Oringnal_Phidp = PrePath + TempTimeStamp + "_4_7_Calculation_kdp_mean.npy";
	//WriteNpyInit(mean_kdp, _elnum, _aznum, _binnum, NanValue, Oringnal_Phidp);


	return std::make_pair(final_phidp, mean_kdp);
}