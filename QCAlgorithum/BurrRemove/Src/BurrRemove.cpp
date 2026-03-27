#include "BurrRemove.h"
#include "../Config/BurrRemoveConfig.h"


std::vector<std::vector<std::vector<float>>> BurrRemoval::Impl_DbzRemovingBurr_All(SVariableData& radar_data)
{
	auto & inDbz = radar_data.arrDbz;
	int _elnum = inDbz.size();
	int _aznum = inDbz[0].size();
	int _binnum = inDbz[0][0].size();

	std::vector<std::vector<std::vector<float>>> out_Dbz(radar_data.arrDbz);

#pragma omp parallel for 
	for (int el = 0; el < _elnum; el++)
	{
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (inDbz[el][az][bin] != NanValue)
				{
					// 计算二维窗口内有效点的百分比
					int counter = 0;
					for (int n = az - box_az; n < az + box_az + 1; n++)
					{
						int nTemp = (n + _aznum) % _aznum;
						for (int o = bin - box_r; o < bin + box_r + 1; o++)
						{
							if (o >= 0 and o < _binnum and inDbz[el][nTemp][o] != NanValue)
							{
								counter += 1;
							}
						}
					}
					float indicator_matrix = float(counter) / ((box_az * 2 + 1) * (box_r * 2 + 1));
					//std::cout << "indicator_matrix: " << indicator_matrix << std::endl;
					// 计算径向窗口内有效点的百分比
					/*正方向*/
					counter = 0;
					for (int i = 0; i < box_r * 2 + 1; i++)
					{
						if (bin + i < _binnum && inDbz[el][az][bin + i] != NanValue)
						{
							counter += 1;
						}
					}
					float radial_positive = float(counter) / (box_r * 2 + 1);
					//std::cout << "indicator_positive: " << radial_positive << std::endl;
					/*负方向*/
					counter = 0;
					for (int i = 0; i > -box_r * 2 - 1; i--)
					{
						if (bin + i >= 0 && inDbz[el][az][bin + i] != NanValue)
						{
							counter += 1;
						}
					}
					float radial_negative = float(counter) / (box_r * 2 + 1);
					//std::cout << "indicator_positive: " << radial_negative << std::endl;
					/*两个方向*/
					counter = 0;
					for (int i = -box_r; i < box_r + 1; i++)
					{
						if (bin + i >= 0 && bin + i < _binnum && inDbz[el][az][bin + i] != NanValue)
						{
							counter += 1;
						}
					}
					float radial_twoway = float(counter) / (box_r * 2 + 1);
					//std::cout << "indicator_twoway: " << radial_twoway << std::endl;

					// 计算方位向窗口有效点的百分比
					/*正方向*/
					counter = 0;
					for (int i = 0; i < box_az * 2 + 1; i++)
					{
						int yTemp = (az + i) % _aznum;
						if (inDbz[el][yTemp][bin] != NanValue)
						{
							counter += 1;
						}
					}
					float aelmuth_positive = float(counter) / (box_az * 2 + 1);
					//std::cout << "aelmuth_positive: " << aelmuth_positive << std::endl;

					// 负方向
					counter = 0;
					for (int i = 0; i > -box_az * 2 - 1; i--)
					{
						int yTemp = (az + i) < 0 ? (az + i) + _aznum : az + i;
						if (inDbz[el][yTemp][bin] != NanValue)
						{
							counter += 1;
						}
					}
					float aelmuth_negative = float(counter) / (box_az * 2 + 1);
					//std::cout << "aelmuth_negative: " << aelmuth_negative << std::endl;

					/*两边*/
					counter = 0;
					for (int i = -box_az; i < box_az + 1; i++)
					{
						int yTemp = (az + i) < 0 ? (az + i) + _aznum : (az + i) % _aznum;
						if (inDbz[el][yTemp][bin] != NanValue)
						{
							counter += 1;
						}
					}
					float aelmuth_twoway = float(counter) / (box_az * 2 + 1);
					//std::cout << "aelmuth_twoway: " << aelmuth_twoway << std::endl;


					//判断是否去除
					if (indicator_matrix <= ratioAll && ((radial_positive <= ratioR &&
						radial_negative <= ratioR && radial_twoway <= ratioR) ||
						(aelmuth_positive <= ratioAz && aelmuth_negative <= ratioAz &&
							aelmuth_twoway <= ratioAz)))
					{
						out_Dbz[el][az][bin] = NanValue;
						radar_data.arrVelV[el][az][bin] = NanValue;
						radar_data.arrSnr[el][az][bin] = NanValue;
						radar_data.arrVel[el][az][bin] = NanValue;
						radar_data.arrWid[el][az][bin] = NanValue;
						radar_data.arrZdr[el][az][bin] = NanValue;
						radar_data.arrCc[el][az][bin] = NanValue;
						radar_data.arrDp[el][az][bin] = NanValue;
						radar_data.arrKdp[el][az][bin] = NanValue;
						radar_data.arrDbt[el][az][bin] = NanValue;
					}
				}
			}
		}
	}
	return out_Dbz;
}


std::vector<std::vector<std::vector<float>>> BurrRemoval::Impl_DbzRemovingBurr_Single(
	const std::vector<std::vector<std::vector<float>>>& inArr)
{

	int _elnum = inArr.size();
	int _aznum = inArr[0].size();
	int _binnum = inArr[0][0].size();
	std::vector<std::vector<std::vector<float>>> out_arr(inArr);

#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (inArr[el][az][bin] != NanValue)
				{
					// 计算二维窗口内有效点的百分比
					int counter = 0;
					for (int n = az - box_az; n < az + box_az + 1; n++)
					{
						int nTemp = (n + _aznum) % _aznum;
						for (int o = bin - box_r; o < bin + box_r + 1; o++)
						{
							if (o >= 0 and o < _binnum and inArr[el][nTemp][o] != NanValue)
							{
								counter += 1;
							}
						}
					}
					float indicator_matrix = float(counter) / ((box_az * 2 + 1) * (box_r * 2 + 1));

					// 计算径向窗口内有效点的百分比
					/*正方向*/
					counter = 0;
					for (int i = 0; i < box_r * 2 + 1; i++)
					{
						if (bin + i < _binnum && inArr[el][az][bin + i] != NanValue)
						{
							counter += 1;
						}
					}
					float radial_positive = float(counter) / (box_r * 2 + 1);

					/*负方向*/
					counter = 0;
					for (int i = 0; i > -box_r * 2 - 1; i--)
					{
						if (bin + i >= 0 && inArr[el][az][bin + i] != NanValue)
						{
							counter += 1;
						}
					}
					float radial_negative = float(counter) / (box_r * 2 + 1);

					/*两个方向*/
					counter = 0;
					for (int i = -box_r; i < box_r + 1; i++)
					{
						if (bin + i >= 0 && bin + i < _binnum && inArr[el][az][bin + i] != NanValue)
						{
							counter += 1;
						}
					}
					float radial_twoway = float(counter) / (box_r * 2 + 1);

					// 计算方位向窗口有效点的百分比
					/*正方向*/
					counter = 0;
					for (int i = 0; i < box_az * 2 + 1; i++)
					{
						int yTemp = (az + i) % _aznum;
						if (inArr[el][yTemp][bin] != NanValue)
						{
							counter += 1;
						}
					}
					float aelmuth_positive = float(counter) / (box_az * 2 + 1);

					// 负方向
					counter = 0;
					for (int i = 0; i > -box_az * 2 - 1; i--)
					{
						int yTemp = (az + i) < 0 ? (az + i) + _aznum : az + i;
						if (inArr[el][yTemp][bin] != NanValue)
						{
							counter += 1;
						}
					}
					float aelmuth_negative = float(counter) / (box_az * 2 + 1);

					/*两边*/
					counter = 0;
					for (int i = -box_az; i < box_az + 1; i++)
					{
						int yTemp = (az + i) < 0 ? (az + i) + _aznum : (az + i) % _aznum;
						if (inArr[el][yTemp][bin] != NanValue)
						{
							counter += 1;
						}
					}
					float aelmuth_twoway = float(counter) / (box_az * 2 + 1);

					//判断是否去除
					if (indicator_matrix <= ratioAll && ((radial_positive <= ratioR &&
						radial_negative <= ratioR && radial_twoway <= ratioR) ||
						(aelmuth_positive <= ratioAz && aelmuth_negative <= ratioAz &&
							aelmuth_twoway <= ratioAz)))
					{
						out_arr[el][az][bin] = NanValue;
					}
				}
			}
		}

	}
	return out_arr;
}