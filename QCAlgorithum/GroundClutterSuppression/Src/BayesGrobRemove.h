#pragma once

#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../Tools/RunTimeRecord.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../Tools/cnpy.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../Tools/UtilInclude.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../Config/BayesGrobRemoveConfig.h"

using json = nlohmann::json;


class BayesGrobRemove
{
public:
	BayesGrobRemove(const json& jsonObj, float Factor, int bCalibrate, const vector<vector<float>>& NoiseList, const Vec1D<int32_t>::Type& Rangelist);

	~BayesGrobRemove() {};

public:
	// 地物滤除
	Vec3D<unsigned char>::Type Impl_BayesGrobRemove(const Vec3D<float>::Type& arrDbz, const Vec3D<float>::Type& arrZdr, const Vec3D<float>::Type& arrDp, const Vec3D<float>::Type& arrVelV,
		const std::vector<float>& elList, const Vec3D<float>::Type& Vmax);
	Vec3D<unsigned char>::Type GetRemoveFlag() { return _removePointVec; }
private:
	// 地物算法是否在定标之前进行
	int _bBeforeCalibrate = 0;
	// 定标值
	float _Factor = -70.0f;
	// 初始化
	void initialize();
	// 计算各个特征量
	void calcTrait(const Vec3D<float>::Type& arrDbz, const Vec3D<float>::Type& arrZdr, const Vec3D<float>::Type& arrDp,
		const Vec3D<float>::Type& arrVelV, const std::vector<float>& elList, const Vec3D<float>::Type& Vmax);
	// 滤除各参量
	Vec3D<unsigned char>::Type grobRemove(const std::vector<float>& elList, const int distance = 0);


	// 计算vgz
	float get_vgz_data(const Vec3D<float>::Type& arrDbz, const int maxEl, vector<float> elList, const vector<float>& bottomNoistList,
		const int elIndex, const int azIndex, const int rangeIndex);
	//按比重计算各特征量
	float get_sum_log_of_trait(int elIndex, int rangeIndex, int elLimit, int rangeLimit, float texture, float rva, float vgz, float zdr, float dp, float velv, bool bExtremeZdr = false, bool bExtremeDp = false);
	// zdr波束间查验
	bool check_diff_avg_zdr(float std_zdr, float std_Threshold, const Vec3D<float>::Type& arrZdr, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
		int az_winds, int range_winds, int elLimit, int lowElRangeLimit, int highElRangeLimit, float minThreshold, float maxThreshold, int azPointLimit);
	// phidp波束间差异
	bool check_diff_median_dp(const Vec3D<float>::Type& arrDp, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
		int az_winds, int range_winds, int elLimit, int lowElRangeLimit, int highElRangeLimit, float threshold, float cycle);
	// 开窗计算标准差
	float get_std_data(const Vec3D<float>::Type& data, const int maxAz, const int maxRange, const int elIndex, const int azIndex, const int rangeIndex,
		int az_winds, int range_winds, bool negatives, float extra = 0.0f);
	// 计算指定数据标准差
	float calc_std_deviation(const std::vector<float>& data);
	float calc_std_deviation_new(const std::vector<float>& data);
	// 获取方位(横向)中位数
	float get_dp_median_on_az(const Vec3D<float>::Type& arrDp, const int maxAz, const int elIndex, const int rangeIndex, int minAzIndex, int maxAzIndex, float cycle);
	// 获取径向上中位数
	float get_dp_median_on_range(const Vec3D<float>::Type& arrDp, const int elIndex, const int azIndex, int minRangeIndex, int maxRangeIndex, float cycle);
	// 获取直方图概率
	float findHistProb(const float histData, const string& name);
	// 标记待删除参量
	void markRemovePoint(const vector<int>& rangeList, int elLimit, int rangeLimit);
	// 获取最接近指定角度
	int get_el_index_by_angle(float angle, const std::vector<float>& elList);

	void initializeWeight(json weightObj, ThresholdWeight& data, std::string name);

	inline float CalculateMedian(std::vector<float>& values);

	std::string _inHistFile;		// 直方图文件路径
	json _inhistdata;
	float _distanceLimit = 3;			// 滤除距离限制[0:不做距离限制]
	float _angle = 57;					// 高低仰角角度界限
	int _lowRangeLimit = 250;				// 低仰角径向点限制
	int _highRangeLimit = 150;			// 高仰角径向点限制
	WindowSizeType _textureWind;    // 反射率纹理窗口大小
	WindowSizeType _phidpWind;		// phidp窗口大小
	WindowSizeType _velvWind;		// 速度窗口大小
	WindowSizeType _zdrWind;		// zdr窗口大小
	WindowSizeType _zdrBeamDiffWind;	// zdr波束间差异窗口大小
	WindowSizeType _phidpBeamDiffWind;	// phidp波束间差异窗口大小
	UnsaturatedPulseParam _pulseParam;	// 不饱和脉压参数
	float _lowSpikeRemoveThreshold = 12;		// 滤除阈值	
	float _highSpikeRemoveThreshold = 16;
	float _lowWideRemoveThreshold = 16;		// 滤除阈值	
	float _highWideRemoveThreshold = 24;

	ThresholdWeight _lowspikeWeight;	// 低仰角窄脉冲
	ThresholdWeight _lowwideWeight;
	ThresholdWeight _highspikeWeight;	// 高仰角窄脉冲
	ThresholdWeight _highwideWeight;
	int _weightRemoveSpikeOrWide = 250;

	int _elnum;
	int _aznum;
	int _maxRange;
	vector<int> _RangeList;
	std::vector<float> _bottom_noise_dbz;	// 噪声
	std::vector<std::vector<std::vector<float>>> _allHistSumVec; // 直方图概率和
	std::vector<std::vector<std::vector<unsigned char>>> _removePointVec; // 滤除标记

	vector<vector<float>> _noiseList;
	std::vector<int> _elDst;
};
