#include "DoublePRTVelDealiasing.h"

DoublePRTVel::DoublePRTVel(const json& VelPara, int elnum, int aznum, int binnum, const vector<int>& PRTFlag, const vector< float> PRTW1, const vector< float>  PRTW2)
{
	_PRTW1 = PRTW1;
	_PRTW2 = PRTW2;
	_elnum = elnum; _aznum = aznum; _binnum = binnum;
	_PRTFlag = PRTFlag;

	auto it = VelPara.find("ReErrorBinThreshold");
	if (it != VelPara.end()) { this->_ReErrorBinThreshold = VelPara["ReErrorBinThreshold"]; }

	it = VelPara.find("ReErrorAziThreshold");
	if (it != VelPara.end()) { this->_ReErrorAziThreshold = VelPara["ReErrorAziThreshold"]; }

	it = VelPara.find("DPRFVelThreshold");
	if (it != VelPara.end()) { this->_DPRFVelThreshold = VelPara["DPRFVelThreshold"]; }

	it = VelPara.find("DPRFVelVn");
	if (it != VelPara.end()) { this->_DPRFVelVn = VelPara["DPRFVelVn"]; }

	it = VelPara.find("DPRFVelRangeThreshold");
	if (it != VelPara.end()) { this->_DPRFVelRangeThreshold = VelPara["DPRFVelRangeThreshold"]; }

	it = VelPara.find("DPRFVelSmoothThreshold");
	if (it != VelPara.end()) { this->_DPRFVelSmoothThreshold = VelPara["DPRFVelSmoothThreshold"]; }
}

vector<vector<vector<float>>> DoublePRTVel::ImplDoublePRTVelFunc(const vector<vector<vector<float>>>& Veldata, const vector<vector<vector<float>>>& VelMax)
{
	InitVelDealMessage(Veldata, VelMax);
	RemoveErrorDataRange(VelMax, _ReErrorBinThreshold);
	RemoveErrorDataAzi(VelMax, _ReErrorAziThreshold);
	vector<vector<vector<float>>> RemoveVelData = ComplexDataToRadarData(Veldata, VelMax);
	vector<vector<vector<float>>> DealVelData = DPRFVelDealiasMethod(RemoveVelData, VelMax, _DPRFVelVn, _DPRFVelThreshold);
	vector<vector<vector<float>>> DealVelRangeData = DPRFVelDealiasRange(DealVelData, VelMax, _DPRFVelVn, _DPRFVelRangeThreshold);
	vector<vector<vector<float>>> SmoothVel = RemoveErrorData2D(DealVelRangeData, _DPRFVelSmoothThreshold);
	return SmoothVel;
}

int DoublePRTVel::InitVelDealMessage(const vector<vector<vector<float>>>& Veldata, const vector<vector<vector<float>>>& VelMax)
{
	_VmaxDealFlag = vector<vector<vector<int>>>(_elnum, vector<std::vector<int>>(_aznum, vector<int>(_binnum, -3)));
	_Valid = vector<vector<vector<int>>>(_elnum, vector<std::vector<int>>(_aznum, vector<int>(_binnum, 0)));
	_VelComplex = vector<vector<vector<complex<float>>>>(_elnum, vector<std::vector<complex<float>>>(_aznum, vector<complex<float>>(_binnum, complex<float>{ 0, 0 })));
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (Veldata[el][az][bin] != NanValue)
				{
					_VmaxDealFlag[el][az][bin] = 0;
					_Valid[el][az][bin] = 1;
					float nowvalue = Veldata[el][az][bin] * PI / VelMax[el][az][bin];
					std::complex<float> nowC{ 0, nowvalue };
					std::complex<float> Tempans = exp(nowC);
					_VelComplex[el][az][bin] = Tempans;
				}
			}
		}
	}
	return 0;
}

int DoublePRTVel::RemoveErrorDataRange(const vector<vector<vector<float>>>& VelMax, float vel_threthold)
{
	int win_range = Remove_Error_Data_Range::win_range;
	float count_threshold = Remove_Error_Data_Range::count_threshold;

#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (_Valid[el][az][bin] == 1) // 证明有效
				{
					/*确定边界范围*/
					int mini = bin - win_range < 0 ? 0 : bin - win_range;
					int maxi = bin + win_range > _binnum - 1 ? _binnum - 1 : bin + win_range;
					std::complex<float> sum;
					int count = 0;
					for (int bin_index = mini; bin_index <= maxi; bin_index++)
					{
						if (_Valid[el][az][bin_index] == 1)
						{
							sum += _VelComplex[el][az][bin_index];
							count++;
						}
					}
					if (count <= count_threshold or count == 0)
						continue;
					// 参考速度复数域
					std::complex<float> ref_vel_comp = sum / float(count);
					// 参考速度实数域
					float ref_vel_real = arg(ref_vel_comp) / PI * VelMax[el][az][bin];
					// 参考速度复数域相位
					float ref_vel_angle = arg(ref_vel_comp) / PI;
					// 待处理速度复数域相位
					float process_vel_angle = arg(_VelComplex[el][az][bin]) / PI;
					// 阈值速度复数域相位
					std::complex<float> nowC{ 0,  vel_threthold * PI / VelMax[el][az][bin] };
					std::complex<float> Tempans = exp(nowC);
					float vel_threthold_angle = arg(Tempans) / PI;


					if (fabs(process_vel_angle - ref_vel_angle) < 1)
					{
						if (fabs(process_vel_angle - ref_vel_angle) > fabs(vel_threthold_angle))
						{
							std::complex<float> RealVel{ 0,  ref_vel_real * PI / VelMax[el][az][bin] };
							std::complex<float> RealVelans = exp(RealVel);
							_VelComplex[el][az][bin] = RealVelans;
							_VmaxDealFlag[el][az][bin] = 1;
						}
					}
					else
					{
						if (2.0 - fabs(process_vel_angle - ref_vel_angle) > fabs(vel_threthold_angle))
						{
							std::complex<float> RealVel{ 0,  ref_vel_real * PI / VelMax[el][az][bin] };
							std::complex<float> RealVelans = exp(RealVel);
							_VelComplex[el][az][bin] = RealVelans;
							_VmaxDealFlag[el][az][bin] = 1;
						}
					}
				}
			}
		}
	}
	return 0;
}

vector<vector<int>> DoublePRTVel::GetEqualPRTAzindex()
{
	int azwinds = Remove_Error_Data_Azi::win_azi;
	vector<vector<int>> Azindex;
	Azindex.resize(_aznum);
	for (int azindex = 0; azindex < _aznum; azindex++)
	{
		int CurrenttPRTFlag = _PRTFlag[azindex];
		vector<int > tempAzindex;
		int count = 0;
		for (int left = 1; left <= 5; left++)
		{
			int leftaz = azindex - left < 0 ? azindex - left + _aznum : azindex - left;
			if (_PRTFlag[leftaz] == CurrenttPRTFlag)
			{
				count++;
				tempAzindex.push_back(leftaz);
				if (count == azwinds) break;
			}
		}
		tempAzindex.push_back(azindex);
		count = 0;
		for (int right = 1; right <= 5; right++)
		{
			int rightaz = azindex + right >= _aznum ? (azindex + right) % _aznum : azindex + right;
			if (_PRTFlag[rightaz] == CurrenttPRTFlag)
			{
				count++;
				tempAzindex.push_back(rightaz);
				if (count == azwinds)
					break;
			}
		}
		Azindex[azindex] = tempAzindex;
	}
	return Azindex;
}

int DoublePRTVel::RemoveErrorDataAzi(const vector<vector<vector<float>>>& VelMax, float vel_threthold)
{
	// 先获取当前方位对应的相同重频的下标
	vector<vector<int>> Azindex = GetEqualPRTAzindex();
	// 获取对应的参数信息
	float count_threshold = Remove_Error_Data_Azi::count_threshold;
	int win_range = Remove_Error_Data_Azi::win_range;

#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (_Valid[el][az][bin] == 1) // 证明有效值
				{
					/*确定边界范围*/
					int mini = bin - win_range < 0 ? 0 : bin - win_range;
					int maxi = bin + win_range > _binnum - 1 ? _binnum - 1 : bin + win_range;
					std::complex<float> sum;
					int count = 0;
					for (int az_index = 0; az_index < Azindex[az].size(); az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							if (bin_index == bin and Azindex[az][az_index] == az)
								continue;
							if (_Valid[el][Azindex[az][az_index]][bin_index] == 1)
							{
								sum += _VelComplex[el][Azindex[az][az_index]][bin_index];
								count++;
							}
						}
					}

					if (count <= count_threshold or count == 0)
						continue;
					// 参考速度复数域
					std::complex<float> ref_vel_comp = sum / float(count);
					// 参考速度实数域
					float ref_vel_real = arg(ref_vel_comp) / PI * VelMax[el][az][bin];
					// 参考速度复数域相位
					float ref_vel_angle = arg(ref_vel_comp) / PI;
					// 待处理速度复数域相位
					float process_vel_angle = arg(_VelComplex[el][az][bin]) / PI;
					// 阈值速度复数域相位
					std::complex<float> nowC{ 0,  vel_threthold * PI / VelMax[el][az][bin] };
					std::complex<float> Tempans = exp(nowC);
					float vel_threthold_angle = arg(Tempans) / PI;

					if (fabs(process_vel_angle - ref_vel_angle) < 1)
					{
						if (fabs(process_vel_angle - ref_vel_angle) > fabs(vel_threthold_angle))
						{
							std::complex<float> RealVel{ 0,  ref_vel_real * PI / VelMax[el][az][bin] };
							std::complex<float> RealVelans = exp(RealVel);
							_VelComplex[el][az][bin] = RealVelans;
							_VmaxDealFlag[el][az][bin] = 1;
						}
					}
					else
					{
						if (2.0 - fabs(process_vel_angle - ref_vel_angle) > fabs(vel_threthold_angle))
						{
							std::complex<float> RealVel{ 0,  ref_vel_real * PI / VelMax[el][az][bin] };
							std::complex<float> RealVelans = exp(RealVel);
							_VelComplex[el][az][bin] = RealVelans;
							_VmaxDealFlag[el][az][bin] = 1;
						}
					}


					/*if (fabs(process_vel_angle - ref_vel_angle) > fabs(vel_threthold_angle))
					{
						std::complex<double> RealVel{ 0,  ref_vel_real * PI / VelMax[el][az][bin] };
						std::complex<double> RealVelans = exp(RealVel);
						_VelComplex[el][az][bin] = RealVelans;
						_VmaxValidFlag[el][az][bin] = 1;
					}*/
				}
			}
		}
	}
	return 0;
}

vector<vector<vector<float>>> DoublePRTVel::ComplexDataToRadarData(const vector<vector<vector<float>>>& Veldata, const vector<vector<vector<float>>>& VelMax)
{
	std::vector<std::vector<std::vector<float>>> outdata = Veldata;
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (Veldata[el][az][bin] != NanValue)
				{
					double result = arg(_VelComplex[el][az][bin]);
					outdata[el][az][bin] = result * VelMax[el][az][bin] / PI;
				}
			}
		}
	}
	return outdata;
}

float DoublePRTVel::v_max(float DiffPRT)
{
	return 3.0 / 4.0 / DiffPRT * 10000.0 / 0.94;
}

bool DoublePRTVel::JudgeGoodVel(const vector<vector<float>>& Veldata, const vector<vector<float>>& VelMax, int azindex, int binindex, float before_after_beam_threshold)
{
	int leftaz = azindex - 1 < 0 ? azindex - 1 + _aznum : azindex - 1;
	int rightaz = azindex + 1 >= _aznum ? (azindex + 1) % _aznum : azindex + 1;

	if (Veldata[azindex][binindex] != NanValue and Veldata[leftaz][binindex] != NanValue and Veldata[rightaz][binindex] != NanValue)
	{
		float Veldiffleft = fabs(Veldata[azindex][binindex] - Veldata[leftaz][binindex]);
		float VelMaxdiffleft = fabs(VelMax[azindex][binindex] - VelMax[leftaz][binindex]);

		float Veldiffright = fabs(Veldata[azindex][binindex] - Veldata[rightaz][binindex]);
		float VelMaxdiffright = fabs(VelMax[azindex][binindex] - VelMax[rightaz][binindex]);

		float Veldiffrightleft = fabs(Veldata[leftaz][binindex] - Veldata[rightaz][binindex]);

		if (Veldiffleft < VelMaxdiffleft and Veldiffright < VelMaxdiffright and Veldiffrightleft < before_after_beam_threshold)
		{
			return true;
		}
		else
		{
			return false;
		}
	}
	else
	{

		return false;
	}
}

vector<vector<vector<vector<float>>>> DoublePRTVel::CountAllRealVel(const vector<vector<vector<float>>>& Veldata, const vector<vector<vector<float>>>& VelMax, int Vn)
{
	int N = Vn;
	vector<vector<vector<vector<float>>>> AllRealVel = vector<vector<vector<vector<float>>>>(_elnum, vector<vector<vector<float>>>(_aznum, vector<std::vector<float>>(_binnum, vector<float>(2 * N + 1, NanValue))));
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (Veldata[el][az][bin] != NanValue)
				{
					for (int n = -N; n <= N; n++)
					{
						AllRealVel[el][az][bin][n + N] = Veldata[el][az][bin] - 2.0 * n * VelMax[el][az][bin];
					}
				}
			}
		}
	}
	return AllRealVel;
}

vector<vector<vector<float>>> DoublePRTVel::DPRFVelDealiasMethod(const vector<vector<vector<float>>>& Veldata, const vector<vector<vector<float>>>& VelMax, int Vn, float before_after_beam_threshold)
{
	int win_range = DPRF_Vel_Dealias_Method::win_range;
	vector<vector<vector<vector<float>>>> AllRealVel = CountAllRealVel(Veldata, VelMax, Vn);
	vector<vector<vector<float>>> FinalVel = vector<vector<vector<float>>>(_elnum, vector<vector<float>>(_aznum, vector<float>(_binnum, NanValue)));
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		float vel_max_common = v_max(fabs(_PRTW1[el] - _PRTW2[el]));
		for (int az = 0; az < _aznum; az++)
		{
			// 获取左右两边的方位下标
			int leftaz = az - 1 < 0 ? az - 1 + _aznum : az - 1;
			int rightaz = az + 1 >= _aznum ? (az + 1) % _aznum : az + 1;
			// 如果出现两者相等的时候则不进行处理
			if (_PRTFlag[leftaz] == _PRTFlag[az] or _PRTFlag[az] == _PRTFlag[rightaz])
				continue;
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (Veldata[el][az][bin] != NanValue and _VmaxDealFlag[el][az][bin] != 2)
				{
					if (JudgeGoodVel(Veldata[el], VelMax[el], az, bin, before_after_beam_threshold))
					{
						FinalVel[el][az][bin] = Veldata[el][az][bin];
						_VmaxDealFlag[el][az][bin] = 2;
						continue;
					}

					vector<float >CurrentRealVel, LeftRealVel, RightRealVel;


					if (Veldata[el][leftaz][bin] != NanValue)
					{
						LeftRealVel = vector<float>(AllRealVel[el][leftaz][bin].begin(), AllRealVel[el][leftaz][bin].end());
					}

					if (Veldata[el][rightaz][bin] != NanValue)
					{
						RightRealVel = vector<float>(AllRealVel[el][rightaz][bin].begin(), AllRealVel[el][rightaz][bin].end());
					}

					if (LeftRealVel.size() == 0 and RightRealVel.size() == 0) // 左右两边均无效
					{
						FinalVel[el][az][bin] = Veldata[el][az][bin];
						_VmaxDealFlag[el][az][bin] = 0;
						continue;
					}

					if (Veldata[el][az][bin] != NanValue)
					{
						CurrentRealVel = vector<float>(AllRealVel[el][az][bin].begin(), AllRealVel[el][az][bin].end());
					}

					if (LeftRealVel.size() != 0 and RightRealVel.size() == 0) // 左边有效
					{
						float diff = 9999;
						float min_pos_before = -9999;
						float min_pos_middle = -9999;
						for (int leftindex = 0; leftindex < LeftRealVel.size(); leftindex++)
						{
							for (int Currentindex = 0; Currentindex < CurrentRealVel.size(); Currentindex++)
							{
								if (fabs(LeftRealVel[leftindex]) < vel_max_common and fabs(CurrentRealVel[Currentindex]) < vel_max_common)
								{
									float diff_result = fabs(LeftRealVel[leftindex] - CurrentRealVel[Currentindex]);
									if (diff > diff_result and diff_result < fabs(VelMax[el][leftaz][bin] - VelMax[el][az][bin]))
									{
										diff = diff_result;
										min_pos_before = LeftRealVel[leftindex];
										min_pos_middle = CurrentRealVel[Currentindex];
									}
								}
							}
						}
						if (min_pos_before != -9999 and min_pos_middle != -9999)
						{
							if (_VmaxDealFlag[el][az][bin] != 2)
							{
								FinalVel[el][az][bin] = min_pos_middle;
								_VmaxDealFlag[el][az][bin] = 2;
							}
							if (_VmaxDealFlag[el][leftaz][bin] != 2)
							{
								FinalVel[el][leftaz][bin] = min_pos_before;
								_VmaxDealFlag[el][leftaz][bin] = 2;
							}
						}
						else
						{
							FinalVel[el][az][bin] = Veldata[el][az][bin];
						}
					}
					if (LeftRealVel.size() == 0 and RightRealVel.size() != 0) // 右边有效
					{
						float diff = 9999;
						float min_pos_after = -9999;
						float min_pos_middle = -9999;
						for (int rightindex = 0; rightindex < RightRealVel.size(); rightindex++)
						{
							for (int Currentindex = 0; Currentindex < CurrentRealVel.size(); Currentindex++)
							{
								if (fabs(RightRealVel[rightindex]) < vel_max_common and fabs(CurrentRealVel[Currentindex]) < vel_max_common)
								{
									float diff_result = fabs(RightRealVel[rightindex] - CurrentRealVel[Currentindex]);
									if (diff > diff_result and diff_result < fabs(VelMax[el][rightaz][bin] - VelMax[el][az][bin]))
									{
										diff = diff_result;
										min_pos_after = RightRealVel[rightindex];
										min_pos_middle = CurrentRealVel[Currentindex];
									}
								}
							}
						}
						if (min_pos_after != -9999 and min_pos_middle != -9999)
						{
							if (_VmaxDealFlag[el][az][bin] != 2)
							{
								FinalVel[el][az][bin] = min_pos_middle;
								_VmaxDealFlag[el][az][bin] = 2;
							}
							if (_VmaxDealFlag[el][rightaz][bin] != 2)
							{
								FinalVel[el][rightaz][bin] = min_pos_after;
								_VmaxDealFlag[el][rightaz][bin] = 2;
							}
						}
						else
						{
							FinalVel[el][az][bin] = Veldata[el][az][bin];
						}
					}
					if (LeftRealVel.size() != 0 and RightRealVel.size() != 0) // 左右两边均有效
					{
						float diff = 9999;
						float min_pos_before = -9999;
						float min_pos_after = -9999;
						float min_pos_middle = -9999;
						for (int leftindex = 0; leftindex < LeftRealVel.size(); leftindex++)
						{
							for (int Currentindex = 0; Currentindex < CurrentRealVel.size(); Currentindex++)
							{
								for (int rightindex = 0; rightindex < RightRealVel.size(); rightindex++)
								{

									if (fabs(LeftRealVel[leftindex]) < vel_max_common and fabs(RightRealVel[rightindex]) < vel_max_common and fabs(CurrentRealVel[Currentindex]) < vel_max_common)
									{
										float diff_before_after = fabs(LeftRealVel[leftindex] - RightRealVel[rightindex]);

										if (diff_before_after < before_after_beam_threshold)
										{
											float diff_result = fabs((LeftRealVel[leftindex] + RightRealVel[rightindex]) / 2.0 - CurrentRealVel[Currentindex]);
											if (diff > diff_result and diff_result < fabs(VelMax[el][leftaz][bin] - VelMax[el][az][bin]))
											{
												diff = diff_result;
												min_pos_before = LeftRealVel[leftindex];
												min_pos_middle = CurrentRealVel[Currentindex];
												min_pos_after = RightRealVel[rightindex];

											}
										}
									}
								}
							}
						}
						if (min_pos_before != -9999 and min_pos_middle != -9999 and min_pos_after != -9999)
						{
							if (_VmaxDealFlag[el][az][bin] != 2)
							{
								FinalVel[el][az][bin] = min_pos_middle;
								_VmaxDealFlag[el][az][bin] = 2;
							}


							if (_VmaxDealFlag[el][leftaz][bin] != 2)
							{
								FinalVel[el][leftaz][bin] = min_pos_before;
								_VmaxDealFlag[el][leftaz][bin] = 2;
							}

							if (_VmaxDealFlag[el][rightaz][bin] != 2)
							{
								FinalVel[el][rightaz][bin] = min_pos_after;
								_VmaxDealFlag[el][rightaz][bin] = 2;
							}
						}
						else
						{
							FinalVel[el][az][bin] = Veldata[el][az][bin];
						}
					}
				}
			}
		}
	}
	return FinalVel;
}


float DoublePRTVel::UnFolding(float ref_vel, float current_vel, float vnyqVmax, int Vn)
{
	std::vector<float> voff(2 * Vn + 1);
	for (int n = -Vn; n <= Vn; n++)
	{
		voff[n + Vn] = current_vel - 2.0 * n * vnyqVmax;
	}

	auto pos = std::min_element(voff.begin(), voff.end(), [ref_vel](float a, float b) {
		return std::fabs(a - ref_vel) < std::fabs(b - ref_vel);
		});
	return *pos;
}

vector<vector<vector<float>>> DoublePRTVel::DPRFVelDealiasRange(const vector<vector<vector<float>>>& Veldata, const vector<vector<vector<float>>>& VelMax, int Vn, float vel_threshold)
{
	int count_threshold = DPRF_Vel_Dealias_Range::count_threshold;
	int win_azi = DPRF_Vel_Dealias_Range::win_azi;
	int	win_range = DPRF_Vel_Dealias_Range::win_range;
	int N = Vn;

	vector<vector<vector<float>>> FinalVel = Veldata;

#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		for (int az = 0; az < _aznum; az++)
		{
			int minaz = az - win_azi < 0 ? 0 : az - win_azi;
			int maxaz = az + win_azi >= _aznum ? _aznum - 1 : az + win_azi;
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (_VmaxDealFlag[el][az][bin] == 0)
				{
					/*确定边界范围*/
					int mini = bin - win_range < 0 ? 0 : bin - win_range;
					int maxi = bin + win_range > _binnum - 1 ? _binnum - 1 : bin + win_range;

					vector<float> MedianVel;

					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							if (_VmaxDealFlag[el][az_index][bin_index] == 1 or _VmaxDealFlag[el][az_index][bin_index] == 2)
							{
								MedianVel.push_back(FinalVel[el][az_index][bin_index]);
							}
						}
					}
					if (MedianVel.size() <= count_threshold or MedianVel.size() == 0)
						continue;
					int Msize = MedianVel.size();
					sort(MedianVel.begin(), MedianVel.end());


					float ref_vel = 0;

					if (Msize == 1)
					{
						ref_vel = MedianVel[0];
					}
					else
					{
						ref_vel = Msize % 2 == 0 ? (MedianVel[Msize / 2 - 1] + MedianVel[Msize / 2]) / 2.0f : MedianVel[Msize / 2];
					}
					if (fabs(ref_vel - FinalVel[el][az][bin]) < vel_threshold)
					{
						FinalVel[el][az][bin] = FinalVel[el][az][bin];
						_VmaxDealFlag[el][az][bin] = 2;
					}
					else
					{
						float unfold_vel = UnFolding(ref_vel, FinalVel[el][az][bin], VelMax[el][az][bin], N);
						if (fabs(ref_vel - unfold_vel) < vel_threshold)
						{
							FinalVel[el][az][bin] = unfold_vel;
							_VmaxDealFlag[el][az][bin] = 2;
						}
						else
						{
							FinalVel[el][az][bin] = FinalVel[el][az][bin];
							_VmaxDealFlag[el][az][bin] = 3;
						}
					}
				}
			}
		}
	}
	return FinalVel;
}

vector<vector<vector<float>>> DoublePRTVel::RemoveErrorData2D(const vector<vector<vector<float>>>& Veldata, float vel_threshold)
{
	int count_threshold = Remove_Error_Data_2D::count_threshold;
	int win_azi = Remove_Error_Data_2D::win_azi;
	int	win_range = Remove_Error_Data_2D::win_range;

	vector<vector<vector<float>>> FinalVel = Veldata;

#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		for (int az = 0; az < _aznum; az++)
		{
			int minaz = az - win_azi < 0 ? 0 : az - win_azi;
			int maxaz = az + win_azi >= _aznum ? _aznum - 1 : az + win_azi;
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (_VmaxDealFlag[el][az][bin] != -3)
				{
					/*确定边界范围*/
					int mini = bin - win_range < 0 ? 0 : bin - win_range;
					int maxi = bin + win_range > _binnum - 1 ? _binnum - 1 : bin + win_range;

					vector<float> MedianVel;

					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							if (_VmaxDealFlag[el][az_index][bin_index] != -3)
							{
								MedianVel.emplace_back(FinalVel[el][az_index][bin_index]);
							}
						}
					}
					if (MedianVel.size() < count_threshold or MedianVel.size() == 0)
						continue;
					int Msize = MedianVel.size();
					sort(MedianVel.begin(), MedianVel.end());

					float ref_vel = 0;

					if (Msize == 1)
					{
						ref_vel = MedianVel[0];
					}
					else
					{
						ref_vel = Msize % 2 == 0 ? (MedianVel[Msize / 2 - 1] + MedianVel[Msize / 2]) / 2.0f : MedianVel[Msize / 2];
					}


					if (fabs(ref_vel - FinalVel[el][az][bin]) < vel_threshold)
					{
						FinalVel[el][az][bin] = FinalVel[el][az][bin];
						_VmaxDealFlag[el][az][bin] = 4;
					}
					else
					{
						FinalVel[el][az][bin] = ref_vel;
						_VmaxDealFlag[el][az][bin] = -1;
					}
				}
			}
		}
	}

	return FinalVel;
}
