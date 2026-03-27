#include "IO_ReadJson.h"


CReadJson::CReadJson()
{
}

int CReadJson::InitCReadJson(json RadarHardjsonObj)
{
	try
	{
		//波束个数
		this->_beamNum = RadarHardjsonObj["BeamParam"]["beamNum"].get<std::vector<int>>();
		//积累点数-CPI1-窄脉冲
		this->_pulseNarrow1 = RadarHardjsonObj["BeamParam"]["pulseNarrow1"].get<std::vector<int>>();
		//积累点数-CPI2-窄脉冲
		this->_pulseNarrow2 = RadarHardjsonObj["BeamParam"]["pulseNarrow2"].get<std::vector<int>>();
		//积累点数-CPI1-宽脉冲
		this->_pulseWide1 = RadarHardjsonObj["BeamParam"]["pulseWide1"].get<std::vector<int>>();
		//积累点数-CPI2-宽脉冲
		this->_pulseWide2 = RadarHardjsonObj["BeamParam"]["pulseWide2"].get<std::vector<int>>();
		//脉冲宽度-CPI1-窄脉冲
		this->_pulseWidthNarrow1 = RadarHardjsonObj["BeamParam"]["pulseWidthNarrow1"].get<std::vector<int>>();
		//脉冲宽度-CPI2-窄脉冲
		this->_pulseWidthNarrow2 = RadarHardjsonObj["BeamParam"]["pulseWidthNarrow2"].get<std::vector<int>>();
		//脉冲宽度-CPI1-宽脉冲
		this->_pulseWidthWide1 = RadarHardjsonObj["BeamParam"]["pulseWidthWide1"].get<std::vector<int>>();
		//脉冲宽度-CPI2-宽脉冲
		this->_pulseWidthWide2 = RadarHardjsonObj["BeamParam"]["pulseWidthWide2"].get<std::vector<int>>();
		//重复频率-CPI1-窄脉冲
		this->_PRTnarrow1 = RadarHardjsonObj["BeamParam"]["PRTnarrow1"].get<std::vector<float>>();
		//重复频率-CPI2-窄脉冲	
		this->_PRTnarrow2 = RadarHardjsonObj["BeamParam"]["PRTnarrow2"].get<std::vector<float>>();
		//重复频率-CPI1-宽脉冲
		this->_PRTwide1 = RadarHardjsonObj["BeamParam"]["PRTwide1"].get<std::vector<float>>();
		//重复频率-CPI2-宽脉冲
		this->_PRTwide2 = RadarHardjsonObj["BeamParam"]["PRTwide2"].get<std::vector<float>>();
		// 波束宽度
		this->_beamWidth = RadarHardjsonObj["BeamParam"]["beamWidth"].get<std::vector<float>>();
		//仰角间隔
		this->_lerverStep = RadarHardjsonObj["BeamParam"]["AngularResolution"].get<std::vector<float>>();
		//仰角角度
		this->_lerverAngle = RadarHardjsonObj["BeamParam"]["firstElv"].get<std::vector<float>>();
		//窄脉冲有效点数
		this->_narrowValidPoint = RadarHardjsonObj["BeamParam"]["in_out_index"].get<std::vector<int>>();
		//强度偏移量
		this->_dbzOffset = RadarHardjsonObj["BeamParam"]["dbz_Offset"].get<std::vector<float>>();

		/*脉冲宽度*/
		GlobalParam::PulseWidthNarrow1 = _pulseWidthNarrow1;
		GlobalParam::PulseWidthWide1 = _pulseWidthWide1;

		/*积累点数*/
		GlobalParam::PulseNarrow1 = _pulseNarrow1;
		GlobalParam::PulseWide1 = _pulseWide1;

	}
	catch (json::exception& e)
	{
		cout << e.what() << endl;;
	}
	return 0;
}


/// <summary>
/// 修改编辑dataProperty 中的部分成员变量值
/// </summary>
/// <param name="dataProperty"></param>
/// <returns>bool</returns>
bool CReadJson::alterDataProperty()
{
	// 仰角的计算
	int el_num = 0;
	for (int i = 0; i < this->_beamNum.size(); i++)
	{
		el_num += this->_beamNum[i];
	}
	this->_InputElnum = el_num;

	_ElList = this->setElv();

	_NoiseOffectList.resize(2);
	_CalibrateOffectList.resize(2);

	// 各种偏移值的计算
	_NoiseOffectList[0] = this->NoiseOffectNarrowList();
	_NoiseOffectList[1] = this->NoiseOffectWideList();
	_CalibrateOffectList[0] = this->CalibrationOffectListNarrow();
	_CalibrateOffectList[1] = this->CalibrationOffectListWide();
	return true;
}

vector<vector<float>> CReadJson::Impl_CReadJson_Noise()
{
	return _NoiseOffectList;
}

vector<vector<float>> CReadJson::Impl_CReadJson_Calibrate()
{
	return _CalibrateOffectList;
}

vector<int> CReadJson::Impl_CReadJson_BlindPoint()
{
	return setBlindPoint();
}

vector<float> CReadJson::Impl_CReadJson_Elist()
{
	return this->_ElList;
}


vector<float> CReadJson::Impl_CReadJson_PRTnarrow1()
{
	vector<float> Temp_PRTnarrow1;
	for (int i = 0; i < this->_beamNum.size(); i++)
	{
		for (int j = 0; j < this->_beamNum[i]; j++)
		{
			Temp_PRTnarrow1.emplace_back(_PRTnarrow1[i]);
		}
	}
	return Temp_PRTnarrow1;
}

vector<float> CReadJson::Impl_CReadJson_PRTnarrow2()
{
	vector<float> Temp_PRTnarrow2;
	for (int i = 0; i < this->_beamNum.size(); i++)
	{
		for (int j = 0; j < this->_beamNum[i]; j++)
		{
			Temp_PRTnarrow2.emplace_back(_PRTnarrow2[i]);
		}
	}
	return Temp_PRTnarrow2;
}

vector<float> CReadJson::Impl_CReadJson_PRTwide1()
{
	vector<float> Temp_PRTwide1;
	for (int i = 0; i < this->_beamNum.size(); i++)
	{
		for (int j = 0; j < this->_beamNum[i]; j++)
		{
			Temp_PRTwide1.emplace_back(_PRTwide1[i]);
		}
	}
	return Temp_PRTwide1;
}

vector<float> CReadJson::Impl_CReadJson_PRTwide2()
{
	vector<float> Temp_PRTwide2;
	for (int i = 0; i < this->_beamNum.size(); i++)
	{
		for (int j = 0; j < this->_beamNum[i]; j++)
		{
			Temp_PRTwide2.emplace_back(_PRTwide2[i]);
		}
	}
	return Temp_PRTwide2;

}


/// <summary>
/// 计算统计不同仰角层的底噪偏移量
/// </summary>
/// <returns>各仰角层的底噪偏移量数组</returns>
vector<float> CReadJson::NoiseOffectWideList()
{
	float noise_offect = 0.0;									/*当前波位的底噪偏移量*/
	int iter = this->_InputElnum;								/*当前仰角层下标值*/
	vector<float> noise_offect_list(iter, 0);					/*底噪偏移量数组（以仰角层数的形式进行存储）*/
	/*设置标准值*/
	float standard_vlaue = _pulseWide1[_pulseWide1.size() - 1];
	int count_index = 0;
	for (int i = 0; i < this->_beamNum.size(); i++)
	{
		for (int j = 0; j < this->_beamNum[i]; j++)
		{
			noise_offect_list[count_index] = 10 * log10f(this->_pulseWide1[i] / standard_vlaue);
			count_index++;
		}
	}
	return noise_offect_list;
}

/// <summary>
/// 计算统计不同仰角层的底噪偏移量
/// </summary>
/// <returns>各仰角层的底噪偏移量数组</returns>
vector<float> CReadJson::NoiseOffectNarrowList()
{
	float noise_offect = 0.0;									/*当前波位的底噪偏移量*/
	int iter = this->_InputElnum;								/*当前仰角层下标值*/
	vector<float> noise_offect_list(iter, 0);					/*底噪偏移量数组（以仰角层数的形式进行存储）*/
	/*设置标准值*/
	float standard_vlaue = _pulseWide1[_pulseWide1.size() - 1];

	int count_index = 0;
	for (int i = 0; i < this->_beamNum.size(); i++)
	{
		for (int j = 0; j < this->_beamNum[i]; j++)
		{
			noise_offect_list[count_index] = 10 * log10f(this->_pulseNarrow1[i] / standard_vlaue);
			count_index++;
		}
	}
	return noise_offect_list;
}

/// <summary>
///  宽脉冲强度定标偏移
/// </summary>
/// <returns>各仰角层的宽脉冲强度定标偏移量数组</returns>
vector<float> CReadJson::CalibrationOffectListWide()
{
	/*iter：这个名称一般作为迭代器（类似于指针），不能用于变量*/
	int iter = this->_InputElnum;																					/*当前仰角的层数*/
	vector<float> calibration_offect_list(iter, 0);
	float calibration_offect = 0.0f;																		/*当前定标值偏移量*/
	float temp;
	float dbz_offset = 0.0f;																				/*当前强度定标偏移*/

	/*噪声偏移标准*/
	float standard_noise = this->_pulseWide1[0];
	/*定标偏移标准*/
	float standard_dbz = this->_pulseWidthWide1[0];
	int count_index = 0;

	for (int i = 0; i < this->_beamNum.size(); i++)
	{
		dbz_offset = this->_dbzOffset[i];
		calibration_offect = 20 * log10f(this->_pulseWide1[i] / standard_noise) + 10 * log10f(this->_pulseWidthWide1[i] / standard_dbz) + dbz_offset;
		for (int j = 0; j < this->_beamNum[i]; j++)
		{
			calibration_offect_list[count_index] = 0 - calibration_offect;
			count_index++;
		}

	}
	return calibration_offect_list;
}

/// <summary>
/// 窄脉冲强度定标值偏移
/// </summary>
/// <returns>各仰角层的窄脉冲强度定标偏移量数组</returns>
vector<float> CReadJson::CalibrationOffectListNarrow()
{
	int iter = this->_InputElnum;																				/*当前仰角的层数*/
	vector<float> calibration_offect_list(iter, 0);
	float calibration_offect = this->_dbzOffset.back();													/*当前定标值偏移量*/
	float temp;																							/*临时当前定标变量*/
	float dbz_offset = 0.0f;

	/*噪声偏移标准*/
	float standard_noise = this->_pulseWide1[0];
	/*定标偏移标准*/
	float standard_dbz = this->_pulseWidthWide1[0];
	int count_index = 0;

	for (int i = 0; i < this->_beamNum.size(); i++)
	{
		/*定标偏移当前位*/
		dbz_offset = this->_dbzOffset[i];/*当前强度偏移量*/
		calibration_offect = 20 * log10f(this->_pulseNarrow1[i] / standard_noise) + 10 * log10f(this->_pulseWidthNarrow1[i] / standard_dbz) + dbz_offset;
		for (int j = 0; j < this->_beamNum[i]; j++)
		{
			calibration_offect_list[count_index] = 0 - calibration_offect;
			count_index++;
		}

	}
	return calibration_offect_list;
}

/// <summary>
/// 各个仰角层的角度值推算
/// </summary>
/// <returns>各仰角层角度数组</returns>
vector<float> CReadJson::setElv()
{
	vector<float> Elv;
	for (int i = 0; i < this->_beamNum.size(); i++)
	{
		/*获取每一个波位的起始角度*/
		float beg_el = this->_lerverAngle[i];
		for (int j = 0; j < this->_beamNum[i]; j++)
		{
			Elv.push_back(beg_el);
			beg_el += this->_lerverStep[i];
		}
	}
	return Elv;
}


/// <summary>
/// 各个仰角层的窄脉冲点数
/// </summary>
/// <returns>各仰角层的窄脉冲点数</returns>
vector<int> CReadJson::setBlindPoint()
{
	vector<int> BlindPoint;
	for (int i = 0; i < this->_beamNum.size(); i++)
	{
		for (int j = 0; j < this->_beamNum[i]; j++)
		{
			BlindPoint.push_back(this->_narrowValidPoint[i]);
		}
	}
	return BlindPoint;
}
