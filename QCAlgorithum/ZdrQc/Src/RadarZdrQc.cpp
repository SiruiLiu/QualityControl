#include "RadarZdrQc.h"
#include "../Config/ZdrQcConfig.h"
#include "../../../GlobalVariable/RadarSingleton.h"

RadarZdrQc::RadarZdrQc(json& Qcjson)
{
	//_MeanDiffVpt = Qcjson["MeanDiffVpt"];

	 _VarVpt01 = Qcjson["VarVpt01"];
	 _VarVpt02 = Qcjson["VarVpt02"];
	 _VarVpt03 = Qcjson["VarVpt03"];
}

std::vector<std::vector<std::vector<float>>> RadarZdrQc::Impl_ZdrAzimuthFilter(
	const std::vector<std::vector<std::vector<float>>>& inZdr)
{
	std::vector<std::vector<std::vector<float>>> out_zdr(inZdr);
	_elnum = inZdr.size();
	_aznum = inZdr[0].size();
	_binnum = inZdr[0][0].size();

#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			int leftAzIndex = (az - azimuthFilterRadius + _aznum) % _aznum;
			int rightAzIndex = (az + azimuthFilterRadius) % _aznum;
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (inZdr[el][leftAzIndex][bin] != NanValue && inZdr[el][az][bin] != NanValue && inZdr[el][rightAzIndex][bin] != NanValue)
				{
					if (fabs(inZdr[el][leftAzIndex][bin] - inZdr[el][az][bin]) > zdrDifferenceThreshold &&
						fabs(inZdr[el][rightAzIndex][bin] - inZdr[el][az][bin]) > zdrDifferenceThreshold)
					{
						out_zdr[el][az][bin] = (inZdr[el][leftAzIndex][bin] + inZdr[el][rightAzIndex][bin]) / 2;
					}
				}
			}
		}
	}
	return out_zdr;
}

void RadarZdrQc::Impl_OverallOutliersFilter(std::vector<std::vector<std::vector<float>>>& inZdr)
{
	_elnum = inZdr.size();
	_aznum = inZdr[0].size();
	_binnum = inZdr[0][0].size();
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{

				/*正常来讲zdr的取值范围不应该超过-8和小于8，但因为解析出来的数据以10倍*/
				if (inZdr[el][az][bin] != NanValue)
				{
					if (inZdr[el][az][bin] < -8 || inZdr[el][az][bin] > 8)
					{
						inZdr[el][az][bin] = NanValue;
					}
				}
			}
		}
	}
}

std::vector<std::vector<std::vector<float>>> RadarZdrQc::Impl_OutliersHandler(const std::vector<std::vector<std::vector<float>>>& inZdr)
{

	std::vector<std::vector<std::vector<float>>> out_zdr(inZdr);

#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (inZdr[el][az][bin] != NanValue)
				{
					int mini = std::max(0, bin - _outliersWindows);
					int maxi = std::min(_binnum - 1, bin + _outliersWindows);
					if (inZdr[el][az][mini] != NanValue && inZdr[el][az][maxi] != NanValue)
					{
						float diff1 = inZdr[el][az][bin] - inZdr[el][az][mini];
						float diff2 = inZdr[el][az][bin] - inZdr[el][az][maxi];
						float max_value = diff1 > diff2 ? diff1 : diff2;
						if (diff1 * diff2 > 0 && max_value > _badThreshold)
						{
							out_zdr[el][az][bin] = (inZdr[el][az][mini] + inZdr[el][az][maxi]) / 2.0;
						}
					}
				}
			}
		}
	}
	return out_zdr;
}

std::vector<std::vector<std::vector<float>>> RadarZdrQc::Impl_ZdrSmoothing(
	const std::vector<std::vector<std::vector<float>>>& inZdr,
	const std::vector<std::vector<std::vector<float>>>& inSnr)
{

	std::vector<std::vector<std::vector<float>>> out_zdr(inZdr);
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		int minel = std::max(0, el - _widK);
		int maxel = std::min(_elnum - 1, el + _widK);

		for (int az = 0; az < _aznum; az++)
		{
			int minaz = std::max(0, az - _widJ);
			int maxaz = std::min(_aznum - 1, az + _widJ);

			for (int bin = 0; bin < _binnum; bin++)
			{
				if (inZdr[el][az][bin] != NanValue)
				{
					/*确定边界范围*/
					int mini = std::max(0, bin - _widI);
					int maxi = std::min(_binnum - 1, bin + _widI);

					/*求窗口内的snr、经过订正的snr均值*/
					int ave_snr = 0;
					int ave_snr_sum = 0;
					int ave_snr_count = 0;

					for (int el_index = minel; el_index <= maxel; el_index++)
					{
						for (int az_index = minaz; az_index <= maxaz; az_index++)
						{
							for (int bin_index = mini; bin_index <= maxi; bin_index++)
							{
								if (inSnr[el_index][az_index][bin_index] != NanValue)
								{
									ave_snr_sum += inSnr[el_index][az_index][bin_index];
									ave_snr_count++;
								}
							}
						}
					}
					if (ave_snr_count == 0)
						continue;
					/*求平均*/
					ave_snr = ave_snr_sum * 1.0 / ave_snr_count * 1.0;
					float var_threshold = 0;
					int bin_windows_temp = 0;
					if (ave_snr >= 25.0)
					{
						var_threshold = _VarVpt03;
						bin_windows_temp = 3;
					}
					else if (ave_snr >= 10.0 and ave_snr < 25)
					{
						var_threshold = _VarVpt02;
						bin_windows_temp = 2;
					}
					else if (ave_snr >= 0 and ave_snr < 10)
					{
						var_threshold = _VarVpt01;
						bin_windows_temp = 1;
					}
					bin_windows_temp = 0;
					/*获取该仰角层的zdr均值与方差*/
					int mean_num = 0;
					float mean_sum = 0.0;
					for (int el_index = minel; el_index <= maxel; el_index++)
					{
						for (int az_index = minaz; az_index <= maxaz; az_index++)
						{
							for (int bin_index = mini + bin_windows_temp; bin_index <= maxi - bin_windows_temp; bin_index++)
							{
								if (inZdr[el_index][az_index][bin_index] != NanValue)
								{
									mean_num++;
									mean_sum += inZdr[el_index][az_index][bin_index];
								}
							}
						}
					}
					if (mean_num <= 0)
					{
						continue;
					}
					float mean_value = mean_sum / mean_num * 1.0;
					float var_sum = 0.0;
					/*获取方差*/
					for (int el_index = minel; el_index <= maxel; el_index++)
					{
						for (int az_index = minaz; az_index <= maxaz; az_index++)
						{
							for (int bin_index = mini + bin_windows_temp; bin_index <= maxi - bin_windows_temp; bin_index++)
							{
								if (inZdr[el_index][az_index][bin_index] != NanValue)
								{
									var_sum += fabs((inZdr[el_index][az_index][bin_index] - mean_value)) * fabs((inZdr[el][az_index][bin_index] - mean_value));
								}
							}
						}
					}
					float variance = var_sum / mean_num; //方差

					int Tow_mean_num = 0;
					float Tow_mean_sum = 0.0;

					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini + bin_windows_temp; bin_index <= maxi - bin_windows_temp; bin_index++)
						{
							if (inZdr[el][az_index][bin_index] != NanValue)
							{
								Tow_mean_num++;
								Tow_mean_sum += inZdr[el][az_index][bin_index];
							}
						}
					}
					if (Tow_mean_num > 0)
					{
						float Tow_mean_value = Tow_mean_sum / Tow_mean_num * 1.0;
						if (variance > var_threshold)
						{
							out_zdr[el][az][bin] = Tow_mean_value;
						}
					}
				}
			}
		}
	}
	return out_zdr;
}



std::vector<std::vector<std::vector<float>>> RadarZdrQc::Impl_ZdrSmoothing(const std::vector<std::vector<std::vector<float>>>& inZdr)
{
	_elnum = inZdr.size();
	_aznum = inZdr[0].size();
	_binnum = inZdr[0][0].size();
	std::vector<std::vector<std::vector<float>>> out_zdr(inZdr);
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		for (int az = 0; az < _aznum; az++)
		{
			int minaz = std::max(0, az - ZdrMeanSmooth::azWinds);
			int maxaz = std::min(_aznum - 1, az + ZdrMeanSmooth::azWinds);

			for (int bin = 0; bin < _binnum; bin++)
			{
				if (inZdr[el][az][bin] != NanValue)
				{
					/*确定边界范围*/
					int mini = std::max(0, bin - ZdrMeanSmooth::binWinds);
					int maxi = std::min(_binnum - 1, bin + ZdrMeanSmooth::binWinds);

					/*求窗口内的snr、经过订正的snr均值*/
					float zdrWindsSum = 0;
					int ZdrwindsCount = 0;
					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							if (inZdr[el][az_index][bin_index] != NanValue)
							{
								zdrWindsSum += inZdr[el][az_index][bin_index];
								ZdrwindsCount++;
							}
						}
					}

					if (ZdrwindsCount == 0)
						continue;
					/*求平均*/
					float zdrWindsMean = zdrWindsSum / ZdrwindsCount * 1.0;
					if (fabs(inZdr[el][az][bin] - zdrWindsMean) > _MeanDiffVpt)
					{
						out_zdr[el][az][bin] = zdrWindsMean;

					}
				}
			}
		}
	}
	return out_zdr;
}
