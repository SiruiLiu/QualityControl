#include "./RadarDPPS.h"
#include "../ReadWriteRadarData/ReadRadarData/Src/ReadRadar.h"
#include <fstream>
#include <filesystem>


// 双脉宽模式下仅需要传输一个参数即可
RadarDPPS::RadarDPPS(json RadarHardJson, json Qcjson)
{
	// 获取开关 + 文件
	string settingPath = Qcjson["isCorrection"]["settingPath"];
	if (ACCESS(settingPath.c_str(), 0) == -1) { LOGERROR("[FilePath] --  settingPath {:s} No exits !", settingPath); exit(-1); };
	this->_settingPath = std::filesystem::u8path(settingPath).string();
	GlobalParam::BasicFactor = Qcjson["isCalibrate"]["isCalibrate_01"]["factor"];
	//初始化波位参数信息
	MultieJson.InitCReadJson(RadarHardJson);
	// 初始话波位参数信息
	InitBeamParamMessage();
	// 初始化波位补偿信息
	IntiBeamcalibration();
	/*初始化全局变量*/
	Impl_RadarDPPS_InitGlobal();

	/*异常判断*/
	int Telnum = RadarData::get_iEl();
	if (MultieJson._InputElnum != Telnum)
	{
		LOGERROR("[Inside] --  BeamNum != Elnum, Beam Parm = {:d},Elnum = {:d}", MultieJson._InputElnum, Telnum);
		exit(-1);
	}
	/*获取噪声高度信息*/
	auto it = Qcjson["isNoiseRemove"].find("Height");
	if (it != Qcjson["isNoiseRemove"].end())
	{
		this->Height = Qcjson["isNoiseRemove"]["Height"];
	}
}

RadarDPPS::~RadarDPPS()
{
}


#if 0
vector<vector<vector<float>>> RadarDPPS::Impl_RadarDPPS_Func(json Qcjson, vector<vector<vector<float>>>& dBZ_Data)
{
	/*先计算窄脉冲点数*/
	int sumT = accumulate(_BlindPoint.begin(), _BlindPoint.end(), 0);
	if (sumT > 0)
	{
		/*双脉宽*/
		GetRadarNoise(dBZ_Data);
		PNoiseOffset();
		// TODO 缺少通过PRF计算最大不模糊速度、最大不模糊距离

	}
	else
	{
		SinglePulseNoiseOffset(dBZ_Data);
		GetRadarNoise(dBZ_Data);
		PNoiseOffset();
		SinglePulseSnrOffset(dBZ_Data);
		// TODO 缺少通过PRF计算最大不模糊速度、最大不模糊距离
	}
	return RadarDPPS_OutputSnr(dBZ_Data);
}
#endif


vector<vector<vector<float>>> RadarDPPS::Impl_RadarDPPS_Func(json Qcjson, vector<vector<vector<float>>>& dBZ_Data)
{
	/*先计算窄脉冲点数*/
	int sumT = accumulate(_BlindPoint.begin(), _BlindPoint.end(), 0);
	SinglePulseNoiseOffset(dBZ_Data, sumT);
	GetRadarNoise(dBZ_Data);
	PNoiseOffset();
	SinglePulseSnrOffset(dBZ_Data, sumT);
	return RadarDPPS_OutputSnr(dBZ_Data);
}


vector<vector<vector<float>>> RadarDPPS::RadarDPPS_OutputSnr(const vector<vector<vector<float>>>& dBZ_Data)
{
	vector<vector<vector<float>>> SnrData = dBZ_Data;
	int elnum = dBZ_Data.size();
	int aznum = dBZ_Data[0].size();
	for (int el = 0; el < elnum; el++)
	{
		for (int az = 0; az < aznum; az++)
		{
			for (int bin = 0; bin < dBZ_Data[el][0].size(); bin++)
			{
				int Tempindex = bin < _BlindPoint[el] ? 0 : 1;
				SnrData[el][az][bin] = dBZ_Data[el][az][bin] - _ElNoise[Tempindex][el];
				if (SnrData[el][az][bin] < 0)
					SnrData[el][az][bin] = NanValue;
			}
		}
	}
	return SnrData;
}

int RadarDPPS::Impl_RadarDPPS_InitGlobal()
{

	GlobalParam::inOutIndexList = _BlindPoint;
	GlobalParam::FactorList = _ElFactorOffset;

	GlobalParam::PRTnarrow1List = _PRTnarrow1;
	GlobalParam::PRTwide1List = _PRTwide1;
	GlobalParam::PRTnarrow2List = _PRTnarrow2;
	GlobalParam::PRTwide2List = _PRTwide2;

	GlobalParam::ZdrCalibrationList.resize(_PRTnarrow1.size());
	GlobalParam::PhidpInitList.resize(_PRTnarrow1.size());


	GlobalParam::VelMaxAll["PRTnarrow1"].resize(_PRTnarrow1.size());
	GlobalParam::VelMaxAll["PRTwide1"].resize(_PRTnarrow1.size());
	GlobalParam::VelMaxAll["PRTnarrow2"].resize(_PRTnarrow1.size());
	GlobalParam::VelMaxAll["PRTwide2"].resize(_PRTnarrow1.size());
	/*计算最大不模糊速度*/
	for (int i = 0; i < _PRTnarrow1.size(); i++)
	{
		GlobalParam::VelMaxAll["PRTnarrow1"][i] = 3 * 1.0 / (4 * _PRTnarrow1[i] * 0.000001 * 94);
		GlobalParam::VelMaxAll["PRTwide1"][i] = 3 * 1.0 / (4 * _PRTwide1[i] * 0.000001 * 94);
		GlobalParam::VelMaxAll["PRTnarrow2"][i] = 3 * 1.0 / (4 * _PRTnarrow2[i] * 0.000001 * 94);
		GlobalParam::VelMaxAll["PRTwide2"][i] = 3 * 1.0 / (4 * _PRTwide2[i] * 0.000001 * 94);
	}

	GlobalParam::NoiseList.clear();
	GlobalParam::NoiseList.resize(2);
	GlobalParam::NoiseList[0].resize(_Ellist.size(), 0);
	GlobalParam::NoiseList[1].resize(_Ellist.size(), 0);



	// 获取最大不模糊速度，每个点的最大不模糊速度
	vector<int> velLabel = RadarData::get_cite_velLabel();
	int elnum = RadarData::get_iEl(), aznum = RadarData::get_iAz(), binnum = RadarData::get_iRange();
	GlobalParam::GlobalVMAX = vector<vector<vector<float>>>(elnum, vector<vector<float>>(aznum, vector<float>(binnum, 0)));
#pragma omp parallel for
	for (int i = 0; i < elnum; i++)
	{
		for (int j = 0; j < aznum; j++)
		{
			int Label = velLabel[j];
			for (int k = 0; k < binnum; k++)
			{
				if (k < GlobalParam::inOutIndexList[i] and Label == 1)
				{
					GlobalParam::GlobalVMAX[i][j][k] = GlobalParam::VelMaxAll["PRTnarrow1"][i];
				}
				else if (k >= GlobalParam::inOutIndexList[i] and Label == 1)
				{
					GlobalParam::GlobalVMAX[i][j][k] = GlobalParam::VelMaxAll["PRTwide1"][i];
				}
				else if (k < GlobalParam::inOutIndexList[i] and Label == 2)
				{
					GlobalParam::GlobalVMAX[i][j][k] = GlobalParam::VelMaxAll["PRTnarrow2"][i];
				}
				else if (k >= GlobalParam::inOutIndexList[i] and Label == 2)
				{
					GlobalParam::GlobalVMAX[i][j][k] = GlobalParam::VelMaxAll["PRTwide2"][i];
				}
			}
		}
	}
	return 0;
}

int RadarDPPS::SinglePulseNoiseOffset(vector<vector<vector<float>>>& dBZ_Data,int KZflag)
{
	/*噪声补偿*/
	int elnum = dBZ_Data.size();
	int aznum = dBZ_Data[0].size();
	if (KZflag > 0)
	{
		for (int el = 0; el < elnum; el++)
		{
			for (int az = 0; az < aznum; az++)
			{
				for (int bin = 0; bin < Z_NoiseOffsetConfig.size(); bin++)
				{
					dBZ_Data[el][az][bin] = dBZ_Data[el][az][bin] + Z_NoiseOffsetConfig[bin];
				}
			}
		}
	}
	else if (KZflag == 0)
	{
		for (int el = 0; el < elnum; el++)
		{
			for (int az = 0; az < aznum; az++)
			{
				for (int bin = 0; bin < NoiseOffsetConfig.size(); bin++)
				{
					dBZ_Data[el][az][bin] = dBZ_Data[el][az][bin] + NoiseOffsetConfig[bin];
				}
			}
		}
	}
	
	return 0;
}

int RadarDPPS::SinglePulseSnrOffset(vector<vector<vector<float>>>& dBZ_Data, int KZflag)
{
	/*snr补偿*/
	int elnum = dBZ_Data.size();
	int aznum = dBZ_Data[0].size();

	if (KZflag > 0)
	{
		for (int el = 0; el < elnum; el++)
		{
			for (int az = 0; az < aznum; az++)
			{
				for (int bin = 0; bin < Z_SnrOffsetConfig.size(); bin++)
				{
					int Tempindex = bin < _BlindPoint[el] ? 0 : 1;
					if (dBZ_Data[el][az][bin] >= _ElNoise[Tempindex][el])
					{
						dBZ_Data[el][az][bin] = dBZ_Data[el][az][bin] + Z_SnrOffsetConfig[bin];
					}
				}
			}
		}
	}
	else if (KZflag == 0)
	{
		for (int el = 0; el < elnum; el++)
		{
			for (int az = 0; az < aznum; az++)
			{
				for (int bin = 0; bin < SnrOffsetConfig.size(); bin++)
				{
					int Tempindex = bin < _BlindPoint[el] ? 0 : 1;
					if (dBZ_Data[el][az][bin] >= _ElNoise[Tempindex][el])
					{
						dBZ_Data[el][az][bin] = dBZ_Data[el][az][bin] + SnrOffsetConfig[bin];
					}
				}
			}
		}
	}

	return 0;
}

int RadarDPPS::InitBeamParamMessage()
{
	// 数据处理总流程
	MultieJson.alterDataProperty();
	// 获取每一层仰角对应的噪声补偿信息
	_ElNoiseOffset = MultieJson.Impl_CReadJson_Noise();
	// 获取每一层仰角对应的定标补偿信息
	_ElFactorOffset = MultieJson.Impl_CReadJson_Calibrate();
	// 窄脉冲取点数
	_BlindPoint = MultieJson.Impl_CReadJson_BlindPoint();
	// 获取仰角角度信息
	_Ellist = MultieJson.Impl_CReadJson_Elist();

	_PRTnarrow1 = MultieJson.Impl_CReadJson_PRTnarrow1();
	_PRTnarrow2 = MultieJson.Impl_CReadJson_PRTnarrow2();
	_PRTwide1 = MultieJson.Impl_CReadJson_PRTwide1();
	_PRTwide2 = MultieJson.Impl_CReadJson_PRTwide2();

	return 0;
}

int RadarDPPS::IntiBeamcalibration()
{
	ifstream settingFile(_settingPath);
	if (!settingFile.is_open())
	{
		throw std::runtime_error("Failed to open the configuration file: " + _settingPath);
	}

	vector<float> setDbz(128, 0);
	vector<float> setZdr(128, 0);
	vector<float> setCc(128, 0);
	vector<float> setDp(128, 0);
	std::string header;
	std::getline(settingFile, header);
	int index = 0;
	std::string line;
	while (std::getline(settingFile, line))
	{
		std::vector<std::string> values;
		StringOperation::SplitString(line, values, ",");
		setDbz[index] = std::stof(values[0]);
		setZdr[index] = std::stof(values[1]);
		setCc[index] = std::stof(values[2]);
		setDp[index] = std::stof(values[3]);
		index++;
	}
	settingFile.close();

	GlobalParam::DbzCalibrationList = setDbz;
	GlobalParam::ZdrCalibrationList = setZdr;
	GlobalParam::CcCalibrationList = setCc;
	GlobalParam::PhidpInitList = setDp;

	return 0;
}

// 获取每一层仰角对应的噪声信息
int RadarDPPS::PNoiseOffset()
{
	int elnum = _ElNoiseOffset[0].size();
	_ElNoise.resize(2);
	_ElNoise[0].resize(elnum);
	_ElNoise[1].resize(elnum);
	for (int index = 0; index < _ElNoise.size(); index++)
	{
		for (int el = 0; el < elnum; el++)
		{
			_ElNoise[index][el] = _ElNoiseOffset[index][el] + this->_BasicNoise;
		}
	}
	// 我可以在对全局的噪声进行初始化
	GlobalParam::NoiseList = _ElNoise;
	return 0;
}

int RadarDPPS::GetRadarNoise(vector<vector<vector<float>>>& dBZ_Data)
{
	/*每一层仰角的方位个数一致，只是会存在不同仰角不同探测点数不一致的问题*/
	int elnum = dBZ_Data.size();
	int aznum = dBZ_Data[0].size();
	vector<int> arr_outer;

	vector<int> del_rangeList = RadarData::get_el_rangeList();
	int binnum = del_rangeList[del_rangeList.size() - 1];
	//仰角数据
	auto& elV = RadarData::get_cite_elList();

	for (int az = 0; az < aznum; ++az)
	{
		for (int bin = binnum - 300; bin < binnum; ++bin)
		{
			// 噪声统计，按道理，统计噪声时应该是满数据，如果统计不到，则认为该数据存在问题
			if (dBZ_Data[elnum - 1][az][bin] != NanValue)
				arr_outer.push_back(dBZ_Data[elnum - 1][az][bin]);
		}
	}

	if (arr_outer.size() == 0)
	{
		for (int el = 0; el < elnum; ++el)
		{
			for (int j = 0; j < aznum; j++)
			{
				for (int bin = 0; bin < binnum; ++bin)
				{
					if (sin(elV[el] / 180.0 * PI) * bin * 0.03 > this->Height)
					{
						if (dBZ_Data[el][j][bin] != NanValue)
							arr_outer.push_back(dBZ_Data[el][j][bin]);
					}
				}
			}
		}
	}
	if (arr_outer.size() == 0)
	{
		_BasicNoise = -9999;
		LOGERROR("[Inside] --  No noise information was collected !!!  Current altitude is {:d}(km),Down or Up altitude ", this->Height);
		return -1;
	}
	sort(arr_outer.begin(), arr_outer.end());
	_BasicNoise = arr_outer[int(arr_outer.size() * 0.5)];
	GlobalParam::BasicNoise = _BasicNoise;
	LOGINFO("[Inside] --  Radar Noise is {:d}", _BasicNoise);
	if (_BasicNoise > 100)
	{
		LOGERROR("[Inside] --  Radar Noise is {:d},error!!!", _BasicNoise);
		return -1;
	}
	arr_outer.clear();
	return 0;
}
