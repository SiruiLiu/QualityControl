#pragma once

#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../Config/StripeSmoothConfig.h"
using json = nlohmann::json;




struct interp_round_01
{
	int DPRF_FLAG_SELF_flag = 1;
	int win_range = 5;
	int win_azi = 1;
	float threthold = 0.7;
};

struct interp_round_02
{
	int DPRF_FLAG_SELF_flag = 2;
	int win_range = 2;
	int win_azi = 1;
	float threthold = 0.5;
};

struct ele_interp_percentile
{
	int DPRF_FLAG_SELF_flag = 1;
	int win_azi = 1;
	int win_range = 0;
};



struct ele_smooth_percentile
{
	int win_azi = 1;
	int win_range = 20;
	float threthold = 0.05;
	int percentile = 70;
};


class StripeSmooth
{
public:
	StripeSmooth(const json& StripeSmoothPara, int elnum, int aznum, int binnum, const vector<int> PRTFlag);
	~StripeSmooth() = default;

public:
	vector<vector<vector<float>>> ImplStripeSmoothWidFunc(const vector<vector<vector<float>>>& arrWid);
	vector<vector<vector<float>>> ImplStripeSmoothCcFunc(const vector<vector<vector<float>>>& arrCc);


private:
	// 数据维度信息
	int _elnum, _aznum, _binnum;
	// 重频标志
	vector<int> _PRTFlag;


	interp_round_01 _StripeSpw_interp_round_01;
	interp_round_02 _StripeSpw_interp_round_02;
	ele_interp_percentile _StripeCc_interp;
	ele_smooth_percentile _StripeCc_smooth;

private:


	// 谱宽的处理
	vector<vector<vector<float>>>  interp_round(const vector<vector<vector<float>>>& arrWid, int DPRF_FLAG_SELF_flag, int win_range, int win_azi, float threthold);
	
	// Cc的处理
	vector<vector<vector<float>>>  ele_interp_percentile(const vector<vector<vector<float>>>& arrCc);

	// Cc的处理
	vector<vector<vector<float>>>  ele_smooth_percentile(const vector<vector<vector<float>>>& arrCc);

};



