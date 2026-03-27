#include "RadarSmooth.h"


RadarSmooth::RadarSmooth(json QcJson)
{
	_az_winds = QcJson["isRadarSmooth"]["isRadarSmooth_01"]["az_winds"];
	_bin_winds = QcJson["isRadarSmooth"]["isRadarSmooth_01"]["bin_winds"];

	int _SnrVpt1 = QcJson["isRadarSmooth"]["isRadarSmooth_01"]["SnrVpt1"];;
	int _SnrVpt2 = QcJson["isRadarSmooth"]["isRadarSmooth_01"]["SnrVpt2"];;

	_DataMeanDiffVpt = QcJson["isRadarSmooth"]["isRadarSmooth_01"]["DataMeanDiffVpt"];
	_DataMeanDiffOffset = QcJson["isRadarSmooth"]["isRadarSmooth_01"]["DataMeanDiffOffset"];
}

RadarSmooth::~RadarSmooth()
{
}

int RadarSmooth::Impl_RadarSmooth_Func(SVariableData& radar_data, const vector<vector<vector <float>>>& hvMax, const vector<vector<vector <float>>>& PhidpMax, bool zdrsmooth)
{

	radar_data.arrSnr = BasicDataSmooth_Snr(radar_data.arrSnr);


	radar_data.arrDbz = BasicDataSmooth(radar_data.arrDbz, radar_data.arrSnr, _DataMeanDiffVpt["Dbz"], _DataMeanDiffOffset["Dbz"]);

	//radar_data.arrDbt = BasicDataSmooth(radar_data.arrDbt, radar_data.arrSnr, _DataMeanDiffVpt["Dbz"], _DataMeanDiffOffset["Dbz"]);

	//radar_data.arrCc = BasicDataSmooth(radar_data.arrCc, radar_data.arrSnr, _DataMeanDiffVpt["Cc"], _DataMeanDiffOffset["Cc"]);

	//radar_data.arrZdr = BasicDataSmooth(radar_data.arrZdr, radar_data.arrSnr, _DataMeanDiffVpt["Zdr"], _DataMeanDiffOffset["Zdr"]);


	//radar_data.arrKdp = BasicDataSmooth(radar_data.arrKdp, radar_data.arrSnr, _DataMeanDiffVpt["Kdp"], _DataMeanDiffOffset["Kdp"]);

	radar_data.arrWid = BasicDataSmooth(radar_data.arrWid, radar_data.arrSnr, _DataMeanDiffVpt["Spw"], _DataMeanDiffOffset["Spw"]);

	radar_data.arrVel = ComplexSmoothImpl(radar_data.arrVel, radar_data.arrSnr, _DataMeanDiffVpt["Vel"], _DataMeanDiffOffset["Vel"], hvMax);


	return 0;
}

std::vector<std::vector<std::vector<float>>> RadarSmooth::ComplexSmoothImpl(
	const std::vector<std::vector<std::vector<float>>>& radar_data,
	const std::vector<std::vector<std::vector<float>>>& Snrdata,
	float MeanDiff, float DiffOffset, const vector<vector<vector <float>>>& Max)
{
	/*先进性复数转化*/
	vector<std::vector<std::vector<std::complex<double>>>> Tempcomplex = RadarComplex(radar_data, Max);
	/*再进性复数平滑*/
	std::vector<std::vector<std::vector<std::complex<double>>>>TempcomplexSmooth = complexDataSmooth(Tempcomplex, radar_data, Snrdata, MeanDiff, DiffOffset, Max);
	/*最后还原*/
	return ComplexRadar(TempcomplexSmooth, radar_data, Max);
}

std::vector<std::vector<std::vector<std::complex<double>>>> RadarSmooth::RadarComplex(const std::vector<std::vector<std::vector<float>>>& radar_data, const vector<vector<vector <float>>>& Max)
{
	std::vector<std::vector<std::vector<std::complex<double>>>> complexdata;
	int elnum = radar_data.size();
	int aznum = radar_data[0].size();
	int binnum = radar_data[0][0].size();

	complexdata.resize(elnum);
	for (int el = 0; el < elnum; el++)
	{
		complexdata[el].resize(aznum);
		for (int az = 0; az < aznum; az++)
		{
			complexdata[el][az].resize(binnum);
		}
	}
#pragma omp parallel for
	for (int el = 0; el < elnum; el++)
	{
		for (int az = 0; az < aznum; az++)
		{
			for (int bin = 0; bin < binnum; bin++)
			{
				if (radar_data[el][az][bin] != NanValue)
				{
					double nowvalue = radar_data[el][az][bin] * _pim / Max[el][az][bin];
					std::complex<double> nowC{ 0, nowvalue };
					std::complex<double> Tempans = exp(nowC);
					complexdata[el][az][bin] = Tempans;
				}
				else
				{
					complexdata[el][az][bin] = std::complex<double>{ 0, 0 };
				}
			}
		}
	}

	return complexdata;
}

std::vector<std::vector<std::vector<float>>> RadarSmooth::ComplexRadar(
	const std::vector<std::vector<std::vector<std::complex<double>>>>& complex_data,
	const std::vector<std::vector<std::vector<float>>>& radar_data, const vector<vector<vector <float>>>& Max)
{
	std::vector<std::vector<std::vector<float>>> outdata = radar_data;
	int elnum = radar_data.size();
	int aznum = radar_data[0].size();
	int binnum = radar_data[0][0].size();

#pragma omp parallel for
	for (int el = 0; el < elnum; el++)
	{
		for (int az = 0; az < aznum; az++)
		{
			for (int bin = 0; bin < binnum; bin++)
			{
				if (radar_data[el][az][bin] != NanValue)
				{
					double result = arg(complex_data[el][az][bin]);

					outdata[el][az][bin] = result * Max[el][az][bin] / _pim;
				}
			}
		}
	}
	return outdata;
}

std::vector<std::vector<std::vector<std::complex<double>>>> RadarSmooth::complexDataSmooth(
	const std::vector<std::vector<std::vector<std::complex<double>>>>& complex_data,
	const std::vector<std::vector<std::vector<float>>>& radar_data,
	const std::vector<std::vector<std::vector<float>>>& Snrdata, float MeanDiff, float DiffOffset, const vector<vector<vector <float>>>& Max)
{
	std::vector<std::vector<std::vector<std::complex<double>>>> outcomplexdata = complex_data;
	int elnum = radar_data.size();
	int aznum = radar_data[0].size();
	int binnum = radar_data[0][0].size();


#pragma omp parallel for
	for (int el = 0; el < elnum; el++)
	{
		for (int az = 0; az < aznum; az++)
		{
			int minaz = az - _az_winds < 0 ? 0 : az - _az_winds;
			int maxaz = az + _az_winds >= aznum ? aznum - 1 : az + _az_winds;
			for (int bin = 0; bin < binnum; bin++)
			{
				if (radar_data[el][az][bin] != NanValue)
				{
					/*确定边界范围*/
					int mini = bin - _bin_winds < 0 ? 0 : bin - _bin_winds;
					int maxi = bin + _bin_winds > binnum - 1 ? binnum - 1 : bin + _bin_winds;
					std::complex<double> sum;;
					int count = 0;

					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							if (radar_data[el][az_index][bin_index] != NanValue)
							{
								sum += complex_data[el][az_index][bin_index];
								count++;
							}
						}
					}
					if (count == 0)
						continue;
					/*求平均*/
					std::complex<double> Meandata = sum / double(count);
					//std::complex<double> TempDiff = complex_data[el][az][bin] - Meandata;

					/*将差值转换为雷达数据，进行与阈值比较*/
					float TempMean = arg(Meandata) * Max[el][az][bin] / _pim;
					float TempTempDiff = arg(complex_data[el][az][bin]) * Max[el][az][bin] / _pim;

					if (fabs(TempTempDiff - TempMean) > MeanDiff)
					{
						outcomplexdata[el][az][bin] = Meandata;
					}
				}
			}
		}
	}
	return outcomplexdata;
}


template <typename T>
std::vector<T> padVector(const std::vector<T>& vec, size_t leftPaddingSize, size_t rightPaddingSize, const T& paddingValue) 
{
	std::vector<T> paddedVec;


	// 添加左侧填充  
	if (leftPaddingSize > 0)	paddedVec.insert(paddedVec.end(), leftPaddingSize, paddingValue);

	// 添加原始向量的元素  
	paddedVec.insert(paddedVec.end(), vec.begin(), vec.end());

	// 添加右侧填充
	if (rightPaddingSize > 0)	paddedVec.insert(paddedVec.end(), rightPaddingSize, paddingValue);

	return paddedVec;
}

/*20250103修改版*/
std::vector<std::vector<std::vector<float>>> RadarSmooth::BasicDataSmooth(const std::vector<std::vector<std::vector<float>>>& radar_data,
	const std::vector<std::vector<std::vector<float>>>& Snrdata, float MeanDiff, float DiffOffset)
{
	int elnum = radar_data.size();
	int aznum = radar_data[0].size();
	int binnum = radar_data[0][0].size();
	std::vector<std::vector<std::vector<float>>> out_data = radar_data;
#pragma omp parallel for collapse(2) 
	for (int el = 0; el < elnum; el++)
	{
		for (int az = 0; az < aznum; az++)
		{
			float window_sum = 0.0f;
			int window_count = 0;
			vector<float> data_padded = padVector(radar_data[el][az], _bin_winds, _bin_winds, NanValue);
			// 计算窗口初始值  
			for (int bin = 0; bin < 2 * _bin_winds + 1; bin++) {
				if (data_padded[bin] != NanValue) {
					window_sum += data_padded[bin];
					window_count++;
				}
			}
			for (int bin = 0; bin < binnum; bin++)
			{
				if (data_padded[bin + _bin_winds] != NanValue)
				{
					if (window_count != 0)
					{
						float ave_snr = window_sum / window_count;
						if (fabs(data_padded[bin + _bin_winds] - ave_snr) > MeanDiff)
							out_data[el][az][bin] = ave_snr;
					}
				}
				if (bin == binnum - 1) continue;//最后一个点不用再更新窗口
					// 更新窗口  
				if (data_padded[bin + 2 * _bin_winds + 1] != NanValue) {
					window_sum += data_padded[bin + 2 * _bin_winds + 1];
					window_count++;
				}
				if (data_padded[bin] != NanValue)
				{
					window_sum -= data_padded[bin];
					window_count--;
				}
			}
		}
	}
	return out_data;
}
//
std::vector<std::vector<std::vector<float>>> RadarSmooth::BasicDataSmooth_Snr(const std::vector<std::vector<std::vector<float>>>& radar_data)
{
	int elnum = radar_data.size();
	int aznum = radar_data[0].size();
	int binnum = radar_data[0][0].size();
	std::vector<std::vector<std::vector<float>>> out_data = radar_data;
#pragma omp parallel for collapse(2) 
	for (int el = 0; el < elnum; el++)
	{
		for (int az = 0; az < aznum; az++)
		{
			float window_sum = 0.0f;
			int window_count = 0;
			vector<float> data_padded = padVector(radar_data[el][az], _bin_winds, _bin_winds, NanValue);
			// 计算窗口初始值  
			for (int bin = 0; bin < 2 * _bin_winds + 1; bin++) {
				if (data_padded[bin] != NanValue) {
					window_sum += data_padded[bin];
					window_count++;
				}
			}
			for (int bin = 0; bin < binnum - 2 * _bin_winds; bin++)
			{
				if (data_padded[bin + _bin_winds] != NanValue)
				{
					if (window_count != 0)
					{
						float ave_snr = window_sum / window_count;
						if (fabs(data_padded[bin + _bin_winds] - ave_snr) > 5)
							out_data[el][az][bin] = ave_snr;
					}
				}
				// 更新窗口  
				if (data_padded[bin + 2 * _bin_winds + 1] != NanValue) {
					window_sum += data_padded[bin + 2 * _bin_winds + 1];
					window_count++;
				}
				if (data_padded[bin] != NanValue)
				{
					window_sum -= data_padded[bin];
					window_count--;
				}
			}
		}
	}
	return out_data;
}