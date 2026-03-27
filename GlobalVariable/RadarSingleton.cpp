#include "RadarSingleton.h"

namespace GlobalParam
{
	int RadarMode = 0;					// 雷达模式：0为分时，1为同时
 	int beamPosNum = 4;
	int beamNum = 12;//remove
	int in_out_index = 128;//remove
	int Polarization = 4;// 质控可能会用到
	float azOffset = 0;//remove
	float azOffsetRaw = 0;//remove
	//float firstElv = 0.75;//remove
	//float AngularResolution = 1.5;//remove
	float LogResolution = 30;
	float DopplerResolution = 30;
	int TimeResolution = 60;

	float BasicFactor = -70.0;
	float BasicNoise = 0.0;

	vector<int> beamNumList = vector<int>();
	vector<int> inOutIndexList = vector<int>();
	vector<float> firstElvList = vector<float>(); 
	vector<float> AngularResolutionList = vector<float>();

	vector<vector<float>>  NoiseList = vector<vector<float>>();
	vector<vector<float>> FactorList = vector<vector<float>>();

	vector<float> DbzCalibrationList = vector<float>(64,0);
	vector<float> ZdrCalibrationList = vector<float>(64,0);
	vector<float> CcCalibrationList = vector<float>(64,0);
	vector<float> PhidpInitList = vector<float>(64, 0);

	vector<float> PRTnarrow1List = vector<float>(64, 0);
	vector<float> PRTnarrow2List = vector<float>(64, 0);
	vector<float> PRTwide1List = vector<float>(64, 0);
	vector<float> PRTwide2List = vector<float>(64, 0);

	/*脉冲宽度*/
	vector<int> PulseWidthNarrow1 = vector<int>(64, 0);
	vector<int> PulseWidthWide1 = vector<int>(64, 0);

	/*积累点数*/
	vector<int> PulseNarrow1 = vector<int>(64, 0);
	vector<int> PulseWide1 = vector<int>(64, 0);


	map<string, vector<float>> VelMaxAll = map<string, vector<float>>();

	vector<vector<vector<float>>> GlobalVMAX;
}