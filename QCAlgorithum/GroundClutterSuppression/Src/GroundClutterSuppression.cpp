#include "GroundClutterSuppression.h"
#include "../Config/GroundClutterSuppressionConfig.h"


std::vector<std::vector<std::vector<float>>> GroundSuppression::ComputeStdDeviation(
	const std::vector<std::vector<std::vector<float>>>& dpfloat)
{


	std::vector<std::vector<std::vector<float>>> dp_std(_elnum, std::vector<std::vector<float> >(_aznum, std::vector<float>(_binnum, 0.0)));
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			int minaz = az - az_window < 0 ? 0 : az - az_window;
			int maxaz = az + az_window > _aznum - 1 ? _aznum - 1 : az + az_window;

			for (int bin = 0; bin < dpfloat[el][az].size(); bin++)
			{
				if (dpfloat[el][az][bin] != NanValue)/*认为是有效值*/
				{
					/*确定边界范围*/
					int mini = bin - bin_window < 0 ? 0 : bin - bin_window;
					int maxi = bin + bin_window > dpfloat[el][az].size() - 2 ? dpfloat[el][az].size() - 2 : bin + bin_window;

					float sumvalue = 0.0;
					int count = 0;

					for (int i = minaz; i <= maxaz; i++)
					{
						for (int j = mini; j <= maxi; j++)
						{
							/*认为两者均为有效值*/
							if (dpfloat[el][i][j] != NanValue && dpfloat[el][i][j + 1] != NanValue)
							{
								float temvalue = dpfloat[el][i][j] - dpfloat[el][i][j + 1];
								sumvalue += temvalue * temvalue;
								count++;
							}
						}
					}
					if (count > 0)
					{
						dp_std[el][az][bin] = std::sqrt(sumvalue / count * 1.0);
					}
				}
			}
		}
	}
	return dp_std;
}


std::vector<std::vector<std::vector<float>>> GroundSuppression::ComputeVariance(
	const std::vector<std::vector<std::vector<float>>>& inZdr)
{
	vector<vector<vector<float>>> var_zdr(_elnum, vector<vector<float>>(_aznum, vector<float>(_binnum, NanValue)));

#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			/*确定方位范围*/
			int minaz = std::max(0, az - window_size);
			int maxaz = std::min(_aznum - 1, az + window_size);
			for (int bin = 0; bin < inZdr[el][az].size(); ++bin)
			{
				if (inZdr[el][az][bin] != NanValue)
				{
					/*径向距离开窗 -- 窗口大小为3*/
					int maxi = bin + window_size >= _binnum ? _binnum - 1 : bin + window_size;
					int mini = std::max(0, bin - window_size);

					float summean = 0.0;
					float sumvariance = 0.0;
					int countmean = 0;
					/*计算均值*/
					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							if (inZdr[el][az_index][bin_index] != NanValue)
							{
								float value = inZdr[el][az_index][bin_index];
								summean += value;
								sumvariance += value * value;
								countmean++;
							}
						}
					}

					if (countmean > 0)
					{
						float veinMean = summean / countmean;
						float variance = (sumvariance / countmean) - (veinMean * veinMean);
						var_zdr[el][az][bin] = variance;
					}
				}
			}
		}
	}
	return var_zdr;

}



std::vector<std::vector<std::vector<float>>> GroundSuppression::ComputeIntenseDiff(
	const vector<vector<vector<float>>>& inDbz, const std::vector<float>& elV)
{
	std::vector<std::vector<std::vector<float>>> diff_data(_elnum, vector<vector<float>>(_aznum, vector<float>(_binnum, NanValue)));

#pragma omp parallel for
	for (int i = 0; i < _elnum - 3; i++)
	{
		for (int j = 0; j < _aznum; j++)
		{
			for (int k = 0; k < inDbz[i][j].size(); k++)
			{
				if (k * 1.0 * 30.0 * sin(elV[i] * pim / 180.0) < 2000)
				{
					int di_index_temp = round(k * 1.0 / cos(elV[i] * pim / 180.0));
					int gao_index_temp = round(k * 1.0 / cos(elV[i + 2] * pim / 180.0));
					if (di_index_temp >= _binnum || gao_index_temp >= _binnum)
					{
						diff_data[i][j][k] = NanValue;
						continue;
					}
					if (di_index_temp < 0)di_index_temp = 0;
					if (gao_index_temp < 0)gao_index_temp = 0;
					if (inDbz[i][j][di_index_temp] - inDbz[i + 2][j][gao_index_temp] >= 0)
					{
						diff_data[i][j][k] = inDbz[i][j][di_index_temp] - inDbz[i + 2][j][gao_index_temp];
					}
				}
				else
				{
					diff_data[i][j][k] = NanValue;
				}
			}
		}
	}
	return diff_data;
}


void GroundSuppression::Impl_ClutterRemove_Zdr(std::vector<std::vector<std::vector<float>>> dpfloat, 
										SVariableData& radar_data, const std::vector<float>& elVList)
{

	auto& inDbz = radar_data.arrDbz;
	auto& inSw = radar_data.arrWid;
	auto& inZdr = radar_data.arrZdr;
	auto& inSnr = radar_data.arrSnr;
	auto& inVel = radar_data.arrVel;
	auto& inVelv = radar_data.arrVelV;
	auto& inCc = radar_data.arrCc;
	auto& inDp = radar_data.arrDp;
	auto& inKdp = radar_data.arrKdp;

	//维度获取
	_elnum = inDbz.size();
	_aznum = inDbz[0].size();
	_binnum = inDbz[0][0].size();

	/*Step1 : 开窗操作：计算每个点在3*11范围内的标准差*/
	std::vector<std::vector<std::vector<float>>> dp_std = ComputeStdDeviation(dpfloat);

	/*Step3: 计算zdr方差*/
	std::vector<std::vector<std::vector<float>>> var_zdr = ComputeVariance(inZdr);

	/*Step4: 一元化*/
	std::vector<float> valid_var_value;
	// TODO：新增多线程测试
	for (const auto& iEl : var_zdr)
	{
		for (const auto& iAz : iEl)
		{
			for (const auto& value : iAz)
			{
				if (value != NanValue)
				{
					valid_var_value.push_back(value);
				}
			}
		}
	}
	float var_upper_Limit = GetLimits(valid_var_value);

	/*Step5: 计算强度差值*/

	auto diff_dbz = ComputeIntenseDiff(inDbz, elVList);

	std::vector<float> valid_diff_dbz;
	// TODO：新增多线程测试
	for (int i = 0; i < _elnum; i++)
	{
		for (int j = 0; j < _aznum; j++)
		{
			for (int k = 0; k < inDbz[i][j].size(); k++)
			{
				if (diff_dbz[i][j][k] != NanValue)
				{
					valid_diff_dbz.push_back(diff_dbz[i][j][k]);
				}
			}
		}
	}

	/*Step6: 一元化*/
	short res_Height_Up = GetLimits(valid_diff_dbz);

	std::cout << "res Height up: " << res_Height_Up << std::endl;


	/*Step7: 剔除不合理值*/

#if 1

	int in_out_index = 0;
	int GrobPhidp = 80;
#pragma omp parallel for
	for (int i = 0; i < _elnum; i++)
	{
		for (int j = 0; j < _aznum; j++)
		{
			for (int k = 250; k < inDbz[i][j].size(); k++)
			{
				if (k > in_out_index)
				{
					if (inSw[i][j][k] < 1 && var_zdr[i][j][k] > var_upper_Limit && dp_std[i][j][k] > GrobPhidp && dp_std[i][j][k] != NanValue && sin(elVList[i] / 180.0 * PI) * k * 0.03 < 3)
					{
						//std::cout << i << " " << j << " " << k << " c1" << std::endl;
						inDbz[i][j][k] = NanValue;

					}
					if (fabs(inVelv[i][j][k]) <= 2 && var_zdr[i][j][k] > var_upper_Limit && dp_std[i][j][k] > GrobPhidp && dp_std[i][j][k] != NanValue && sin(elVList[i] / 180.0 * PI) * k * 0.03 < 3)
					{
						//std::cout << k << " c2" << std::endl;
						inDbz[i][j][k] = NanValue;
					}
				}
			}
		}
	}
#endif


#if 1
#pragma omp parallel for
	for (int i = 0; i < _elnum; i++)
	{
		for (int j = 0; j < _aznum; j++)
		{
			for (int k = 0; k < 250; k++)
			{
				if (k > in_out_index)
				{
					if (var_zdr[i][j][k] > var_upper_Limit && sin(elVList[i] / 180.0 * PI) * k * 0.03 < 3)
					{
						inDbz[i][j][k] = NanValue;

					}
					if (var_zdr[i][j][k] > var_upper_Limit && sin(elVList[i] / 180.0 * PI) * k * 0.03 < 3)
					{
						inDbz[i][j][k] = NanValue;
					}
				}

			}
		}
	}
#endif

#if 1
#pragma omp parallel for
	for (int i = 0; i < _elnum; i++)
	{
		for (int j = 0; j < _aznum; j++)
		{
			for (int k = 250; k < inDbz[i][j].size(); k++)
			{
				if (inSw[i][j][k] < 1 && (diff_dbz[i][j][k] != NanValue && (diff_dbz[i][j][k] > res_Height_Up)) && dp_std[i][j][k] > GrobPhidp && sin(elVList[i] / 180.0 * PI) * k * 0.03 < 3)
				{
					inDbz[i][j][k] = NanValue;

				}
				if (fabs(inVelv[i][j][k]) <= 2 && (diff_dbz[i][j][k] != NanValue && (diff_dbz[i][j][k] > res_Height_Up)) && dp_std[i][j][k] > GrobPhidp && sin(elVList[i] / 180.0 * PI) * k * 0.03 < 3)
				{
					inDbz[i][j][k] = NanValue;

				}
			}
		}
	}
#endif

#if 1
#pragma omp parallel for
	for (int i = 0; i < _elnum; i++)
	{
		for (int j = 0; j < _aznum; j++)
		{
			for (int k = 0; k < 250; k++)
			{
				if (diff_dbz[i][j][k] != NanValue && (diff_dbz[i][j][k] > res_Height_Up) && sin(elVList[i] / 180.0 * PI) * k * 0.03 < 3)
				{
					inDbz[i][j][k] = NanValue;

				}
				if (diff_dbz[i][j][k] != NanValue && (diff_dbz[i][j][k] > res_Height_Up) && sin(elVList[i] / 180.0 * PI) * k * 0.03 < 3)
				{
					inDbz[i][j][k] = NanValue;

				}
			}
		}
	}
#endif


	/*Step8: 去除其他面的地物*/

#pragma omp parallel for
	for (int i = 0; i < _elnum; i++)
	{
		for (int j = 0; j < _aznum; j++)
		{
			for (int k = 0; k < inDbz[i][j].size(); k++)
			{
				if (inDbz[i][j][k] == NanValue)
				{
					inVelv[i][j][k] = NanValue;
					inSnr[i][j][k] = NanValue;
					inVel[i][j][k] = NanValue;
					inSw[i][j][k] = NanValue;
					inZdr[i][j][k] = NanValue;
					inCc[i][j][k] = NanValue;
					inDp[i][j][k] = NanValue;
					inKdp[i][j][k] = NanValue;
				}
			}
		}
	}
}