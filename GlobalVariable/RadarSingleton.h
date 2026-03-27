#pragma once
#include "../Tools/UtilInclude.h"

namespace GlobalParam
{
	extern int RadarMode;					// 雷达模式：0为分时，1为同时
	extern int beamPosNum;					// 波位个数 json
	extern vector<int> beamNumList;			// 每个波位对应的波束个数 json
	extern vector<int> inOutIndexList;		// 每一层仰角对应的窄脉冲点数 json
	extern int Polarization;				// 雷达极化方式 json
	extern float azOffset;					// 方位角偏移量 json
	extern float azOffsetRaw;				// 方位角偏移量 json
	//extern float firstElv;			// 起始仰角角度 json
	//extern float AngularResolution;	// 俯仰方向的分辨率 json
	extern float LogResolution;		// 径向分辨率 json
	extern float DopplerResolution;	// 径向分辨率 json
	extern int TimeResolution;		// 时间分辨率 json
	extern int beamNum;    // beamNumList中最大值
	extern int in_out_index;  // inOutIndexList中第一个元素
	extern float BasicFactor;
	extern float BasicNoise;
	extern vector<vector<float>> NoiseList; // 每一层仰角对应的噪声信息 qc
	extern vector<vector<float>> FactorList; // 每一层仰角对应的定标信息 qc
	extern vector<float> DbzCalibrationList;//每一层仰角对应的zdr波束补偿值 qc
	extern vector<float> ZdrCalibrationList;//每一层仰角对应的zdr波束补偿值 qc
	extern vector<float> CcCalibrationList;//每一层仰角对应的zdr波束补偿值 qc
	extern vector<float> PhidpInitList;//每一层仰角对应的初相 qc
	extern vector<float> firstElvList;
	extern vector<float> AngularResolutionList;
	/*重频信息--最大不模糊速度*/
	extern vector<float> PRTnarrow1List ;
	extern vector<float> PRTnarrow2List ;
	extern vector<float> PRTwide1List ;
	extern vector<float> PRTwide2List ;

	/*脉冲宽度*/
	extern vector<int> PulseWidthNarrow1;
	extern vector<int> PulseWidthWide1;

	/*积累点数*/
	extern vector<int> PulseNarrow1;
	extern vector<int> PulseWide1;

	extern map<string, vector<float>> VelMaxAll;


	extern vector<vector<vector<float>>> GlobalVMAX;
}