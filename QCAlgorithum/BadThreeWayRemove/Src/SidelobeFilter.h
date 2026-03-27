#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../Tools/RunTimeRecord.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../Config/BadThreeWayRemoveConfig.h"



using json = nlohmann::json;

template<typename T>
bool CheckIsSameDimensions(const typename Vec3D<T>::Type& data1, const typename Vec3D<T>::Type& data2)
{
	if (data1.size() != data2.size())
	{
		return false;
	}
	for (size_t i = 0; i < data1.size(); ++i)
	{
		const auto& dim1_data1 = data1[i];
		const auto& dim1_data2 = data2[i];
		if (dim1_data1.size() != dim1_data2.size())
		{
			return false;
		}
		for (size_t j = 0; j < dim1_data1.size(); ++j)
		{
			const auto& dim2_data1 = dim1_data1[j];
			const auto& dim2_data2 = dim1_data2[j];
			if (dim2_data1.size() != dim2_data2.size())
			{
				return false;
			}
		}
	}
	return true;
}

class SidelobeFilter
{
private:
	/*计算snrMax与uniteZone*/
	void calcZone(const Vec3D<float>::Type& inSnr);
	vector<vector<vector<bool>>> _uniteZone;
	vector<vector<vector<float>>> _snrMax;
	vector<vector<vector<std::pair<int,int>>>> _snrValid;

	std::pair<int, int> get_validNum(const Vec3D<float>::Type& inData, const int elIndex, const int azIndex, const int rangeIndex, const int range_winds);
	float get_mean(const Vec3D<float>::Type& inData, const int elIndex, const int azIndex, const int rangeIndex, int az_winds, int range_winds);
	Vec3D<float>::Type calcSnrMeanDiff(const Vec3D<float>::Type& inSnr);

	float get_std(const Vec3D<float>::Type& inData, const int elIndex, const int azIndex, const int rangeIndex, int az_winds, int range_winds, float add = 0.0f);
	void calcPhidpAndVelStd(const Vec3D<float>::Type& inDp, const Vec3D<float>::Type& inVel, Vec3D<float>::Type& velStd, Vec3D<float>::Type& dpStd);

	Vec3D<float>::Type calcCcStd(const Vec3D<float>::Type& inData);


public:
	SidelobeFilter(const json& parameters, const Vec1D<int32_t>::Type& Rangelist, const std::vector<float>& elList, const Vec3D<float>::Type& vmax);
	~SidelobeFilter();
	// 副瓣抑制
	Vec3D<unsigned char>::Type  Impl_BadThreeWaveNew_Remove(
		const Vec3D<float>::Type& arrSnr,
		const Vec3D<float>::Type& arrDp,
		const Vec3D<float>::Type& arrVel,
		const Vec3D<float>::Type& arrCc, parameters_window windowConfig = parameters_window());

private:

	int _elnum;
	int _aznum;
	int _Maxbinnum;
	vector<int> _Rangelist;
	vector<float> _Ellist;
	Vec3D<float>::Type _vmax;
	json _BadThereParam;
	parameters_badThreeWave _param;
	parameters_window _window;

	// 强度判断阈值
	int _DbzYz = 30;
	//-----------------------------------------------------------------------------------------------------------------------------------------------------
		// 初始化
	void initialize();

	// 计算所有仰角层最大值SNRMax
	Vec2D<float>::Type getSNRMax(const Vec3D<float>::Type& inSnr, float threshold);

	// 计算所有仰角有效点个数
	Vec2D<float>::Type getSNRValidSum(const Vec3D<float>::Type& inSnr, float threshold);

	// SNRMax与SNRValidSum交集[疑似副瓣抑制溢出区域]
	Vec2D<float>::Type getUniteZone(Vec2D<float>::Type& maxVec, Vec2D<float>::Type& sumVec);

	// 计算信噪开窗均值SNRMean与SNRMax开窗均值SNRMaxMean的差值
	Vec3D<float>::Type getMeanData(const Vec3D<float>::Type& inData, Vec3D<float>::Type& zoneUnite, int elLimit, int azWin, int binWin, float delta = 0.0);

	// 计算信噪开窗均值SNRMean与SNRMAX开窗均值SNRMaxMean之差SNRDIFF
	Vec3D<float>::Type calcMeanDiff(Vec3D<float>::Type& inData1, Vec3D<float>::Type& inData2);

	// 计算标准差
	Vec3D<float>::Type getStdData(const Vec3D<float>::Type& inData, Vec3D<float>::Type& zoneUnite, int elLimit, int azWin, int binWin, bool negatives, float extra = 0.0f, std::vector<float>& extraVec = std::vector<float>());
	// 计算标准差 -- 特殊
	Vec3D<float>::Type getStdData(const Vec3D<float>::Type& inData, Vec3D<float>::Type& zoneUnite, int elLimit, int azWin, int binWin, bool negatives, const std::vector<vector<vector<float>>>& extraVec);

	// 计算信噪径向前后开窗有效点数
	Vec3D<std::pair<int, int>>::Type getSnrValidNum(const Vec3D<float>::Type& inData, Vec3D<float>::Type& zoneUnite, int elLimit, int binWin);

	//取两者最小值
	Vec3D<float>::Type calc_min(Vec3D<float>::Type& inData1, Vec3D<float>::Type& inData2);

	// 计算有效点比例
	void calcZoneByValidNumRate(const Vec3D<float>::Type& inData);

	// 计算指定仰角以上有效点数
	int  countVaildNum(const Vec3D<float>::Type& inData, int beginEl, int az, int bin);

	// 计算区域内指定仰角以上有效点数
	int  countZoneVaildNum(int beginEl, int az, int bin);

	// 根据条件筛选，确定滤除区域
	void filterZoneByCondition(const Vec3D<float>::Type& snrDiff, const Vec3D<float>::Type& phidpStd, const Vec3D<float>::Type& velStd, const Vec3D<float>::Type& ccStd, const Vec3D<std::pair<int, int>>::Type& validnum);

	//滤除区域+有效点比例确定最终区域
	Vec3D<float>::Type getFilterZone(Vec3D<float>::Type& zone, Vec3D<float>::Type& percent);

	// 扩展滤除区域
	void expandFilterZone(int elWin, int binWin);

	// 获取滤除区域标记数据
	void calcFilter(const Vec3D<float>::Type& inSnr, const Vec3D<float>::Type& inPhidp, const Vec3D<float>::Type& inVel, const  Vec3D<float>::Type& inCc);


	// 三波位算法的尖峰滤波器
	Vec3D<bool>::Type spikeRFIFilter(const Vec3D<float>::Type& inSnr,
		int level_limit, int _elLimit,
		int L_easing, int N_RANGE_easing,
		float RANGE_FRAC_LIM_easing
	);

	// Phidp 离散点滤除
	Vec3D<bool>::Type sidelobeLsd(const Vec3D<float>::Type& inPhidp, int pdp_az_step, int pdp_range_step, int el_limit, int AreaLimit1, int AreaLimit2, float pdpstd_th, int connectivity);


	// Phidp标准差计算
	const Vec3D<float>::Type staticData(const Vec3D<float>::Type& inPhidp, int pdp_az_step, int pdp_range_step, int el_limit);

	// 计算CC的面积
	Vec3D<bool>::Type calcCCArea(const Vec3D<float>::Type& inPhidp, const Vec3D<float>::Type& dpstd, int el_limit, int AreaLimit1, int AreaLimit2, float pdpstd_th, int connectivity);
};