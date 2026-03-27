#include "NoiseRemove.h"
#include "../../../GlobalVariable/RadarSingleton.h"



NoiseRemove::NoiseRemove(json & noiseparameters)
{
	int flag = noiseparameters["QCSwitch"]["isNoiseRemove"];
	if (flag == 1)
	{
		_parameterVelDifRemove.medianRange = noiseparameters["isNoiseRemove"]["isNoiseRemove_01"]["medianRange"];
		_parameterVelDifRemove.medianThreshold = noiseparameters["isNoiseRemove"]["isNoiseRemove_01"]["medianThreshold"];
		_parameterVelDifRemove.medianRatio = noiseparameters["isNoiseRemove"]["isNoiseRemove_01"]["medianRatio"];
	}
	else if (flag == 2)
	{
		this->_noiseOffset = noiseparameters["isNoiseRemove"]["isNoiseRemove_02"]["NoiseOffset"];
	}
	else if (flag == 3)
	{
		_parameterSnrVelRemove.st1 = noiseparameters["isNoiseRemove"]["isNoiseRemove_03"]["st1"];
		_parameterSnrVelRemove.st2 = noiseparameters["isNoiseRemove"]["isNoiseRemove_03"]["st2"];
		_parameterSnrVelRemove.vt = noiseparameters["isNoiseRemove"]["isNoiseRemove_03"]["vt"];
		_parameterSnrVelRemove.azWinds = noiseparameters["isNoiseRemove"]["isNoiseRemove_03"]["azWinds"];
		_parameterSnrVelRemove.binWinds = noiseparameters["isNoiseRemove"]["isNoiseRemove_03"]["binWinds"];
	}
	else if (flag == 4)
	{
		this->_noiseOffset = noiseparameters["isNoiseRemove"]["isNoiseRemove_04"]["NoiseOffset"];
	}
}


NoiseRemove::NoiseRemove(json& noiseparameters,int Switch)
{
	int flag = noiseparameters["QCSwitch"]["isNoiseRemove"];
	if (Switch == 1)
	{
		_parameterVelDifRemove.medianRange = noiseparameters["isNoiseRemove"]["isNoiseRemove_01"]["medianRange"];
		_parameterVelDifRemove.medianThreshold = noiseparameters["isNoiseRemove"]["isNoiseRemove_01"]["medianThreshold"];
		_parameterVelDifRemove.medianRatio = noiseparameters["isNoiseRemove"]["isNoiseRemove_01"]["medianRatio"];
	}
	else if (Switch == 2)
	{
		this->_noiseOffset = noiseparameters["isNoiseRemove"]["isNoiseRemove_02"]["NoiseOffset"];
	}
	else if (Switch == 3)
	{
		_parameterSnrVelRemove.st1 = noiseparameters["isNoiseRemove"]["isNoiseRemove_03"]["st1"];
		_parameterSnrVelRemove.st2 = noiseparameters["isNoiseRemove"]["isNoiseRemove_03"]["st2"];
		_parameterSnrVelRemove.vt = noiseparameters["isNoiseRemove"]["isNoiseRemove_03"]["vt"];
		_parameterSnrVelRemove.azWinds = noiseparameters["isNoiseRemove"]["isNoiseRemove_03"]["azWinds"];
		_parameterSnrVelRemove.binWinds = noiseparameters["isNoiseRemove"]["isNoiseRemove_03"]["binWinds"];
	}
	else if (Switch == 4)
	{
		this->_noiseOffset = noiseparameters["isNoiseRemove"]["isNoiseRemove_04"]["NoiseOffset"];
	}
}



void NoiseRemove::Impl_VelDifferRemoveAll(SVariableData & radar_data)
{

	auto outVel = radar_data.arrVel;
#pragma omp parallel for
	for (int i = 0; i < radar_data.arrVel.size(); i++)
	{
		for (int j = 0; j < radar_data.arrVel[0].size(); j++)
		{
			for (int k = 0; k < radar_data.arrVel[0][0].size(); k++)
			{
				int oUP = k + _parameterVelDifRemove.medianRange > radar_data.arrVel[i][j].size() ? radar_data.arrVel[i][j].size() : k + _parameterVelDifRemove.medianRange;
				int oDW = k - _parameterVelDifRemove.medianRange < 0 ? 0 : k - _parameterVelDifRemove.medianRange;
				int count_big = 0;
				int count_vel = 0;
				for (int n = j - _parameterVelDifRemove.medianRange; n < j + _parameterVelDifRemove.medianRange; n++)
				{

					int nTemp = n;
					if (n >= radar_data.arrVel[i].size())
					{
						nTemp = n - radar_data.arrVel[i].size();
					}
					if (n < 0)
					{
						nTemp = n + radar_data.arrVel[i].size();
					}
					for (int o = oDW; o < oUP - 1; o++)
					{
						if (radar_data.arrVel[i][nTemp][o + 1] != NanValue && radar_data.arrVel[i][nTemp][o] != NanValue)
						{
							//std::cout << "median threshhold " << _parameterVelDifRemove.medianThreshold << std::endl;
							if (abs(radar_data.arrVel[i][nTemp][o + 1] - radar_data.arrVel[i][nTemp][o]) > _parameterVelDifRemove.medianThreshold)
							{
								count_big++;
							}
							count_vel++;
						}
					}
				}
				if (float(count_big * 1.0 / count_vel) > _parameterVelDifRemove.medianRatio)
				{
					radar_data.arrVel[i][j][k] = NanValue;
					radar_data.arrSnr[i][j][k] = NanValue; 
					radar_data.arrDbz[i][j][k] = NanValue; 
					radar_data.arrWid[i][j][k] = NanValue;
					radar_data.arrZdr[i][j][k] = NanValue; 
					radar_data.arrCc[i][j][k] = NanValue; 
					radar_data.arrDp[i][j][k] = NanValue; 
					radar_data.arrKdp[i][j][k] = NanValue; // TODO：无效值赋值取消连等
					radar_data.arrDbt[i][j][k] = NanValue;
					radar_data.arrVelV[i][j][k] = NanValue;
				}
			}
		}
	}
}


int NoiseRemove::Impl_SnrRemoveSingle(vector<vector<vector<float>>>& inArr)
{
#pragma omp parallel for 
	for (int i = 0; i < inArr.size(); i++)
	{
		for (int j = 0; j < inArr[i].size(); j++)
		{
			for (int k = 0; k < inArr[i][j].size(); k++)
			{
				int Tempindex = k < GlobalParam::inOutIndexList[i] ? 0 : 1;
				if (inArr[i][j][k] < GlobalParam::NoiseList[Tempindex][i])
				{
					inArr[i][j][k] = NanValue;
				}
			}
		}
	}
	return 0;
}

int NoiseRemove::Impl_SnrRemoveAll(SVariableData& radar_data)
{
#pragma omp parallel for 
	for (int i = 0; i < radar_data.arrDbz.size(); i++)
	{
		for (int j = 0; j < radar_data.arrDbz[i].size(); j++)
		{
			for (int k = 0; k < radar_data.arrDbz[i][j].size(); k++)
			{
				int Tempindex = k < GlobalParam::inOutIndexList[i] ? 0 : 1;
				if (radar_data.arrDbz[i][j][k] < GlobalParam::NoiseList[Tempindex][i] + this->_noiseOffset)
				{
					radar_data.arrVel[i][j][k] = NanValue;
					radar_data.arrSnr[i][j][k] = NanValue;
					radar_data.arrDbz[i][j][k] = NanValue;
					radar_data.arrWid[i][j][k] = NanValue;
					radar_data.arrZdr[i][j][k] = NanValue;
					radar_data.arrCc[i][j][k] = NanValue;
					radar_data.arrDp[i][j][k] = NanValue;
					radar_data.arrKdp[i][j][k] = NanValue;
					radar_data.arrDbt[i][j][k] = NanValue;
					radar_data.arrVelV[i][j][k] = NanValue;
				}
			}
		}
	}
	return 0;
}


std::vector<std::vector<std::vector<float>>> NoiseRemove::GetOptimalVelStd(std::vector<std::vector<std::vector<float>>>& inVel)
{
	/*获取雷达shape*/
	int elnum = inVel.size();
	int aznum = inVel[0].size();
	int binnum = inVel[0][0].size();
	vector<vector<vector<float>>> NegateVel = inVel;
	vector<vector<vector<float>>> VelStd(elnum, vector<vector<float>>(aznum, vector<float>(binnum, NanValue)));//权重三维数组

	/*对负值的速度进行 加 2*Vmax */ 
#pragma omp parallel for 
	for (int i = 0; i < elnum; i++)
	{
		for (int j = 0; j < aznum; j++)
		{
			for (int k = 0; k < binnum; k++)
			{
				if (NegateVel[i][j][k] < 0)
					NegateVel[i][j][k] = inVel[i][j][k] + 2.0 * GlobalParam::GlobalVMAX[i][j][k];
			}
		}
	}

	/*对两者速度求标准差*/
#pragma omp parallel for 
	for (int i = 0; i < elnum; i++)
	{
		for (int j = 0; j < aznum; j++)
		{
			int minaz = j - _parameterSnrVelRemove.azWinds < 0 ? 0 : j - _parameterSnrVelRemove.azWinds;
			int maxaz = j + _parameterSnrVelRemove.azWinds > aznum - 1 ? aznum - 1 : j + _parameterSnrVelRemove.azWinds;
			for (int k = 0; k < binnum; k++)
			{
				if (inVel[i][j][k] != NanValue)
				{
					/*确定边界范围*/
					int mini = k - _parameterSnrVelRemove.binWinds < 0 ? 0 : k - _parameterSnrVelRemove.binWinds;
					int maxi = k + _parameterSnrVelRemove.binWinds > binnum - 1 ? binnum - 1 : k + _parameterSnrVelRemove.binWinds;

					int countvalue = 0;
					float VelExEx = 0, velExx = 0;
					float NegateVelExEx = 0, NegateVelExx = 0;

					for (size_t az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (size_t bin_index = mini; bin_index <= maxi; bin_index++)
						{
							// 认为所有量的有效点数一致
							if (inVel[i][az_index][bin_index] != NanValue)
							{
								countvalue++;
								VelExEx += inVel[i][az_index][bin_index];
								velExx += inVel[i][az_index][bin_index] * inVel[i][az_index][bin_index];

								NegateVelExEx += NegateVel[i][az_index][bin_index];
								NegateVelExx += NegateVel[i][az_index][bin_index] * NegateVel[i][az_index][bin_index];
							}
						}
					}
					if (countvalue <= 0)
						continue;
					float Velstd = sqrt(velExx / countvalue * 1.0 - pow(VelExEx / countvalue * 1.0, 2));
					float NegateVelstd = sqrt(NegateVelExx / countvalue * 1.0 - pow(NegateVelExEx / countvalue * 1.0, 2));
					if (std::isnan(Velstd)) Velstd = 0;
					if (std::isnan(NegateVelstd)) NegateVelstd = 0;


					VelStd[i][j][k] = Velstd >= NegateVelstd ? NegateVelstd : Velstd;
				}
			}
		}
	}
	return VelStd;
}


void NoiseRemove::Impl_SnrVelStd_Remove(vector<vector<vector<float>>>& inVelnoGrob,
	vector<vector<vector<float>>>& inDbznoGrob,
	SVariableData& radar_data)
{
	/*获取雷达shape*/
	int elnum = inVelnoGrob.size();
	int aznum = inVelnoGrob[0].size();
	int binnum = inVelnoGrob[0][0].size();

	/* 获取velStd*/
	std::vector<std::vector<std::vector<float>>> velStd = GetOptimalVelStd(inVelnoGrob);

#pragma omp parallel for 
	for (int i = 0; i < elnum; i++)
	{
		/*计算每一层噪声上限*/
		int noise = GlobalParam::NoiseList[1][i];
		int st1 = _parameterSnrVelRemove.st1;
		int noise_upper_limit = noise + _parameterSnrVelRemove.st2;
		for (int j = 0; j < aznum; j++)
		{
			for (int k = 0; k < binnum; k++)
			{
				if (((radar_data.arrDbz[i][j][k] - noise) < st1 || ((radar_data.arrDbz[i][j][k] - noise) >= st1 and radar_data.arrDbz[i][j][k] < noise_upper_limit and velStd[i][j][k] >= _parameterSnrVelRemove.vt and velStd[i][j][k] != NanValue)))
				{
					radar_data.arrVel[i][j][k] = NanValue;
					radar_data.arrSnr[i][j][k] = NanValue;
					radar_data.arrDbz[i][j][k] = NanValue;
					radar_data.arrWid[i][j][k] = NanValue;
					radar_data.arrZdr[i][j][k] = NanValue;
					radar_data.arrCc[i][j][k] = NanValue;
					radar_data.arrDp[i][j][k] = NanValue;
					radar_data.arrKdp[i][j][k] = NanValue;
					radar_data.arrDbt[i][j][k] = NanValue;
					radar_data.arrVelV[i][j][k] = NanValue;
				}
			}
		}
	}
}

void NoiseRemove::Impl_RatioThrRemoveAll(SVariableData& radar_data)
{
	auto az_window_size = 1;
	auto bin_window_size = 5;
	auto rate_data_th = 0.65;
	vector<vector<vector<float>>> dbz_copy = radar_data.arrDbz;
//#pragma omp parallel for 
	_elnum = dbz_copy.size();
	_aznum = dbz_copy[0].size();
	_binnum = dbz_copy[0][0].size();
	for (int el = 0; el < _elnum; el++)
	{
		int minel = std::max(0, el);
		int maxel = std::min(_elnum , el);
		for (int az = 0; az < _aznum; az++)
		{
			int minaz = std::max(0, az - az_window_size);
			int maxaz = std::min(_aznum , az + az_window_size+1);

			for (int bin = 0; bin < _binnum; bin++)
			{

				if (dbz_copy[el][az][bin] == NanValue)
				{
					continue;
				}
				int minbin = std::max(0, bin - bin_window_size);
				int maxbin = std::min(_binnum - 1, bin + bin_window_size+1);
				float data_length = (maxaz - minaz) * (maxbin - minbin);
				int count = 0;
				for (int i = minaz; i < maxaz; i++)
				{
					for (int j = minbin; j < maxbin; j++)
					{
						if (dbz_copy[el][i][j] != NanValue)
						{
							count++;
						}
					}
				}
				float tmp_ratio = count / data_length;
				if (tmp_ratio < rate_data_th)
				{
					radar_data.arrVel[el][az][bin] = NanValue;
					radar_data.arrSnr[el][az][bin] = NanValue;
					radar_data.arrDbz[el][az][bin] = NanValue;
					radar_data.arrWid[el][az][bin] = NanValue;
					radar_data.arrZdr[el][az][bin] = NanValue;
					radar_data.arrCc[el][az][bin] = NanValue;
					radar_data.arrDp[el][az][bin] = NanValue;
					radar_data.arrKdp[el][az][bin] = NanValue;
					radar_data.arrDbt[el][az][bin] = NanValue;
					radar_data.arrVelV[el][az][bin] = NanValue;
				}
			}
		}
	}
}
