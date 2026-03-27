#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../Tools/cnpy.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../Tools/UtilInclude.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../Config/BayesGrobRemoveConfig.h"

using namespace std;

struct WeightRmove
{
	//地物滤除开关
	int isGrobRemove = 0;
	//文件路径
	string veinPath = "vein.temp";
	string samplePath = "D:\\Desktop\\20200904\\grobSample20200810.can";
	//多因子参数
	int Grob_velThreshold = 2;
	int Grob_dbzThreshold = 0;
	int Grob_continThreshold = 1;
	int Grob_gradThreshold = 6;
	float Grob_ratio = 0.3;
	int Grob_range = 2;
	float Alex_ratio = 0;
	//纹理时间参数
	int veinTime = 300;
	//纹理窗口
	int veinRange = 5;
	//各权重参数
	float veinThreshold1 = 6;
	float veinThreshold2 = 7;
	float veinThreshold3 = 8;
	int veinWeight1 = 5;
	int veinWeight2 = 10;
	int veinWeight3 = 20;
	float veinMeanThreshold1 = 2;
	float veinMeanThreshold2 = 3;
	float veinMeanThreshold3 = 4;
	float veinMeanThreshold4 = 5;
	int veinMeanWeight1 = 5;
	int veinMeanWeight2 = 10;
	int veinMeanWeight3 = 15;
	int veinMeanWeight4 = 20;
	float velMeanThreshold = 2;
	int velMeanWeight = 40;
	float gradThreshold1 = 3;
	float gradThreshold2 = 4;
	float gradThreshold3 = 5;
	int gradWeight1 = 10;
	int gradWeight2 = 20;
	int gradWeight3 = 30;
	float sampleDifferMedianThreshold1 = 10;
	float sampleDifferMedianThreshold2 = 30;
	int sampleDifferMedianWeight1 = 20;
	int sampleDifferMedianWeight2 = 10;
	float sampleRatioDifferThreshold1 = 0.2;
	float sampleRatioDifferThreshold2 = 0.6;
	int sampleRatioDifferWeight1 = 20;
	int sampleRatioDifferWeight2 = 15;
	int dyzWeight = 40;
	int weightThreshold = 70;
};

class GrobRemove
{
public:
	GrobRemove();
	vector<vector<vector<float>>> WeightRemove(vector<vector<vector<float>>>& inDbz, vector<vector<vector<float>>>& inVel, const vector<float>& Azlist);

private:
	WeightRmove WeightRmove;


	int elnum = 48;
	int aznum = 240;
	int binnum = 1472;

	float* sumVein = nullptr;
	short* sumVel = nullptr;
	unsigned char* sumNum = nullptr;

	// 读取模板文件
	vector<vector<vector<float>>> ReadSampleFile();
	// 计算模板权重
	vector<vector<vector<short>>> CountSampleWeight(vector<vector<vector<float>>> & SampleData,vector<vector<vector<float>>>& inDbz, const vector<float>& azlist);
	// 读取缓存文件
	int ReadGrobCacheFile();

};
