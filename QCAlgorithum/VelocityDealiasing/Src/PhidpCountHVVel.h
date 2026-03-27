#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../GlobalVariable/RadarSingleton.h"

class HvVel
{
public:
	HvVel::HvVel(int HvBegbinFold);
	~HvVel();

public:
	// arrdp：去折叠后的数据
	// Vel1：解析得到的Vel1的数据
	vector<vector<vector<float>>> ImplHvVel(const vector<vector<vector<float>>>& arrdp, const vector<vector<vector<float>>>& Vel1,
		const vector<vector<vector<float>>>& vvVel);
private:
	// 初始相位
	vector <float> Initdp;
	vector<vector<vector <float>>>  VMAX;
	int _HvBegbinFold = 0;

	// 处理Phidp
	vector<vector<vector<float>>> InitDpAdditive(const vector<vector<vector<float>>>& arrdp);
	// 计算Vel
	vector<vector<vector<float>>> PhidpCountVel(const vector<vector<vector<float>>>& InitDpAdd, const vector<vector<vector<float>>>& Vel1);

	// 使用vv速度作为判据
	vector<vector<vector<float>>> VelCriterion(const vector<vector<vector<float>>>& InitDpAdd,
		const vector<vector<vector<float>>>& Vel1,
		const vector<vector<vector<float>>>& vvVel,
		const vector<vector<vector<float>>>& newvel);
};
