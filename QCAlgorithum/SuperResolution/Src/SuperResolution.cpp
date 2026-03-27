#include "SuperResolution.h"
#include "../Config/SuperResolutionConfig.h"
#include "../../../GlobalVariable/RadarSingleton.h"

/// <summary>
/// 符号检查
/// </summary>
/// <param name="a">第一个值</param>
/// <param name="b">第二个值Dbz</param>
/// <returns> 如果同号，返回true，如果不同号，返回false </returns>
bool SuperResolution::SignCheck(float a, float b)
{
	int indicator_one;
	if (a > 0)
	{
		indicator_one = 1;
	}
	else if (a == 0)
	{
		indicator_one = 0;
	}
	else
	{
		indicator_one = -1;
	}

	int indicator_two;
	if (b > 0)
	{
		indicator_two = 1;
	}
	else if (b == 0)
	{
		indicator_two = 0;
	}
	else
	{
		indicator_two = -1;
	}

	if (indicator_one == indicator_two)
		return true;
	else
		return false;
}

/// <summary>
/// 超分辨构造函数
/// </summary>
/// <param name="QcJson">Json对象</param>
/// <param name="inDbz">未做超分辨的Dbz</param>
SuperResolution::SuperResolution(const json& QcJson, const std::vector<std::vector<std::vector<float>>>& inDbz)
{
	_minAngleDiff = QcJson["minAngleDiff"];
	_type = QcJson["type"];
	_originalDbz = inDbz;
}

/// <summary>
/// 均值超分辨(CC, WID)
/// </summary>
void SuperResolution::DataSuperResolution_Cc_Mean(SVariableData& radar_data)
{
	std::vector<std::vector<std::vector<float>>> output_data_CC;
	std::vector<std::vector<std::vector<float>>> output_data_Wid;

	auto& inCC = radar_data.arrCc;
	auto& inWid = radar_data.arrWid;
	const auto& old_az_list = RadarData::get_cite_el_azList();

	for (int el = 0; el < _elnum; ++el)
	{
		std::vector<std::vector<float>> output_data_az_cc;
		std::vector<std::vector<float>> output_data_az_wid;
		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> output_data_az_cc1(_binnum, NanValue);
			std::vector<float> output_data_az_cc2(_binnum, NanValue);

			std::vector<float> output_data_az_wid1(_binnum, NanValue);
			std::vector<float> output_data_az_wid2(_binnum, NanValue);

			int next_index = (az + 1) % _aznum;
			float diffaz = std::fabs(old_az_list[el][next_index] - old_az_list[el][az]);
			if (diffaz > _minAngleDiff and diffaz < max_angle_diff)
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_cc1[bin] = inCC[el][az][bin];
					output_data_az_wid1[bin] = inWid[el][az][bin];
				}
				output_data_az_cc.emplace_back(output_data_az_cc1);
				output_data_az_wid.emplace_back(output_data_az_wid1);
			}
			else
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_cc1[bin] = inCC[el][az][bin];
					output_data_az_cc2[bin] = (inCC[el][az][bin] + inCC[el][next_index][bin]) / 2.0;

					output_data_az_wid1[bin] = inWid[el][az][bin];
					output_data_az_wid2[bin] = (inWid[el][az][bin] + inWid[el][next_index][bin]) / 2.0;
				}
				output_data_az_cc.emplace_back(output_data_az_cc1);
				output_data_az_cc.emplace_back(output_data_az_cc2);

				output_data_az_wid.emplace_back(output_data_az_wid1);
				output_data_az_wid.emplace_back(output_data_az_wid2);
			}
		}

		output_data_CC.emplace_back(output_data_az_cc);
		output_data_Wid.emplace_back(output_data_az_wid);
	}

	inCC = std::move(output_data_CC);
	inWid = std::move(output_data_Wid);
}

/// <summary>
/// 对DBT进行单独超分辨-CAN文件
/// </summary>
void SuperResolution::DataSuperResolution_Dbt_CAN(SVariableData& radar_data)
{
	std::vector<std::vector<std::vector<float>>> output_data_Dbt;

	auto& inDbt = radar_data.arrDbt;
	const auto& old_az_list = RadarData::get_cite_el_azList();

	for (int el = 0; el < _elnum; ++el)
	{
		std::vector<std::vector<float>> output_data_az_dbt;
		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> output_data_az_dbt1(_binnum, NanValue);
			std::vector<float> output_data_az_dbt2(_binnum, NanValue);

			int next_index = (az + 1) % _aznum;
			float diffaz = std::fabs(old_az_list[el][next_index] - old_az_list[el][az]);
			if (diffaz > _minAngleDiff and diffaz < max_angle_diff)
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_dbt1[bin] = inDbt[el][az][bin];
				}
				output_data_az_dbt.emplace_back(output_data_az_dbt1);
			}
			else
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_dbt1[bin] = inDbt[el][az][bin];

					float ans_dbt;

					if (inDbt[el][az][bin] == NanValue or inDbt[el][next_index][bin] == NanValue)
					{
						if (inDbt[el][az][bin] == NanValue)
							ans_dbt = inDbt[el][next_index][bin];
						else
							ans_dbt = inDbt[el][az][bin];
					}
					else
					{
						ans_dbt = (inDbt[el][az][bin] * inDbt[el][az][bin] + inDbt[el][next_index][bin] * inDbt[el][next_index][bin]) / (inDbt[el][next_index][bin] + inDbt[el][next_index][bin]);
					}
					output_data_az_dbt2[bin] = ans_dbt;
				}
				output_data_az_dbt.emplace_back(output_data_az_dbt1);
				output_data_az_dbt.emplace_back(output_data_az_dbt2);
			}
		}

		output_data_Dbt.emplace_back(output_data_az_dbt);
	}
	inDbt = std::move(output_data_Dbt);
}


/// <summary>
/// 对DBT进行单独超分辨-RAW文件
/// </summary>
void SuperResolution::DataSuperResolution_Dbt_RAW(SVariableData& radar_data)
{
	std::vector<std::vector<std::vector<float>>> output_data_Dbt;

	auto& inDbt = radar_data.arrDbt;
	const auto& old_az_list = RadarData::get_cite_el_azList();

	for (int el = 0; el < _elnum; ++el)
	{
		std::vector<std::vector<float>> output_data_az_dbt;
		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> output_data_az_dbt1(_binnum, NanValue);
			std::vector<float> output_data_az_dbt2(_binnum, NanValue);

			int next_index = (az + 1) % _aznum;
			float diffaz = std::fabs(old_az_list[el][next_index] - old_az_list[el][az]);
			if (diffaz > _minAngleDiff and diffaz < max_angle_diff)
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_dbt1[bin] = inDbt[el][az][bin];
				}
				output_data_az_dbt.emplace_back(output_data_az_dbt1);
			}
			else
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_dbt1[bin] = inDbt[el][az][bin];

					float ans_dbt;

					ans_dbt = (inDbt[el][az][bin] * inDbt[el][az][bin] + inDbt[el][next_index][bin] * inDbt[el][next_index][bin]) / (inDbt[el][next_index][bin] + inDbt[el][next_index][bin]);

					output_data_az_dbt2[bin] = ans_dbt;
				}
				output_data_az_dbt.emplace_back(output_data_az_dbt1);
				output_data_az_dbt.emplace_back(output_data_az_dbt2);
			}
		}

		output_data_Dbt.emplace_back(output_data_az_dbt);
	}
	inDbt = std::move(output_data_Dbt);
}



/// <summary>
/// 超分辨-复数域-CAN文件(DP, VEL)
/// 方位角扩展 + 重频标志扩展
/// </summary>
/// <param name="inVel">进行超分辨的VEL</param>
/// <param name="inDp">进行超分辨的DP</param>
/// <param name="inDbz">原始DBZ值</param>
std::vector<std::vector<float>> SuperResolution::DataSuperResolution_Complex_All_CAN(const std::vector<std::vector<std::vector<float>>>& inVel,
	const std::vector<std::vector<std::vector<float>>>& inDp,
	const std::vector<std::vector<std::vector<float>>>& inDbz, SVariableData& radar_data)
{
	auto vel_label_old = RadarData::get_velLabel();
	RadarData::get_cite_velLabel().clear();
	bool vel_label_lock = false;

	//此函数同时处理 方位角 + Vel + Dp 超分辨
	std::vector<std::vector<std::vector<float>>> output_data_Vel;
	std::vector<std::vector<std::vector<float>>> output_data_Dp;
	std::vector<std::vector<float>> out_ez_az_list(_elnum);
	const auto& old_az_list = RadarData::get_cite_el_azList();

	for (int el = 0; el < _elnum; ++el)
	{
		std::vector<float> az_list;
		std::vector<std::vector<float>> output_data_az_vel;
		std::vector<std::vector<float>> output_data_az_dp;
		bool Direction = false;// < ==顺时针，> == 逆时针
		if (old_az_list[0] < old_az_list[1])
			Direction = true;
		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> output_data_az_vel1(_binnum, NanValue);
			std::vector<float> output_data_az_vel2(_binnum, NanValue);

			std::vector<float> output_data_az_dp1(_binnum, NanValue);
			std::vector<float> output_data_az_dp2(_binnum, NanValue);
			int next_index = (az + 1) % _aznum;
			float diffaz = std::fabs(old_az_list[el][next_index] - old_az_list[el][az]);
			if (diffaz > _minAngleDiff and diffaz < max_angle_diff)
			{
				az_list.emplace_back(old_az_list[el][az]);
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_vel1[bin] = inVel[el][az][bin];
					output_data_az_dp1[bin] = inDp[el][az][bin];
				}
				output_data_az_vel.emplace_back(output_data_az_vel1);
				output_data_az_dp.emplace_back(output_data_az_dp1);

				if (vel_label_lock == false)
				{
					RadarData::get_cite_velLabel().emplace_back(vel_label_old[az]);
				}
			}
			else
			{
				az_list.emplace_back(old_az_list[el][az]);

				if (Direction == true)
				{
					if (diffaz > max_angle_diff)
					{
						az_list.emplace_back(old_az_list[el][az] + (old_az_list[el][az] + old_az_list[el][next_index] - 360.0) / 2.0);
					}
					else
					{
						az_list.emplace_back(old_az_list[el][az] + (old_az_list[el][next_index] - old_az_list[el][az]) / 2.0);
					}
				}
				else if (Direction == false)
				{
					if (diffaz > max_angle_diff)
					{
						az_list.emplace_back(old_az_list[el][az] - (old_az_list[el][az] + old_az_list[el][next_index] - 360.0) / 2.0);
					}
					else
					{
						az_list.emplace_back(old_az_list[el][az] + (old_az_list[el][next_index] - old_az_list[el][az]) / 2.0);
					}
				}


				int next_index = (az + 1) % _aznum;

				for (int bin = 0; bin < _binnum; ++bin)
				{
					/*VEL*/
					output_data_az_vel1[bin] = inVel[el][az][bin];

					float ans_vel = 0;
					if (inVel[el][az][bin] == NanValue or inVel[el][next_index][bin] == NanValue)
					{
						if (inVel[el][az][bin] == NanValue)
							ans_vel = inVel[el][next_index][bin];
						else
							ans_vel = inVel[el][az][bin];
					}
					else
					{
						if (std::fabs(inVel[el][next_index][bin] - inVel[el][az][bin]) < vel_threshold or SignCheck(inVel[el][next_index][bin], inVel[el][az][bin]))
						{
							ans_vel = (inVel[el][next_index][bin] + inVel[el][az][bin]) / 2.0;
						}
						else
						{
							double current_value = inVel[el][az][bin] * PI / GlobalParam::VelMaxAll["PRTwide1"][el];
							double next_value = inVel[el][next_index][bin] * PI / GlobalParam::VelMaxAll["PRTwide1"][el];
							std::complex<double> currentC{ 0, current_value };
							std::complex<double> nextC{ 0, next_value };
							std::complex<double> Temp_ans = double(inDbz[el][az][bin]) * std::exp(currentC) + double(inDbz[el][next_index][bin]) * exp(nextC);
							double result = std::arg(Temp_ans);

							ans_vel = result * GlobalParam::VelMaxAll["PRTwide1"][el] / PI;
						}
					}

					output_data_az_vel2[bin] = ans_vel;

					/*DP*/
					output_data_az_dp1[bin] = inDp[el][az][bin];

					float ans_dp = 0;
					if (inDp[el][az][bin] == NanValue or inDp[el][next_index][bin] == NanValue)
					{
						if (inDp[el][az][bin] == NanValue)
							ans_dp = inDp[el][next_index][bin];
						else
							ans_dp = inDp[el][az][bin];
					}
					else
					{
						double current_value = inDp[el][az][bin] * PI / dp_max;
						double next_value = inDp[el][next_index][bin] * PI / dp_max;
						std::complex<double> currentC{ 0, current_value };
						std::complex<double> nextC{ 0, next_value };
						std::complex<double> Temp_ans = double(inDbz[el][az][bin]) * std::exp(currentC) + double(inDbz[el][next_index][bin]) * exp(nextC);
						double result = std::arg(Temp_ans);

						ans_dp = result * dp_max / PI;
					}
					output_data_az_dp2[bin] = ans_dp;

				}
				output_data_az_vel.emplace_back(output_data_az_vel1);
				output_data_az_vel.emplace_back(output_data_az_vel2);

				output_data_az_dp.emplace_back(output_data_az_dp1);
				output_data_az_dp.emplace_back(output_data_az_dp2);

				if (vel_label_lock == false)
				{
					RadarData::get_cite_velLabel().emplace_back(vel_label_old[az]);
					RadarData::get_cite_velLabel().emplace_back(vel_label_old[az]);
				}
			}

		}
		vel_label_lock = true;
		output_data_Vel.emplace_back(output_data_az_vel);
		output_data_Dp.emplace_back(output_data_az_dp);
		//给每层仰角方位角度数信息赋值
		out_ez_az_list[el] = az_list;
	}

	//给方位角个数赋值
	RadarData::get_cite_iAz() = output_data_Dp.size();


	//给原始数据赋值
	auto& data = radar_data;
	data.arrVel = output_data_Vel;
	data.arrVelV = std::move(output_data_Vel);
	data.arrDp = std::move(output_data_Dp);

	return out_ez_az_list;

}

/// <summary>
/// 超分辨-复数域-RAW文件(DP, VEL)
/// 方位角扩展 + 重频标志扩展
/// </summary>
/// <param name="inVel">进行超分辨的VEL</param>
/// <param name="inDp">进行超分辨的DP</param>
/// <param name="inDbz">原始DBZ值</param>
std::vector<std::vector<float>> SuperResolution::DataSuperResolution_Complex_All_RAW(const std::vector<std::vector<std::vector<float>>>& inVel,
	const std::vector<std::vector<std::vector<float>>>& inDp,
	const std::vector<std::vector<std::vector<float>>>& inDbz, SVariableData& radar_data)
{
	auto vel_label_old = RadarData::get_velLabel();
	RadarData::get_cite_velLabel().clear();
	bool vel_label_lock = false;

	//此函数同时处理 方位角 + Vel + Dp 超分辨
	std::vector<std::vector<std::vector<float>>> output_data_Vel;
	std::vector<std::vector<std::vector<float>>> output_data_Dp;
	std::vector<std::vector<float>> out_ez_az_list(_elnum);
	const auto& old_az_list = RadarData::get_cite_el_azList();

	for (int el = 0; el < _elnum; ++el)
	{
		std::vector<float> az_list;
		std::vector<std::vector<float>> output_data_az_vel;
		std::vector<std::vector<float>> output_data_az_dp;
		bool Direction = false;// < ==顺时针，> == 逆时针
		if (old_az_list[0] < old_az_list[1])
			Direction = true;
		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> output_data_az_vel1(_binnum, NanValue);
			std::vector<float> output_data_az_vel2(_binnum, NanValue);

			std::vector<float> output_data_az_dp1(_binnum, NanValue);
			std::vector<float> output_data_az_dp2(_binnum, NanValue);
			int next_index = (az + 1) % _aznum;
			float diffaz = std::fabs(old_az_list[el][next_index] - old_az_list[el][az]);
			if (diffaz > _minAngleDiff and diffaz < max_angle_diff)
			{
				az_list.emplace_back(old_az_list[el][az]);
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_vel1[bin] = inVel[el][az][bin];
					output_data_az_dp1[bin] = inDp[el][az][bin];
				}
				output_data_az_vel.emplace_back(output_data_az_vel1);
				output_data_az_dp.emplace_back(output_data_az_dp1);

				if (vel_label_lock == false)
				{
					RadarData::get_cite_velLabel().emplace_back(vel_label_old[az]);
				}
			}
			else
			{
				az_list.emplace_back(old_az_list[el][az]);

				if (Direction == true)
				{
					if (diffaz > max_angle_diff)
					{
						az_list.emplace_back(old_az_list[el][az] + (old_az_list[el][az] + old_az_list[el][next_index] - 360.0) / 2.0);
					}
					else
					{
						az_list.emplace_back(old_az_list[el][az] + (old_az_list[el][next_index] - old_az_list[el][az]) / 2.0);
					}
				}
				else if (Direction == false)
				{
					if (diffaz > max_angle_diff)
					{
						az_list.emplace_back(old_az_list[el][az] - (old_az_list[el][az] + old_az_list[el][next_index] - 360.0) / 2.0);
					}
					else
					{
						az_list.emplace_back(old_az_list[el][az] + (old_az_list[el][next_index] - old_az_list[el][az]) / 2.0);
					}
				}


				int next_index = (az + 1) % _aznum;

				for (int bin = 0; bin < _binnum; ++bin)
				{
					/*VEL*/
					output_data_az_vel1[bin] = inVel[el][az][bin];

					float ans_vel = 0;

					if (std::fabs(inVel[el][next_index][bin] - inVel[el][az][bin]) < vel_threshold or SignCheck(inVel[el][next_index][bin], inVel[el][az][bin]))
					{
						ans_vel = (inVel[el][next_index][bin] + inVel[el][az][bin]) / 2.0;
					}
					else
					{
						double current_value = inVel[el][az][bin] * PI / GlobalParam::VelMaxAll["PRTwide1"][el];
						double next_value = inVel[el][next_index][bin] * PI / GlobalParam::VelMaxAll["PRTwide1"][el];
						std::complex<double> currentC{ 0, current_value };
						std::complex<double> nextC{ 0, next_value };
						std::complex<double> Temp_ans = double(inDbz[el][az][bin]) * std::exp(currentC) + double(inDbz[el][next_index][bin]) * exp(nextC);
						double result = std::arg(Temp_ans);

						ans_vel = result * GlobalParam::VelMaxAll["PRTwide1"][el] / PI;
					}

					output_data_az_vel2[bin] = ans_vel;

					/*DP*/
					output_data_az_dp1[bin] = inDp[el][az][bin];

					float ans_dp = 0;

					{
						double current_value = inDp[el][az][bin] * PI / dp_max;
						double next_value = inDp[el][next_index][bin] * PI / dp_max;
						std::complex<double> currentC{ 0, current_value };
						std::complex<double> nextC{ 0, next_value };
						std::complex<double> Temp_ans = double(inDbz[el][az][bin]) * std::exp(currentC) + double(inDbz[el][next_index][bin]) * exp(nextC);
						double result = std::arg(Temp_ans);

						ans_dp = result * dp_max / PI;
					}
					output_data_az_dp2[bin] = ans_dp;

				}
				output_data_az_vel.emplace_back(output_data_az_vel1);
				output_data_az_vel.emplace_back(output_data_az_vel2);

				output_data_az_dp.emplace_back(output_data_az_dp1);
				output_data_az_dp.emplace_back(output_data_az_dp2);

				if (vel_label_lock == false)
				{
					RadarData::get_cite_velLabel().emplace_back(vel_label_old[az]);
					RadarData::get_cite_velLabel().emplace_back(vel_label_old[az]);
				}
			}

		}
		vel_label_lock = true;
		output_data_Vel.emplace_back(output_data_az_vel);
		output_data_Dp.emplace_back(output_data_az_dp);
		//给每层仰角方位角度数信息赋值
		out_ez_az_list[el] = az_list;
	}

	//给方位角个数赋值
	RadarData::get_cite_iAz() = output_data_Dp.size();


	//给原始数据赋值
	auto& data = radar_data;
	data.arrVel = output_data_Vel;
	data.arrVelV = std::move(output_data_Vel);
	data.arrDp = std::move(output_data_Dp);

	return out_ez_az_list;

}

/// <summary>
/// 超分辨-均值法-CAN文件(CC,WID, DBZ, SNR, ZDR, KDP, DBT)
/// </summary>
void SuperResolution::DataSuperResolution_Mean_All_CAN(SVariableData& radar_data)
{
	std::vector<std::vector<std::vector<float>>> output_data_CC;
	std::vector<std::vector<std::vector<float>>> output_data_Wid;
	std::vector<std::vector<std::vector<float>>> output_data_Dbz;
	std::vector<std::vector<std::vector<float>>> output_data_Snr;
	std::vector<std::vector<std::vector<float>>> output_data_Zdr;
	std::vector<std::vector<std::vector<float>>> output_data_Kdp;
	std::vector<std::vector<std::vector<float>>> output_data_Dbt;

	auto& inCC = radar_data.arrCc;
	auto& inWid = radar_data.arrWid;
	auto& inDbz = radar_data.arrDbz;
	auto& inSnr = radar_data.arrSnr;
	auto& inZdr = radar_data.arrZdr;
	auto& inKdp = radar_data.arrKdp;
	auto& inDbt = radar_data.arrDbt;
	const auto& old_az_list = RadarData::get_cite_el_azList();

	for (int el = 0; el < _elnum; ++el)
	{
		std::vector<std::vector<float>> output_data_az_cc;
		std::vector<std::vector<float>> output_data_az_wid;
		std::vector<std::vector<float>> output_data_az_dbz;
		std::vector<std::vector<float>> output_data_az_snr;
		std::vector<std::vector<float>> output_data_az_zdr;
		std::vector<std::vector<float>> output_data_az_kdp;
		std::vector<std::vector<float>> output_data_az_dbt;

		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> output_data_az_cc1(_binnum, NanValue);
			std::vector<float> output_data_az_cc2(_binnum, NanValue);

			std::vector<float> output_data_az_wid1(_binnum, NanValue);
			std::vector<float> output_data_az_wid2(_binnum, NanValue);

			std::vector<float> output_data_az_dbz1(_binnum, NanValue);
			std::vector<float> output_data_az_dbz2(_binnum, NanValue);

			std::vector<float> output_data_az_snr1(_binnum, NanValue);
			std::vector<float> output_data_az_snr2(_binnum, NanValue);

			std::vector<float> output_data_az_zdr1(_binnum, NanValue);
			std::vector<float> output_data_az_zdr2(_binnum, NanValue);

			std::vector<float> output_data_az_kdp1(_binnum, NanValue);
			std::vector<float> output_data_az_kdp2(_binnum, NanValue);

			std::vector<float> output_data_az_dbt1(_binnum, NanValue);
			std::vector<float> output_data_az_dbt2(_binnum, NanValue);

			int next_index = (az + 1) % _aznum;
			float diffaz = std::fabs(old_az_list[el][next_index] - old_az_list[el][az]);
			if (diffaz > _minAngleDiff and diffaz < max_angle_diff)
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_cc1[bin] = inCC[el][az][bin];
					output_data_az_wid1[bin] = inWid[el][az][bin];
					output_data_az_dbz1[bin] = inDbz[el][az][bin];
					output_data_az_snr1[bin] = inSnr[el][az][bin];
					output_data_az_zdr1[bin] = inZdr[el][az][bin];
					output_data_az_kdp1[bin] = inKdp[el][az][bin];
					output_data_az_dbt1[bin] = inDbt[el][az][bin];
				}
				output_data_az_cc.emplace_back(output_data_az_cc1);
				output_data_az_wid.emplace_back(output_data_az_wid1);
				output_data_az_dbz.emplace_back(output_data_az_dbz1);
				output_data_az_snr.emplace_back(output_data_az_snr1);
				output_data_az_zdr.emplace_back(output_data_az_zdr1);
				output_data_az_kdp.emplace_back(output_data_az_kdp1);
				output_data_az_dbt.emplace_back(output_data_az_dbt1);
			}
			else
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_cc1[bin] = inCC[el][az][bin];
					output_data_az_wid1[bin] = inWid[el][az][bin];
					output_data_az_dbz1[bin] = inDbz[el][az][bin];
					output_data_az_snr1[bin] = inSnr[el][az][bin];
					output_data_az_zdr1[bin] = inZdr[el][az][bin];
					output_data_az_kdp1[bin] = inKdp[el][az][bin];
					output_data_az_dbt1[bin] = inDbt[el][az][bin];

					if (inCC[el][az][bin] == NanValue or inCC[el][next_index][bin] == NanValue)
					{
						if (inCC[el][az][bin] == NanValue)
							output_data_az_cc2[bin] = inCC[el][next_index][bin];
						else
							output_data_az_cc2[bin] = inCC[el][az][bin];
					}
					else
					{
						output_data_az_cc2[bin] = (inCC[el][az][bin] + inCC[el][next_index][bin]) / 2.0;
					}


					if (inWid[el][az][bin] == NanValue or inWid[el][next_index][bin] == NanValue)
					{
						if (inWid[el][az][bin] == NanValue)
							output_data_az_wid2[bin] = inWid[el][next_index][bin];
						else
							output_data_az_wid2[bin] = inWid[el][az][bin];
					}
					else
					{
						output_data_az_wid2[bin] = (inWid[el][az][bin] + inWid[el][next_index][bin]) / 2.0;
					}


					if (inDbz[el][az][bin] == NanValue or inDbz[el][next_index][bin] == NanValue)
					{
						if (inDbz[el][az][bin] == NanValue)
							output_data_az_dbz2[bin] = inDbz[el][next_index][bin];
						else
							output_data_az_dbz2[bin] = inDbz[el][az][bin];
					}
					else
					{
						output_data_az_dbz2[bin] = (inDbz[el][az][bin] + inDbz[el][next_index][bin]) / 2.0;
					}

					if (inSnr[el][az][bin] == NanValue or inSnr[el][next_index][bin] == NanValue)
					{
						if (inSnr[el][az][bin] == NanValue)
							output_data_az_snr2[bin] = inSnr[el][next_index][bin];
						else
							output_data_az_snr2[bin] = inSnr[el][az][bin];
					}
					else
					{
						output_data_az_snr2[bin] = (inSnr[el][az][bin] + inSnr[el][next_index][bin]) / 2.0;
					}

					if (inZdr[el][az][bin] == NanValue or inZdr[el][next_index][bin] == NanValue)
					{
						if (inZdr[el][az][bin] == NanValue)
							output_data_az_zdr2[bin] = inZdr[el][next_index][bin];
						else
							output_data_az_zdr2[bin] = inZdr[el][az][bin];
					}
					else
					{
						output_data_az_zdr2[bin] = (inZdr[el][az][bin] + inZdr[el][next_index][bin]) / 2.0;
					}


					if (inKdp[el][az][bin] == NanValue or inKdp[el][next_index][bin] == NanValue)
					{
						if (inKdp[el][az][bin] == NanValue)
							output_data_az_kdp2[bin] = inKdp[el][next_index][bin];
						else
							output_data_az_kdp2[bin] = inKdp[el][az][bin];
					}
					else
					{
						output_data_az_kdp2[bin] = (inKdp[el][az][bin] + inKdp[el][next_index][bin]) / 2.0;
					}

					if (inDbt[el][az][bin] == NanValue or inDbt[el][next_index][bin] == NanValue)
					{
						if (inDbt[el][az][bin] == NanValue)
							output_data_az_dbt2[bin] = inDbt[el][next_index][bin];
						else
							output_data_az_dbt2[bin] = inDbt[el][az][bin];
					}
					else
					{
						output_data_az_dbt2[bin] = (inDbt[el][az][bin] + inDbt[el][next_index][bin]) / 2.0;
					}
				}
				output_data_az_cc.emplace_back(output_data_az_cc1);
				output_data_az_cc.emplace_back(output_data_az_cc2);

				output_data_az_wid.emplace_back(output_data_az_wid1);
				output_data_az_wid.emplace_back(output_data_az_wid2);

				output_data_az_dbz.emplace_back(output_data_az_dbz1);
				output_data_az_dbz.emplace_back(output_data_az_dbz2);

				output_data_az_snr.emplace_back(output_data_az_snr1);
				output_data_az_snr.emplace_back(output_data_az_snr2);

				output_data_az_zdr.emplace_back(output_data_az_zdr1);
				output_data_az_zdr.emplace_back(output_data_az_zdr2);

				output_data_az_kdp.emplace_back(output_data_az_kdp1);
				output_data_az_kdp.emplace_back(output_data_az_kdp2);

				output_data_az_dbt.emplace_back(output_data_az_dbt1);
				output_data_az_dbt.emplace_back(output_data_az_dbt2);
			}
		}

		output_data_CC.emplace_back(output_data_az_cc);
		output_data_Wid.emplace_back(output_data_az_wid);
		output_data_Dbz.emplace_back(output_data_az_dbz);
		output_data_Snr.emplace_back(output_data_az_snr);
		output_data_Zdr.emplace_back(output_data_az_zdr);
		output_data_Kdp.emplace_back(output_data_az_kdp);
		output_data_Dbt.emplace_back(output_data_az_dbt);
	}

	inCC = std::move(output_data_CC);
	inWid = std::move(output_data_Wid);
	inDbz = std::move(output_data_Dbz);
	inSnr = std::move(output_data_Snr);
	inZdr = std::move(output_data_Zdr);
	inKdp = std::move(output_data_Kdp);
	inDbt = std::move(output_data_Dbt);
}


/// <summary>
/// 超分辨-均值法-RAW文件(CC,WID, DBZ, SNR, ZDR, KDP, DBT)
/// </summary>
void SuperResolution::DataSuperResolution_Mean_All_RAW(SVariableData& radar_data)
{
	std::vector<std::vector<std::vector<float>>> output_data_CC;
	std::vector<std::vector<std::vector<float>>> output_data_Wid;
	std::vector<std::vector<std::vector<float>>> output_data_Dbz;
	std::vector<std::vector<std::vector<float>>> output_data_Snr;
	std::vector<std::vector<std::vector<float>>> output_data_Zdr;
	std::vector<std::vector<std::vector<float>>> output_data_Kdp;
	std::vector<std::vector<std::vector<float>>> output_data_Dbt;

	auto& inCC = radar_data.arrCc;
	auto& inWid = radar_data.arrWid;
	auto& inDbz = radar_data.arrDbz;
	auto& inSnr = radar_data.arrSnr;
	auto& inZdr = radar_data.arrZdr;
	auto& inKdp = radar_data.arrKdp;
	auto& inDbt = radar_data.arrDbt;
	const auto& old_az_list = RadarData::get_cite_el_azList();

	for (int el = 0; el < _elnum; ++el)
	{
		std::vector<std::vector<float>> output_data_az_cc;
		std::vector<std::vector<float>> output_data_az_wid;
		std::vector<std::vector<float>> output_data_az_dbz;
		std::vector<std::vector<float>> output_data_az_snr;
		std::vector<std::vector<float>> output_data_az_zdr;
		std::vector<std::vector<float>> output_data_az_kdp;
		std::vector<std::vector<float>> output_data_az_dbt;

		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> output_data_az_cc1(_binnum, NanValue);
			std::vector<float> output_data_az_cc2(_binnum, NanValue);

			std::vector<float> output_data_az_wid1(_binnum, NanValue);
			std::vector<float> output_data_az_wid2(_binnum, NanValue);

			std::vector<float> output_data_az_dbz1(_binnum, NanValue);
			std::vector<float> output_data_az_dbz2(_binnum, NanValue);

			std::vector<float> output_data_az_snr1(_binnum, NanValue);
			std::vector<float> output_data_az_snr2(_binnum, NanValue);

			std::vector<float> output_data_az_zdr1(_binnum, NanValue);
			std::vector<float> output_data_az_zdr2(_binnum, NanValue);

			std::vector<float> output_data_az_kdp1(_binnum, NanValue);
			std::vector<float> output_data_az_kdp2(_binnum, NanValue);

			std::vector<float> output_data_az_dbt1(_binnum, NanValue);
			std::vector<float> output_data_az_dbt2(_binnum, NanValue);

			int next_index = (az + 1) % _aznum;
			float diffaz = std::fabs(old_az_list[el][next_index] - old_az_list[el][az]);
			if (diffaz > _minAngleDiff and diffaz < max_angle_diff)
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_cc1[bin] = inCC[el][az][bin];
					output_data_az_wid1[bin] = inWid[el][az][bin];
					output_data_az_dbz1[bin] = inDbz[el][az][bin];
					output_data_az_snr1[bin] = inSnr[el][az][bin];
					output_data_az_zdr1[bin] = inZdr[el][az][bin];
					output_data_az_kdp1[bin] = inKdp[el][az][bin];
					output_data_az_dbt1[bin] = inDbt[el][az][bin];
				}
				output_data_az_cc.emplace_back(output_data_az_cc1);
				output_data_az_wid.emplace_back(output_data_az_wid1);
				output_data_az_dbz.emplace_back(output_data_az_dbz1);
				output_data_az_snr.emplace_back(output_data_az_snr1);
				output_data_az_zdr.emplace_back(output_data_az_zdr1);
				output_data_az_kdp.emplace_back(output_data_az_kdp1);
				output_data_az_dbt.emplace_back(output_data_az_dbt1);
			}
			else
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_cc1[bin] = inCC[el][az][bin];
					output_data_az_cc2[bin] = (inCC[el][az][bin] + inCC[el][next_index][bin]) / 2.0;

					output_data_az_wid1[bin] = inWid[el][az][bin];
					output_data_az_wid2[bin] = (inWid[el][az][bin] + inWid[el][next_index][bin]) / 2.0;

					output_data_az_dbz1[bin] = inDbz[el][az][bin];
					output_data_az_dbz2[bin] = (inDbz[el][az][bin] + inDbz[el][next_index][bin]) / 2.0;

					output_data_az_snr1[bin] = inSnr[el][az][bin];
					output_data_az_snr2[bin] = (inSnr[el][az][bin] + inSnr[el][next_index][bin]) / 2.0;

					output_data_az_zdr1[bin] = inZdr[el][az][bin];
					output_data_az_zdr2[bin] = (inZdr[el][az][bin] + inZdr[el][next_index][bin]) / 2.0;

					output_data_az_kdp1[bin] = inKdp[el][az][bin];
					output_data_az_kdp2[bin] = (inKdp[el][az][bin] + inKdp[el][next_index][bin]) / 2.0;

					output_data_az_dbt1[bin] = inDbt[el][az][bin];
					output_data_az_dbt2[bin] = (inDbt[el][az][bin] + inDbt[el][next_index][bin]) / 2.0;

				}
				output_data_az_cc.emplace_back(output_data_az_cc1);
				output_data_az_cc.emplace_back(output_data_az_cc2);

				output_data_az_wid.emplace_back(output_data_az_wid1);
				output_data_az_wid.emplace_back(output_data_az_wid2);

				output_data_az_dbz.emplace_back(output_data_az_dbz1);
				output_data_az_dbz.emplace_back(output_data_az_dbz2);

				output_data_az_snr.emplace_back(output_data_az_snr1);
				output_data_az_snr.emplace_back(output_data_az_snr2);

				output_data_az_zdr.emplace_back(output_data_az_zdr1);
				output_data_az_zdr.emplace_back(output_data_az_zdr2);

				output_data_az_kdp.emplace_back(output_data_az_kdp1);
				output_data_az_kdp.emplace_back(output_data_az_kdp2);

				output_data_az_dbt.emplace_back(output_data_az_dbt1);
				output_data_az_dbt.emplace_back(output_data_az_dbt2);
			}
		}

		output_data_CC.emplace_back(output_data_az_cc);
		output_data_Wid.emplace_back(output_data_az_wid);
		output_data_Dbz.emplace_back(output_data_az_dbz);
		output_data_Snr.emplace_back(output_data_az_snr);
		output_data_Zdr.emplace_back(output_data_az_zdr);
		output_data_Kdp.emplace_back(output_data_az_kdp);
		output_data_Dbt.emplace_back(output_data_az_dbt);
	}

	inCC = std::move(output_data_CC);
	inWid = std::move(output_data_Wid);
	inDbz = std::move(output_data_Dbz);
	inSnr = std::move(output_data_Snr);
	inZdr = std::move(output_data_Zdr);
	inKdp = std::move(output_data_Kdp);
	inDbt = std::move(output_data_Dbt);
}


/// <summary>
/// 超分辨-DBZ均值法-CAN文件
/// </summary>
void SuperResolution::DataSuperResolution_Mean_Dbz_All_CAN(SVariableData& radar_data)
{
	std::vector<std::vector<std::vector<float>>> output_data_Dbz;
	std::vector<std::vector<std::vector<float>>> output_data_Snr;
	std::vector<std::vector<std::vector<float>>> output_data_Zdr;
	std::vector<std::vector<std::vector<float>>> output_data_Kdp;

	//auto& radar_data = RadarData::get_cite_data();
	auto& inDbz = radar_data.arrDbz;
	auto& inSnr = radar_data.arrSnr;
	auto& inZdr = radar_data.arrZdr;
	auto& inKdp = radar_data.arrKdp;

	const auto& old_az_list = RadarData::get_cite_el_azList();

	for (int el = 0; el < _elnum; ++el)
	{
		std::vector<std::vector<float>> output_data_az_dbz;
		std::vector<std::vector<float>> output_data_az_snr;
		std::vector<std::vector<float>> output_data_az_zdr;
		std::vector<std::vector<float>> output_data_az_kdp;


		for (int az = 0; az < _aznum; ++az)
		{

			std::vector<float> output_data_az_dbz1(_binnum, NanValue);
			std::vector<float> output_data_az_dbz2(_binnum, NanValue);

			std::vector<float> output_data_az_snr1(_binnum, NanValue);
			std::vector<float> output_data_az_snr2(_binnum, NanValue);

			std::vector<float> output_data_az_zdr1(_binnum, NanValue);
			std::vector<float> output_data_az_zdr2(_binnum, NanValue);

			std::vector<float> output_data_az_kdp1(_binnum, NanValue);
			std::vector<float> output_data_az_kdp2(_binnum, NanValue);

			int next_index = (az + 1) % _aznum;
			float diffaz = std::fabs(old_az_list[el][next_index] - old_az_list[el][az]);
			if (diffaz > _minAngleDiff and diffaz < max_angle_diff)
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_dbz1[bin] = inDbz[el][az][bin];
					output_data_az_snr1[bin] = inSnr[el][az][bin];
					output_data_az_zdr1[bin] = inZdr[el][az][bin];
					output_data_az_kdp1[bin] = inKdp[el][az][bin];
				}
				output_data_az_dbz.emplace_back(output_data_az_dbz1);
				output_data_az_snr.emplace_back(output_data_az_snr1);
				output_data_az_zdr.emplace_back(output_data_az_zdr1);
				output_data_az_kdp.emplace_back(output_data_az_kdp1);
			}
			else
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					/*DBZ*/
					output_data_az_dbz1[bin] = inDbz[el][az][bin];
					float ans_dbz;

					if (inDbz[el][az][bin] == NanValue or inDbz[el][next_index][bin] == NanValue)
					{
						if (inDbz[el][az][bin] == NanValue)
							ans_dbz = inDbz[el][next_index][bin];
						else
							ans_dbz = inDbz[el][az][bin];
					}
					else
					{
						if (inDbz[el][next_index][bin] > 0)
						{
							ans_dbz = (inDbz[el][az][bin] * inDbz[el][az][bin] + inDbz[el][next_index][bin] * inDbz[el][next_index][bin]) / (inDbz[el][az][bin] + inDbz[el][next_index][bin]);
						}
						else
						{
							ans_dbz = 0;
						}
					}
					output_data_az_dbz2[bin] = ans_dbz;

					/*Snr*/
					output_data_az_snr1[bin] = inSnr[el][az][bin];
					float ans_snr;

					if (inSnr[el][az][bin] == NanValue or inSnr[el][next_index][bin] == NanValue)
					{
						if (inSnr[el][az][bin] == NanValue)
							ans_snr = inSnr[el][next_index][bin];
						else
							ans_snr = inSnr[el][az][bin];
					}
					else
					{
						if (inDbz[el][next_index][bin] > 0)
						{
							ans_snr = (inSnr[el][az][bin] * inDbz[el][az][bin] + inSnr[el][next_index][bin] * inDbz[el][next_index][bin]) / (inDbz[el][az][bin] + inDbz[el][next_index][bin]);
						}
						else
						{
							ans_snr = 0;
						}
					}
					output_data_az_snr2[bin] = ans_snr;

					/*Zdr*/
					output_data_az_zdr1[bin] = inZdr[el][az][bin];
					float ans_zdr;

					if (inZdr[el][az][bin] == NanValue or inZdr[el][next_index][bin] == NanValue)
					{
						if (inZdr[el][az][bin] == NanValue)
							ans_zdr = inZdr[el][next_index][bin];
						else
							ans_zdr = inZdr[el][az][bin];
					}
					else
					{
						if (inDbz[el][next_index][bin] > 0)
						{
							ans_zdr = (inZdr[el][az][bin] * inDbz[el][az][bin] + inZdr[el][next_index][bin] * inDbz[el][next_index][bin]) / (inDbz[el][az][bin] + inDbz[el][next_index][bin]);
						}
						else
						{
							ans_zdr = 0;
						}
					}
					output_data_az_zdr2[bin] = ans_zdr;

					/*Kdp*/
					output_data_az_kdp1[bin] = inKdp[el][az][bin];
					float ans_kdp;

					if (inKdp[el][az][bin] == NanValue or inKdp[el][next_index][bin] == NanValue)
					{
						if (inKdp[el][az][bin] == NanValue)
							ans_kdp = inKdp[el][next_index][bin];
						else
							ans_kdp = inKdp[el][az][bin];
					}
					else
					{
						if (inDbz[el][next_index][bin] > 0)
						{
							ans_kdp = (inKdp[el][az][bin] * inDbz[el][az][bin] + inKdp[el][next_index][bin] * inDbz[el][next_index][bin]) / (inDbz[el][az][bin] + inDbz[el][next_index][bin]);
						}
						else
						{
							ans_kdp = 0;
						}
					}
					output_data_az_kdp2[bin] = ans_kdp;
				}

				output_data_az_dbz.emplace_back(output_data_az_dbz1);
				output_data_az_snr.emplace_back(output_data_az_snr1);
				output_data_az_zdr.emplace_back(output_data_az_zdr1);
				output_data_az_kdp.emplace_back(output_data_az_kdp1);
				output_data_az_dbz.emplace_back(output_data_az_dbz2);
				output_data_az_snr.emplace_back(output_data_az_snr2);
				output_data_az_zdr.emplace_back(output_data_az_zdr2);
				output_data_az_kdp.emplace_back(output_data_az_kdp2);
			}
		}
		output_data_Dbz.emplace_back(output_data_az_dbz);
		output_data_Snr.emplace_back(output_data_az_snr);
		output_data_Zdr.emplace_back(output_data_az_zdr);
		output_data_Kdp.emplace_back(output_data_az_kdp);
	}

	radar_data.arrDbz = std::move(output_data_Dbz);
	radar_data.arrSnr = std::move(output_data_Snr);
	radar_data.arrZdr = std::move(output_data_Zdr);
	radar_data.arrKdp = std::move(output_data_Kdp);

}


/// <summary>
/// 超分辨-DBZ均值法-RAW文件
/// </summary>
void SuperResolution::DataSuperResolution_Mean_Dbz_All_RAW(SVariableData& radar_data)
{
	std::vector<std::vector<std::vector<float>>> output_data_Dbz;
	std::vector<std::vector<std::vector<float>>> output_data_Snr;
	std::vector<std::vector<std::vector<float>>> output_data_Zdr;
	std::vector<std::vector<std::vector<float>>> output_data_Kdp;

	//auto& radar_data = RadarData::get_cite_data();
	auto& inDbz = radar_data.arrDbz;
	auto& inSnr = radar_data.arrSnr;
	auto& inZdr = radar_data.arrZdr;
	auto& inKdp = radar_data.arrKdp;

	const auto& old_az_list = RadarData::get_cite_el_azList();

	for (int el = 0; el < _elnum; ++el)
	{
		std::vector<std::vector<float>> output_data_az_dbz;
		std::vector<std::vector<float>> output_data_az_snr;
		std::vector<std::vector<float>> output_data_az_zdr;
		std::vector<std::vector<float>> output_data_az_kdp;

		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> output_data_az_dbz1(_binnum, NanValue);
			std::vector<float> output_data_az_dbz2(_binnum, NanValue);

			std::vector<float> output_data_az_snr1(_binnum, NanValue);
			std::vector<float> output_data_az_snr2(_binnum, NanValue);

			std::vector<float> output_data_az_zdr1(_binnum, NanValue);
			std::vector<float> output_data_az_zdr2(_binnum, NanValue);

			std::vector<float> output_data_az_kdp1(_binnum, NanValue);
			std::vector<float> output_data_az_kdp2(_binnum, NanValue);

			int next_index = (az + 1) % _aznum;
			float diffaz = std::fabs(old_az_list[el][next_index] - old_az_list[el][az]);
			if (diffaz > _minAngleDiff and diffaz < max_angle_diff)
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az_dbz1[bin] = inDbz[el][az][bin];
					output_data_az_snr1[bin] = inSnr[el][az][bin];
					output_data_az_zdr1[bin] = inZdr[el][az][bin];
					output_data_az_kdp1[bin] = inKdp[el][az][bin];
				}
				output_data_az_dbz.emplace_back(output_data_az_dbz1);
				output_data_az_snr.emplace_back(output_data_az_snr1);
				output_data_az_zdr.emplace_back(output_data_az_zdr1);
				output_data_az_kdp.emplace_back(output_data_az_kdp1);
			}
			else
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					/*DBZ*/
					output_data_az_dbz1[bin] = inDbz[el][az][bin];

					if (inDbz[el][next_index][bin] > 0)
					{
						output_data_az_dbz2[bin] = (inDbz[el][az][bin] * inDbz[el][az][bin] + inDbz[el][next_index][bin] * inDbz[el][next_index][bin]) / (inDbz[el][az][bin] + inDbz[el][next_index][bin]);
					}
					else
					{
						output_data_az_dbz2[bin] = 0;
					}

					/*Snr*/
					output_data_az_snr1[bin] = inSnr[el][az][bin];

					if (inDbz[el][next_index][bin] > 0)
					{
						output_data_az_snr2[bin] = (inSnr[el][az][bin] * inDbz[el][az][bin] + inSnr[el][next_index][bin] * inDbz[el][next_index][bin]) / (inDbz[el][az][bin] + inDbz[el][next_index][bin]);
					}
					else
					{
						output_data_az_snr2[bin] = 0;
					}


					/*Zdr*/
					output_data_az_zdr1[bin] = inZdr[el][az][bin];

					if (inDbz[el][next_index][bin] > 0)
					{
						output_data_az_zdr2[bin] = (inZdr[el][az][bin] * inDbz[el][az][bin] + inZdr[el][next_index][bin] * inDbz[el][next_index][bin]) / (inDbz[el][az][bin] + inDbz[el][next_index][bin]);
					}
					else
					{
						output_data_az_zdr2[bin] = 0;
					}

					/*Kdp*/
					output_data_az_kdp1[bin] = inKdp[el][az][bin];

					if (inDbz[el][next_index][bin] > 0)
					{
						output_data_az_kdp2[bin] = (inKdp[el][az][bin] * inDbz[el][az][bin] + inKdp[el][next_index][bin] * inDbz[el][next_index][bin]) / (inDbz[el][az][bin] + inDbz[el][next_index][bin]);
					}
					else
					{
						output_data_az_kdp2[bin] = 0;
					}
				}

				output_data_az_dbz.emplace_back(output_data_az_dbz1);
				output_data_az_snr.emplace_back(output_data_az_snr1);
				output_data_az_zdr.emplace_back(output_data_az_zdr1);
				output_data_az_kdp.emplace_back(output_data_az_kdp1);
				output_data_az_dbz.emplace_back(output_data_az_dbz2);
				output_data_az_snr.emplace_back(output_data_az_snr2);
				output_data_az_zdr.emplace_back(output_data_az_zdr2);
				output_data_az_kdp.emplace_back(output_data_az_kdp2);
			}
		}
		output_data_Dbz.emplace_back(output_data_az_dbz);
		output_data_Snr.emplace_back(output_data_az_snr);
		output_data_Zdr.emplace_back(output_data_az_zdr);
		output_data_Kdp.emplace_back(output_data_az_kdp);
	}

	radar_data.arrDbz = std::move(output_data_Dbz);
	radar_data.arrSnr = std::move(output_data_Snr);
	radar_data.arrZdr = std::move(output_data_Zdr);
	radar_data.arrKdp = std::move(output_data_Kdp);

}



/// <summary>
/// 单一超分辨-复数域
/// </summary>
/// <param name="inData">进行超分辨的特征量</param>
void SuperResolution::DataSuperResolution_Complex_Single(std::vector<std::vector<std::vector<float>>>& inData)
{

	//此函数处理一个特征量的超分辨，使用复数域方法
	std::vector<std::vector<std::vector<float>>> output_Data;
	const auto& old_az_list = RadarData::get_cite_el_azList();

	for (int el = 0; el < _elnum; ++el)
	{

		std::vector<std::vector<float>> output_data_data;
		bool Direction = false;// < ==顺时针，> == 逆时针
		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> output_data_az1(_binnum, NanValue);
			std::vector<float> output_data_az2(_binnum, NanValue);

			int next_index = (az + 1) % _aznum;
			float diffaz = std::fabs(old_az_list[el][next_index] - old_az_list[el][az]);
			if (diffaz > _minAngleDiff and diffaz < max_angle_diff)
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az1[bin] = inData[el][az][bin];
				}
				output_data_data.emplace_back(output_data_az1);
			}
			else
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_az1[bin] = inData[el][az][bin];

					if (_type == "can")
					{
						float ans_vel;
						if (inData[el][az][bin] == NanValue or inData[el][next_index][bin] == NanValue)
						{
							if (inData[el][az][bin] == NanValue)
								ans_vel = inData[el][next_index][bin];
							else
								ans_vel = inData[el][az][bin];
						}
						else
						{
							double current_value = inData[el][az][bin] * PI / GlobalParam::VelMaxAll["PRTwide1"][el];
							double next_value = inData[el][next_index][bin] * PI / GlobalParam::VelMaxAll["PRTwide1"][el];
							std::complex<double> currentC{ 0, current_value };
							std::complex<double> nextC{ 0, next_value };
							std::complex<double> Temp_ans = double(_originalDbz[el][az][bin]) * std::exp(currentC) + double(_originalDbz[el][next_index][bin]) * exp(nextC);
							double result = std::arg(Temp_ans);

							ans_vel = result * GlobalParam::VelMaxAll["PRTwide1"][el] / PI;
						}
						output_data_az2[bin] = ans_vel;
					}
					else if (_type == "raw")
					{
						float ans_vel;

						double current_value = inData[el][az][bin] * PI / GlobalParam::VelMaxAll["PRTwide1"][el];
						double next_value = inData[el][next_index][bin] * PI / GlobalParam::VelMaxAll["PRTwide1"][el];
						std::complex<double> currentC{ 0, current_value };
						std::complex<double> nextC{ 0, next_value };
						std::complex<double> Temp_ans = double(_originalDbz[el][az][bin]) * std::exp(currentC) + double(_originalDbz[el][next_index][bin]) * exp(nextC);
						double result = std::arg(Temp_ans);

						ans_vel = result * GlobalParam::VelMaxAll["PRTwide1"][el] / PI;

						output_data_az2[bin] = ans_vel;
					}

				}
				output_data_data.emplace_back(output_data_az1);
				output_data_data.emplace_back(output_data_az2);
			}
		}
		output_Data.emplace_back(output_data_data);
	}
	inData = std::move(output_Data);
}



/// <summary>
/// 单一超分辨-均值法
/// </summary>
/// <param name="inData">进行超分辨的特征量</param>
void SuperResolution::DataSuperResolution_Mean_Single(std::vector<std::vector<std::vector<float>>>& inData)
{
	std::vector<std::vector<std::vector<float>>> output_Data;

	const auto& old_az_list = RadarData::get_cite_el_azList();

	for (int el = 0; el < _elnum; ++el)
	{
		std::vector<std::vector<float>> output_data_az;


		for (int az = 0; az < _aznum; ++az)
		{
			std::vector<float> output_data_bin1(_binnum, NanValue);
			std::vector<float> output_data_bin2(_binnum, NanValue);

			int next_index = (az + 1) % _aznum;
			float diffaz = std::fabs(old_az_list[el][next_index] - old_az_list[el][az]);

			if (diffaz > _minAngleDiff and diffaz < max_angle_diff)
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_bin1[bin] = inData[el][az][bin];
				}
				output_data_az.emplace_back(output_data_bin1);
			}
			else
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					output_data_bin1[bin] = inData[el][az][bin];

					if (_type == "can")
					{
						if (inData[el][az][bin] == NanValue or inData[el][next_index][bin] == NanValue)
						{
							if (inData[el][az][bin] == NanValue)
								output_data_bin2[bin] = inData[el][next_index][bin];
							else
								output_data_bin2[bin] = inData[el][az][bin];
						}
						else
						{
							output_data_bin2[bin] = (inData[el][az][bin] + inData[el][next_index][bin]) / 2.0;
						}
					}
					else if (_type == "raw")
					{
						output_data_bin2[bin] = (inData[el][az][bin] + inData[el][next_index][bin]) / 2.0;
					}
				}
				output_data_az.emplace_back(output_data_bin1);
				output_data_az.emplace_back(output_data_bin2);
			}
		}

		output_Data.emplace_back(output_data_az);
	}

	inData = std::move(output_Data);
}

/// <summary>
/// 对所有7个量进行超分辨
/// </summary>
/// <param name="method">超分辨方法</param>
/// <returns> 超分辨后的方位角信息 </returns>
std::vector<std::vector<float>> SuperResolution::Impl_ProcessAll(SVariableData& radar_data,int method)
{
	// 质控数据
	//SVariableData& radar_data = RadarData::get_cite_data();
	//计算维度
	_elnum = radar_data.arrDbz.size();
	_aznum = radar_data.arrDbz[0].size();
	_binnum = radar_data.arrDbz[0][0].size();

	if (_type == "can")
	{
		/*集中处理所有复数域 + 方位角*/
		auto new_el_az_list = DataSuperResolution_Complex_All_CAN(radar_data.arrVel, radar_data.arrDp, radar_data.arrDbz,radar_data);

		if (method == 1)
		{
			/*采用全部求均值的方法*/
			DataSuperResolution_Mean_All_CAN(radar_data);
		}
		else if (method == 0)
		{
			/*集中处理所有非复数域*/
			DataSuperResolution_Mean_Dbz_All_CAN(radar_data);

			/*CC单独处理*/
			DataSuperResolution_Cc_Mean(radar_data);

			/*DBT单独处理*/
			DataSuperResolution_Dbt_CAN(radar_data);
		}

		return new_el_az_list;
	}
	else if (_type == "raw")
	{
		/*集中处理所有复数域 + 方位角*/
		auto new_el_az_list = DataSuperResolution_Complex_All_RAW(radar_data.arrVel, radar_data.arrDp, radar_data.arrDbz, radar_data);

		if (method == 1)
		{
			/*采用全部求均值的方法*/
			DataSuperResolution_Mean_All_RAW(radar_data);
		}
		else
		{
			/*集中处理所有非复数域*/
			DataSuperResolution_Mean_Dbz_All_RAW(radar_data);

			/*CC单独处理*/
			DataSuperResolution_Cc_Mean(radar_data);

			/*DBT单独处理*/
			DataSuperResolution_Dbt_RAW(radar_data);
		}

		return new_el_az_list;
	}

}


/// <summary>
/// 对单一特征量进行超分辨
/// </summary>
/// <param name="inData">进行超分辨的特征量</param>
/// <param name="method">超分辨方法，1：复数域，0：均值法</param>
void SuperResolution::Impl_ProcessSingle(std::vector<std::vector<std::vector<float>>>& inData, int method)
{
	if (method == 1)
	{
		DataSuperResolution_Complex_Single(inData);
	}
	else if (method == 0)
	{
		DataSuperResolution_Mean_Single(inData);
	}
	else
	{
		std::cout << "输入的方法暂不支持" << std::endl;
	}
}

