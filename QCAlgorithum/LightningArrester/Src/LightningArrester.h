#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../Tools/json.hpp"
using json = nlohmann::json;

class LightArrester
{
public:
	 LightArrester(json Qcjson);
	~LightArrester();
	int Impl_LightArrester_Func(const vector<float>& azV, 
		vector<vector<vector<float>>>& arrDbz, 
		vector<vector<vector<float>>>& arrZdr, 
		vector<vector<vector<float>>>& arrCc);
	
private:
	vector<float> _leftvec;
	vector<float> _rightvec;
	/*获取处理区域的方位下标*/
	vector<int> _indexs;				/*处理区域的所有下标*/
	vector<int> _left_indexs;		/*左样本区域的所有下标*/
	vector<int> _right_indexs;		/*右样本区域的所有下标*/
	int _handleWidth = 0;			/*处理区域的方位方向宽度*/
	int _sampleWidth = 0;			/*样本区域的宽度*/

	bool hander(vector<vector<vector<float>>>& arr);

	int InitazMessage(const vector<float>& azV, float az1, float az2);
};