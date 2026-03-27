#pragma once
#include "../Tools/json.hpp"
#include "../Tools/UtilInclude.h"
#include "../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "./IO_ReadJson.h"
#include "./RadarDPPSConfig.h"

class RadarDPPS
{
public:
	RadarDPPS(json RadarHardJson, json Qcjson);
	
	// 赋值运算符重载
	RadarDPPS& operator=(const RadarDPPS& other) {
		if (this != &other) {
			// 复制 json 成员
			MultieJson = other.MultieJson;

			// 复制基本类型成员
			_BasicNoise = other._BasicNoise;
			Height = other.Height;
			_settingPath = other._settingPath;

			// 复制 vector 成员
			_ElNoise = other._ElNoise;
			_ElNoiseOffset = other._ElNoiseOffset;
			_ElFactorOffset = other._ElFactorOffset;
			_PRTnarrow1 = other._PRTnarrow1;
			_PRTnarrow2 = other._PRTnarrow2;
			_PRTwide1 = other._PRTwide1;
			_PRTwide2 = other._PRTwide2;
			_BlindPoint = other._BlindPoint;
			_Ellist = other._Ellist;
		}
		return *this;
	}

	
	~RadarDPPS();
	vector<vector<vector<float>>> Impl_RadarDPPS_Func(json Qcjson,vector<vector<vector<float>>>& dBZ_Data);
	// 程序接口调用
	vector<vector<vector<float>>> RadarDPPS_OutputSnr(const vector<vector<vector<float>>>& dBZ_Data);


public:

	CReadJson MultieJson;
	int _BasicNoise;//基础噪声
	vector <vector<float>> _ElNoise;//每一层仰角的噪声信息
	vector<vector<float>> _ElNoiseOffset;//每一层仰角对应的噪声补偿信息 0:第一脉宽，1:第二脉宽
	vector<vector<float>> _ElFactorOffset; //每一层仰角对应的定标补偿信息

	vector<float> _PRTnarrow1;		//重复频率-CPI1-窄脉冲
	vector<float> _PRTnarrow2;		//重复频率-CPI2-窄脉冲	
	vector<float> _PRTwide1;			//重复频率-CPI1-宽脉冲
	vector<float> _PRTwide2;			//重复频率-CPI2-宽脉冲
	vector<int> _BlindPoint;
	vector<float> _Ellist;

	string _settingPath;



	// 数据预处理模块初始话全局函数
	int Impl_RadarDPPS_InitGlobal();
	// 噪声统计
	int GetRadarNoise(vector<vector<vector<float>>>& dBZ_Data);

	int SinglePulseNoiseOffset(vector<vector<vector<float>>>& dBZ_Data,int KZflag);
	int SinglePulseSnrOffset(vector<vector<vector<float>>>& dBZ_Data, int KZflag);

	// init 初始化 噪声补偿、定标补偿 脉冲重复频率
	int InitBeamParamMessage();

	int IntiBeamcalibration();

	// 针对于噪声偏移，将对数据本身加上对应补偿值，每一个波位对应的取点数可能不一致
	int PNoiseOffset();

	int Height = 18;
};