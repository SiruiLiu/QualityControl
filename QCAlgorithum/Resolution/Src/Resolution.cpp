#include "Resolution.h"

bool signcheck(float a, float b) 
{
	return (a * b >= 0);
}

// 获取新方位在原始方位角列表中的位置信息
// 返回其左右方位数、左右方位对应下标
std::tuple<int, float, int, float>  Resolution::get_az_index(vector<float>& srcAzList, float dstAzValue)
{
	if (srcAzList.empty() || dstAzValue < 0)
		return std::make_tuple(-1, 0.0f, -1, 0.0f);;
	float leftValue, rightValue;
	int left, right;
	std::pair<float, int> result1 = FindLargestElement(srcAzList, dstAzValue);
	if (result1.second < 0)
	{
		auto maxElement = std::max_element(srcAzList.begin(), srcAzList.end());
		float maxValue = *maxElement;
		left = std::distance(srcAzList.begin(), maxElement);
		leftValue = maxValue;
	}
	else
	{
		left = result1.second;
		leftValue = result1.first;
	}
	std::pair<float, int> result2 = FindSmallestElement(srcAzList, dstAzValue);
	if (result2.second < 0)
	{
		auto minElement = std::min_element(srcAzList.begin(), srcAzList.end());
		float minValue = *minElement;
		right = std::distance(srcAzList.begin(), minElement);
		rightValue = minValue;
	}
	else
	{
		right = result2.second;
		rightValue = result2.first;
	}
	return std::make_tuple(left, leftValue, right, rightValue);
}

// 根据权重计算差值结果
float Resolution::calculate_weight(float leftValue, float leftDistance, float rightValue, float rightDistance, float step)
{
	float leftWeight = rightDistance;
	float rightWeight = leftDistance;
	if (EqualFloat(leftValue, NanValue) || leftDistance > step)
	{
		leftWeight = 0;
	}

	if (EqualFloat(rightValue, NanValue) || rightDistance > step)
	{
		rightWeight = 0;
	}
	float totalWeight = leftWeight + rightWeight;
	float leftDataV = leftValue * leftWeight / totalWeight;
	float rightDataV = rightValue * rightWeight / totalWeight;
	return 	leftDataV + rightDataV;
}

/// <summary>
/// 修改径向值
/// </summary>
/// <param name="originalData">原始数据</param>
/// <param name="newdata">修改后数据</param>
/// <param name="elIndex">仰角下标</param>
/// <param name="azIndex">方位角下标</param>
/// <param name="rangeNum">径向距离库数</param>
/// <param name="lAzIdx">左值下标</param>
/// <param name="rAzIdx">右值下标</param>
/// <param name="lDistance">左值与差值之间距离</param>
/// <param name="rDistance">右值与差值之间距离</param>
/// <param name="step">步长限制</param>
void Resolution::changeRadialData(Vec3D<float>::Type& originalData, Vec3D<float>::Type& newdata, int elIndex, int azIndex, int rangeNum, int lAzIdx, int rAzIdx, float lDistance, float rDistance, float step)
{
	if (IsVec3Empty(originalData))
		return;
	for (int bin = 0; bin < rangeNum; ++bin)
	{
		float leftValue = originalData[elIndex][lAzIdx][bin];
		float rightValue = originalData[elIndex][rAzIdx][bin];
		if ((EqualFloat(leftValue, NanValue) || lDistance > step) && (EqualFloat(rightValue, NanValue) || rDistance > step))
		{
			newdata[elIndex][azIndex][bin] = NanValue;
			continue;
		}
		newdata[elIndex][azIndex][bin] = calculate_weight(leftValue, lDistance, rightValue, rDistance, step);
	}
}

//修改速度与phidp的径向数据
void Resolution::changeRadialData_VelOrDp(Vec3D<float>::Type& originalData, Vec3D<float>::Type& newdata, int elIndex, int azIndex, int rangeNum, int lAzIdx, int rAzIdx, float lDistance, float rDistance, float step, float param)
{
	if (IsVec3Empty(originalData))
		return;
	for (int bin = 0; bin < rangeNum; ++bin)
	{
		float leftV = originalData[elIndex][lAzIdx][bin];
		float rightV = originalData[elIndex][rAzIdx][bin];
		bool bLeft = EqualFloat(leftV, NanValue) || lDistance > step;
		bool bRight = EqualFloat(rightV, NanValue) || rDistance > step;
		if (bLeft && bRight)
		{
			newdata[elIndex][azIndex][bin] = NanValue;
			continue;
		}

		double leftValue = leftV * PI / param;
		double rightValue = rightV * PI / param;
		std::complex<double> left_complex{ 0, leftValue };
		std::complex<double> right_complex{ 0, rightValue };

		float leftWeight = rDistance;
		float rightWeight = lDistance;
		if (bLeft)
		{
			leftWeight = 0;
		}
		if (bRight)
		{
			rightWeight = 0;
		}
		float totalWeight = leftWeight + rightWeight;
		std::complex<double> result_complex = double(leftWeight/ totalWeight) * std::exp(left_complex) + double(rightWeight / totalWeight) * std::exp(right_complex);
		double result = std::arg(result_complex);
		newdata[elIndex][azIndex][bin] = result * param / PI;
	}
}

void Resolution::changeRadialData_Vel(Vec3D<float>::Type& originalData, Vec3D<float>::Type& newdata, int elIndex, int azIndex, int rangeNum, int lAzIdx, int rAzIdx, float lDistance, float rDistance, float param)
{
	if (IsVec3Empty(originalData))
		return;
	for (int bin = 0; bin < rangeNum; ++bin)
	{
		float leftV = originalData[elIndex][lAzIdx][bin];
		float rightV = originalData[elIndex][rAzIdx][bin];
		bool bLeft = EqualFloat(leftV, NanValue) ;
		bool bRight = EqualFloat(rightV, NanValue);
		if (bLeft || bRight)
		{
			if(bLeft)
				newdata[elIndex][azIndex][bin] = rightV;
			else
				newdata[elIndex][azIndex][bin] = leftV;
		}
		else
		{
			float leftWeight = rDistance;
			float rightWeight = lDistance;
			float totalWeight = leftWeight + rightWeight;
			if (std::fabs(leftV - rightV) < param or signcheck(leftV, rightV))
			{
				newdata[elIndex][azIndex][bin] = (leftV * leftWeight + rightV * rightWeight) / totalWeight;
			}
			else
			{
				double leftValue = leftV * PI / param;
				double rightValue = rightV * PI / param;
				std::complex<double> left_complex{ 0, leftValue };
				std::complex<double> right_complex{ 0, rightValue };

				std::complex<double> result_complex = double(leftWeight / totalWeight) * std::exp(left_complex) + double(rightWeight / totalWeight) * std::exp(right_complex);
				double result = std::arg(result_complex);
				newdata[elIndex][azIndex][bin] = result * param / PI;
			}
		}
	}
}

Resolution::Resolution(int el, int az, int bin, json& param)
{
	_elNum = el;
	_azNum = az;
	_binNum = bin;
	if (param.contains("value"))
		_newResolution = param["value"];
	if (param.contains("stepThreshold"))
		_step = param["stepThreshold"];
	if (param.contains("vel_sth"))
		_vel_sth = param["vel_sth"];
}

// 分辨率升高

/// <summary>
/// 
/// </summary>
/// <param name="srcResolution">原分辨率</param>
/// <param name="srcData">雷达各参量数据</param>
/// <param name="el_azList">方位角列表</param>
/// <param name="newResolution">新分辨率</param>
/// <param name="resThreshold">步长</param>
void Resolution::RiseResolution(float srcResolution, SVariableData& srcData, std::vector<std::vector<float>>& el_azList, float newResolution, float resThreshold)
{
	// 差异判断
	if (EqualFloat(srcResolution, newResolution))
		return;
	// 根据新分辨率生成新方位角数组
	vector<float> newAzList;
	float azNum = 360.0 / newResolution;
	// 存储新的方位角度信息
	for (float i = 0.0; i < 360.0; i += newResolution)
	{
		newAzList.emplace_back(i);
	}
	SVariableData newData;
	// 初始化方位发生变化后，各参量数据维度信息
	initializeDataDimension(newData, _elNum, newAzList.size(), _binNum);
	vector<float> srcAzList = el_azList[0];
	resThreshold = EqualFloat(resThreshold, 0.0f) ? srcResolution : resThreshold;
#pragma omp parallel for
	for (int el = 0; el < _elNum; el++)
	{
		// 计算最大不模糊速度(22.7)
		float Vmax = 3 * 1.0 / (4 * GlobalParam::PRTwide1List[el] * MicrosecondToSeconds * 94);
		for (int az = 0; az < newAzList.size(); az++)
		{
			// 左右相邻方位的下标与数值
			auto [lAzIndex, leftValue, rAzIndex, rightValue] = get_az_index(srcAzList, newAzList[az]);
			// 距离 [left ——> dst] 与 [dst ——> right]
			float rightDistance = GetDeltaValue<float>(newAzList[az], rightValue);
			float leftDistance = GetDeltaValue<float>(leftValue, newAzList[az]);

			// 对各参量进行插值
			changeRadialData(srcData.arrDbz, newData.arrDbz, el, az, _binNum, lAzIndex, rAzIndex, leftDistance, rightDistance, resThreshold);
			changeRadialData(srcData.arrDbzV, newData.arrDbzV, el, az, _binNum, lAzIndex, rAzIndex, leftDistance, rightDistance, resThreshold);
			// 速度与phidp要进行复数阈计算
			//changeRadialData_VelOrDp(srcData.arrVel, newData.arrVel, el, az, _binNum, lAzIndex, rAzIndex, leftDistance, rightDistance, resThreshold, Vmax);
			changeRadialData_Vel(srcData.arrVel, newData.arrVel, el, az, _binNum, lAzIndex, rAzIndex, leftDistance, rightDistance, Vmax);
			changeRadialData(srcData.arrVelV, newData.arrVelV, el, az, _binNum, lAzIndex, rAzIndex, leftDistance, rightDistance, resThreshold);
			changeRadialData(srcData.arrWid, newData.arrWid, el, az, _binNum, lAzIndex, rAzIndex, leftDistance, rightDistance, resThreshold);
			changeRadialData(srcData.arrWidV, newData.arrWidV, el, az, _binNum, lAzIndex, rAzIndex, leftDistance, rightDistance, resThreshold);
			changeRadialData(srcData.arrCc, newData.arrCc, el, az, _binNum, lAzIndex, rAzIndex, leftDistance, rightDistance, resThreshold);
			changeRadialData(srcData.arrZdr, newData.arrZdr, el, az, _binNum, lAzIndex, rAzIndex, leftDistance, rightDistance, resThreshold);
			changeRadialData_VelOrDp(srcData.arrDp, newData.arrDp, el, az, _binNum, lAzIndex, rAzIndex, leftDistance, rightDistance, resThreshold, 180);
			changeRadialData(srcData.arrKdp, newData.arrKdp, el, az, _binNum, lAzIndex, rAzIndex, leftDistance, rightDistance, resThreshold);
			changeRadialData(srcData.arrSnr, newData.arrSnr, el, az, _binNum, lAzIndex, rAzIndex, leftDistance, rightDistance, resThreshold);
			changeRadialData(srcData.arrDbt, newData.arrDbt, el, az, _binNum, lAzIndex, rAzIndex, leftDistance, rightDistance, resThreshold);
		}
	}
	// 回写方位角列表信息
	for (auto& azVec : el_azList)
	{
		azVec = newAzList;
	}
	srcData = newData;
}

// 分辨率降低

/// <summary>
/// 
/// </summary>
/// <param name="srcResolution">原分辨率</param>
/// <param name="srcData">雷达各参量数据</param>
/// <param name="el_azList">方位角列表</param>
/// <param name="newResolution">新分辨率</param>
void Resolution::ReduceResolution(float srcResolution, SVariableData& srcData, std::vector<std::vector<float>>& el_azList, float newResolution)
{
	std::vector<float> srcAzList = el_azList[0];

	if (EqualFloat(srcResolution, newResolution))
	{
		std::cout << "Resolution not change" << std::endl;
		return;
	}
	if (srcResolution > newResolution)
	{
		srcResolution = srcResolution + newResolution;
		newResolution = srcResolution - newResolution;
		srcResolution = srcResolution - newResolution;
	}
	float azNum = 360.0 / newResolution;
	std::vector<float> newAzList;
	// 存储新的方位角度信息
	for (float i = 0.0; i < 360.0; i += newResolution)
	{
		newAzList.emplace_back(i);
	}
	std::vector<std::vector<int>> azIndexData; // 存放找到的各方位角差值所在方位角下标
	// 获取新分辨率所涵盖的区间内方位角个数【可获得其下标】
	for (int az = 0; az < newAzList.size(); ++az)
	{
		std::vector<int> tempIndexVec = get_az_index_list(srcAzList, newAzList[az], newResolution / 2);
		azIndexData.emplace_back(tempIndexVec);
	}
	// 根据下标获取对应数值，求均值，作为新方位上数据
	SVariableData newData;
	initializeDataDimension(newData, _elNum, newAzList.size(), _binNum);
//#pragma omp parallel for
	for (int el = 0; el < _elNum; ++el)
	{
		float Vmax = 3 * 1.0 / (4 * GlobalParam::PRTwide1List[el] * MicrosecondToSeconds * 94) / 2;
		for (int az = 0; az < newAzList.size(); ++az)
		{
			newData.arrDbz[el][az] = calc_bin_data(azIndexData[az], srcData.arrDbz, el, _binNum);
			newData.arrDbzV[el][az] = calc_bin_data(azIndexData[az], srcData.arrDbzV, el, _binNum);
			newData.arrWid[el][az] = calc_bin_data(azIndexData[az], srcData.arrWid, el, _binNum);
			newData.arrWidV[el][az] = calc_bin_data(azIndexData[az], srcData.arrWidV, el, _binNum);
			newData.arrVel[el][az] = calc_bin_data_VelOrDp(azIndexData[az], srcData.arrVel, el, _binNum, 2 * Vmax);
			newData.arrVelV[el][az] = calc_bin_data(azIndexData[az], srcData.arrVelV, el, _binNum);
			newData.arrZdr[el][az] = calc_bin_data(azIndexData[az], srcData.arrZdr, el, _binNum);
			newData.arrDp[el][az] = calc_bin_data_VelOrDp(azIndexData[az], srcData.arrDp, el, _binNum, 180);
			newData.arrKdp[el][az] = calc_bin_data(azIndexData[az], srcData.arrKdp, el, _binNum);
			newData.arrSnr[el][az] = calc_bin_data(azIndexData[az], srcData.arrSnr, el, _binNum);
			newData.arrDbt[el][az] = calc_bin_data(azIndexData[az], srcData.arrDbt, el, _binNum);
			newData.arrCc[el][az] = calc_bin_data(azIndexData[az], srcData.arrCc, el, _binNum);
		}
	}

	for (auto& azVec : el_azList)
	{
		azVec = newAzList;
	}
	srcData = newData;
}

// 获取其范围当所包含的所有方位角对应源数据信息， 取均值
std::vector<float> Resolution::calc_bin_data(std::vector<int>& indexVec, Vec3D<float>::Type& srcData, int curEl, int MaxRange)
{
	if (indexVec.empty())
		return std::vector<float>();
	int size = indexVec.size();
	std::vector<float> binData(MaxRange, NanValue);
	std::vector<int> binDataCnt(MaxRange, 0);
	for (int index = 0; index < size; ++index)
	{
		vector<float> tempBin = srcData[curEl][indexVec[index]];
		for (int i = 0; i < tempBin.size(); ++i)
		{
			if (!EqualFloat(tempBin[i], NanValue))
			{
				binData[i] = EqualFloat(binData[i], NanValue) ? tempBin[i] : binData[i] + tempBin[i];
				++binDataCnt[i];
			}

		}
	}
	for (int i = 0, j = 0; i < binData.size() && j < binDataCnt.size(); ++i, ++j)
	{
		if (!EqualFloat(binData[i], NanValue) && binDataCnt[j] != 0)
			binData[i] /= binDataCnt[j];
		else
			binData[i] = NanValue;
	}
	/*std::transform(binData.begin(), binData.end(), binData.begin(), binDataCnt.begin(), [size](float value, int count) {
		if (!EqualFloat(value, NanValue) && count != 0)
			return value / count;
		else
			return NanValue;
		});*/
	return binData;
}

std::vector<float> Resolution::calc_bin_data_VelOrDp(std::vector<int>& indexVec, Vec3D<float>::Type& srcData, int curEl, int MaxRange, float param)
{
	if (indexVec.empty())
		return std::vector<float>();
	int size = indexVec.size();
	std::vector<float> binData(MaxRange, NanValue);
	std::vector<std::complex<double>> binData_complex(MaxRange, std::complex<double>(NanValue, NanValue));
	for (int index = 0; index < size; ++index)
	{
		vector<float> tempBin = srcData[curEl][indexVec[index]];
		for (int i = 0; i < tempBin.size(); ++i)
		{
			float temp = tempBin[i];
			if (!EqualFloat(temp, NanValue))
			{
				float tempV = temp * PI / param;
				std::complex<double> temp_complex{ 0, tempV };
				if (EqualFloat(binData_complex[i].real(), NanValue) && EqualFloat(binData_complex[i].imag(), NanValue))
				{
					binData_complex[i] = std::exp(temp_complex);
				}
				else
				{
					binData_complex[i] = (binData_complex[i]) + std::exp(temp_complex);
				}
			}

		}
	}
	for (int i = 0; i < binData_complex.size(); ++i)
	{
		if (
			EqualFloat(binData_complex[i].real(), NanValue) &&  
			EqualFloat(binData_complex[i].imag(), NanValue)
			)
		{
			binData[i] = NanValue;
		}
		else
		{
			double result = std::arg(binData_complex[i]);
			result = result * param / PI;
			binData[i] = result;
		}
	}
	return binData;
	//std::transform(binData.begin(), binData.end(), binData.begin(), [size](float value) {
	//	if (!EqualFloat(value, NanValue))
	//	{
	//		return value / size;
	//	}
	//	else
	//		return NanValue;
	//	});
	//return binData;
}


// 获取其左右指定步长范围内所能找到方位，返回其下标
std::vector<int> Resolution::get_az_index_list(std::vector<float>& azList, float azAngle, float step)
{
	if (step <= 0 || azList.empty())
	{
		std::cout << "get_az_index param error, please check!" << std::endl;
		return std::vector<int>();
	}
	std::vector<int> result;
	for (int az = 0; az < azList.size(); az++)
	{
		float delta1 = GetDeltaValue(azList[az], azAngle);
		float delta2 = GetDeltaValue(azAngle, azList[az]);
		if (abs(delta1) <= step)
		{
			result.push_back(az);
			//std::cout << "angle:" << azAngle << "； index:" << az << "； index value:" << azList[az] << " ";
		}
		else
		{
			float delta2 = GetDeltaValue(azAngle, azList[az]);
			if (abs(delta2) <= step)
			{
				result.push_back(az);
				//std::cout << "angle:" << azAngle << "； index:" << az << "； index value:" << azList[az] << " ";
			}
		}
	}
	return result;
}

void Resolution::initializeDataDimension(SVariableData& data, int el, int az, int range)
{
	InitVec3WithDefaultValue(data.arrDbz, el, az, range, NanValue);
	InitVec3WithDefaultValue(data.arrDbzV, el, az, range, NanValue);
	InitVec3WithDefaultValue(data.arrVel, el, az, range, NanValue);
	InitVec3WithDefaultValue(data.arrVelV, el, az, range, NanValue);
	InitVec3WithDefaultValue(data.arrWid, el, az, range, NanValue);
	InitVec3WithDefaultValue(data.arrWidV, el, az, range, NanValue);
	InitVec3WithDefaultValue(data.arrZdr, el, az, range, NanValue);
	InitVec3WithDefaultValue(data.arrDp, el, az, range, NanValue);
	InitVec3WithDefaultValue(data.arrKdp, el, az, range, NanValue);
	InitVec3WithDefaultValue(data.arrSnr, el, az, range, NanValue);
	InitVec3WithDefaultValue(data.arrDbt, el, az, range, NanValue);
	InitVec3WithDefaultValue(data.arrCc, el, az, range, NanValue);
}
