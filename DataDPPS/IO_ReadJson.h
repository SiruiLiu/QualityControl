#pragma once
#include "../Tools/json.hpp"
#include "../Tools/UtilInclude.h"
#include "../GlobalVariable/RadarSingleton.h"
using namespace std;
using json = nlohmann::json;

class CReadJson
{
public:
	CReadJson();
	int InitCReadJson(json RadarHardjsonObj);
	bool alterDataProperty();
	int _InputElnum = 0;

public:
	vector<vector<float>> Impl_CReadJson_Noise();
	vector<vector<float>> Impl_CReadJson_Calibrate();
	vector<int> Impl_CReadJson_BlindPoint();
	vector<float> Impl_CReadJson_Elist();

	vector<float> Impl_CReadJson_PRTnarrow1();
	vector<float> Impl_CReadJson_PRTnarrow2();
	vector<float> Impl_CReadJson_PRTwide1();
	vector<float> Impl_CReadJson_PRTwide2();

private:
	vector<float> NoiseOffectWideList();
	vector<float> NoiseOffectNarrowList();
	vector<float> CalibrationOffectListWide();
	vector<float> CalibrationOffectListNarrow();
	vector<float> setElv();
	vector<int> setBlindPoint();

	
private:
	vector<vector<float>> _NoiseOffectList;				//宽窄噪声脉冲偏移量
	vector<vector<float>> _CalibrateOffectList;			//宽窄定标脉冲偏移量


private:
	int _BeamPosNum = 8;			//默认情况8波位
private:
	vector<int> _beamNum;			//波束个数
	vector<int> _pulseNarrow1;		//积累点数-CPI1-窄脉冲
	vector<int> _pulseNarrow2;		//积累点数-CPI2-窄脉冲
	vector<int> _pulseWide1;			//积累点数-CPI1-宽脉冲
	vector<int> _pulseWide2;			//积累点数-CPI2-宽脉冲
	vector<int> _pulseWidthNarrow1;	//脉冲宽度-CPI1-窄脉冲
	vector<int> _pulseWidthNarrow2;	//脉冲宽度-CPI2-窄脉冲
	vector<int> _pulseWidthWide1;	//脉冲宽度-CPI1-宽脉冲
	vector<int> _pulseWidthWide2;	//脉冲宽度-CPI2-宽脉冲
	vector<float> _PRTnarrow1;		//重复频率-CPI1-窄脉冲
	vector<float> _PRTnarrow2;		//重复频率-CPI2-窄脉冲	
	vector<float> _PRTwide1;			//重复频率-CPI1-宽脉冲
	vector<float> _PRTwide2;			//重复频率-CPI2-宽脉冲
	vector<float> _beamWidth;		//波束宽度
	vector<float> _lerverStep;		//仰角间隔
	vector<float> _lerverAngle;		//仰角角度
	vector<int> _narrowValidPoint;	//窄脉冲有效点数
	vector<float> _dbzOffset;			//强度偏移量
private:
	vector<float> _ElList;			//宽脉冲偏移量

};
