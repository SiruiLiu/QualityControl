#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../GlobalVariable/RadarSingleton.h"
using namespace std;
using namespace cv;

/*去折叠相关类*/
#pragma once

using namespace std;
class Phidp_Fold
{
public:
	Phidp_Fold();
	~Phidp_Fold();
public:
	vector<vector<vector<float>>> Phidp_Fold_Interface(vector<vector<vector<float>>>& Qdpdata, int window_size, float binlen);

	static std::vector<float> ReadInitialPhaseFile(const string& filePath);
	/*径向填充*/
	vector<vector<vector<float>>> Db1LinearBinFill(const vector<vector<vector<float>>>& PhaseFoldp);
private:
	string _filePath;
	vector<float>_Init_Ref;
	/*倒置数据 -- 将数据做一备份（只要小于0，+360）*/
	vector<vector<vector<float>>> Assign_Data(vector<vector<vector<float>>> Qdpdata);
	int Deal_Qdp_Fold_Tow(vector<vector<vector<float>>>& Qdpdata, vector<vector<vector<float>>> STDQdpdata, vector<vector<vector<float>>> Temp_Qdpdata, vector<float> Init_ref, int window_size, float binlen);


};

