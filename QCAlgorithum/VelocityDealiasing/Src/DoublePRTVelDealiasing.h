#pragma once

#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../Config/DoublePRTVelDealiasingConfig.h"
/*

	新版的速度退模糊算法
*/

using std::complex;
using json = nlohmann::json;

class DoublePRTVel
{
public:
	// 同时也要考虑到双脉宽下的双重频  也要考虑到不同波位下的不同重频比 
	// az - el - 脉宽个数  -- 我要存储每一个重频，每个仰角对应的每一个脉宽下的重频标志 用于后期的速度退模糊算法
	// 我这样也能存储他与之对应的最大不模糊速度，但是每个循环都要进行判断才行。优先计算好他们的最大不模糊速度
	// 其实我都不需要那么麻烦，相当于只有两个差值，PRTN2 - PRTN1 PRTW2-PRTW1
	DoublePRTVel(const json& VelPara, int elnum, int aznum, int binnum, const vector<int>& PRTFlag, const vector< float> PRTW1, const vector< float>  PRTW2);
	~DoublePRTVel() = default;
public:
	vector<vector<vector<float>>> ImplDoublePRTVelFunc(const vector<vector<vector<float>>>& Veldata, const vector<vector<vector<float>>>& VelMax);
private:
	// 数据维度信息
	int _elnum, _aznum, _binnum;
	// 重频标志
	vector<int> _PRTFlag;
	// 速度的标志位，0：未处理的点，2：处理掉的点，3无效值
	vector<vector<vector<int>>> _VmaxDealFlag;
	// 每一个点对应的复数域
	vector<vector<vector<complex<float>>>> _VelComplex;
	// 记录vel的有效点
	vector<vector<vector<int>>> _Valid;

	float _ReErrorBinThreshold = 3;
	float _ReErrorAziThreshold = 5;
	float _DPRFVelThreshold = 5;
	int _DPRFVelVn = 2;
	float _DPRFVelRangeThreshold = 10;
	float _DPRFVelSmoothThreshold = 10;
	vector< float>  _PRTW1;
	vector< float>  _PRTW2;

private:


	/// <summary>
	/// 初始化速度的标志位， 根据最大不模糊速度计算每个点的复数阈
	/// </summary>
	/// <param name="Veldata"></param>
	/// <param name="VelMax"></param>
	/// <returns></returns>
	int InitVelDealMessage(const vector<vector<vector<float>>>& Veldata, const vector<vector<vector<float>>>& VelMax);

	// 复数域异常点滤除 将外部判断阈值转为复数域
	int RemoveErrorDataRange(const vector<vector<vector<float>>>& VelMax, float vel_threthold);

	// 获取与当前方位的相同的重频，开窗找几个
	vector<vector<int>> GetEqualPRTAzindex();
	// 复数域同频异常点滤除
	int RemoveErrorDataAzi(const vector<vector<vector<float>>>& VelMax, float vel_threthold);

	// 复数域转为真实数据
	vector<vector<vector<float>>> ComplexDataToRadarData(const vector<vector<vector<float>>>& Veldata, const vector<vector<vector<float>>>& VelMax);

	// 计算最大不模糊速度
	float v_max(float);
	// 取三点进行判断，符合条件进行复制，如果符合条件，则将进行复制操作
	bool JudgeGoodVel(const vector<vector<float>>& Veldata, const vector<vector<float>>& VelMax, int azindex, int binindex, float before_after_beam_threshold);

	// 根据n计算每个点可能的真实速度
	vector<vector<vector<vector<float>>>> CountAllRealVel(const vector<vector<vector<float>>>& Veldata, const vector<vector<vector<float>>>& VelMax, int Vn);


	// 双重频速度退模糊
	vector<vector<vector<float>>> DPRFVelDealiasMethod(const vector<vector<vector<float>>>& Veldata, const vector<vector<vector<float>>>& VelMax, int Vn, float before_after_beam_threshold);


	float DoublePRTVel::UnFolding(float ref_vel, float current_vel, float vnyqVmax, int Vn);

	// 沿径向速度退模糊
	vector<vector<vector<float>>>  DPRFVelDealiasRange(const vector<vector<vector<float>>>& Veldata, const vector<vector<vector<float>>>& VelMax, int Vn, float vel_threshold);

	//二维开窗去异常点
	vector<vector<vector<float>>> RemoveErrorData2D(const vector<vector<vector<float>>>& Veldata, float vel_threshold);


};