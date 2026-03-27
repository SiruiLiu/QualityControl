#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../Tools/json.hpp"

using json = nlohmann::json;

class DoublePRFVelDeal
{
public:
	/// <summary>
	/// 双重频速度退模糊，构造函数
	/// </summary>
	/// <param name="VelMaxAll">重频参数</param>
	/// <param name="inOutIndexList">窄脉冲点数</param>
	/// <param name="velLabel">重频标记</param>
	DoublePRFVelDeal(
		const map<string, vector<float>>& VelMaxAll,
		const vector<int>& inOutIndexList,
		const vector<int>& velLabel);

	vector <vector<vector<float>>> ImplDoublePRFVelDealFunc(const vector<vector<vector<float>>>& VelInput);

private:


	int _Elnum = 0;
	int _Aznum = 0;
	int _Binnum = 0;
	map<string, vector<float>> _VelMaxAll;
	vector<int> _inOutIndexList;
	vector<int> _velLabel;
private:

	/// <summary>
	/// 双重频速度退模糊-核心
	/// </summary>
	/// <param name="inVel">待退模糊的速度</param>
	/// <returns>正确返回0</returns>
	int  ComVelDealiasing(vector<vector<vector<float>>>& inVel);

	/// <summary>
	/// 速度平滑
	/// </summary>
	/// <param name="inVel">退模糊之后的速度</param>
	/// <returns></returns>
	vector <vector<vector<float>>> VelSmooth(vector<vector<vector<float>>>& inVel);
};

