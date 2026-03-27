#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/RunTimeRecord.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../Config/PhidpKdpQcConfig.h"

using json = nlohmann::json;


struct Segment {
	int start = 0;
	int end = 0;
	int tag = 0;
};



class RadarPhidpKdpQc
{


public:
	RadarPhidpKdpQc(const json& dpPara, const int RadarMode, const std::vector<std::vector<std::vector<float>>>& inDp,
		const std::vector<std::vector<std::vector<float>>>& inDbz);

	/*Phidp Process*/
	std::vector<std::vector<std::vector<float>>> Impl_PhidpProcess(const std::vector<std::vector<std::vector<float>>>& original_data);

	/*Phidp Process*/
	std::vector<std::vector<std::vector<float>>> Impl_PhidpRemoveError(const std::vector<std::vector<std::vector<float>>>& FoldDp);

	/*Kdp Process*/
	std::pair<std::vector<std::vector<std::vector<float>>>, std::vector<std::vector<std::vector<float>>>>  Impl_KdpProcess(const std::vector<std::vector<std::vector<float>>>& inDpForKdp,
		SVariableData& radar_data,
		const std::vector<float>& elList);

	//异常点滤除
	std::vector<std::vector<std::vector<float>>> Impl_RemoveAnomalies(
		const std::vector<std::vector<std::vector<float>>>& snrData,
		std::vector<std::vector<std::vector<float>>> inDp);

	// 滑动平均
	std::vector<std::vector<std::vector<float>>> ImplSmoothDpFunc(const std::vector<std::vector<std::vector<float>>>& InDp, int SnrSmoothNum);

private:


	//滑动平均
	Vec3D<float>::Type MovingAverage(const Vec3D<float>::Type& InDp, const Vec3D<short>::Type& label);
	//滑动平均带信噪(函数重载)
	Vec3D<float>::Type MovingAverage(const Vec3D<float>::Type& InDp, const Vec3D<float>::Type& snrData, const Vec3D<short>::Type& label);


	std::vector<std::vector<std::vector<float>>> Impl_MovingAverage(
		const std::vector<std::vector<std::vector<float>>>& InDp,
		const std::vector<std::vector<std::vector<float>>>& snrData,
		std::vector<std::vector<std::vector<short>>>& label);


	float CalculateThreshold(std::vector<double>& var_list);

	//初始翻转
	std::vector<std::vector<std::vector<float>>> UnfoldPhaseData(const std::vector<std::vector<std::vector<float>>>& dpData);

	//进行去折叠
	std::vector<std::vector<std::vector<float>>> ProcessUnFoldData(std::vector<std::vector<std::vector<float>>> originalPhiDp,
		const std::vector<std::vector<std::vector<float>>>& plusPhiDp,
		int windowSize);

	void BoxUpperLimit(const std::vector<std::vector<std::vector<float>>>& snrData,
		std::vector<std::vector<std::vector<float>>>& inDp);

	std::vector<std::vector<std::vector<float>>> BinDiffRemove(const std::vector<std::vector<std::vector<float>>>& inDp,
		int lowerLimit, int upperLimit);

	std::vector<std::vector<std::vector<float>>> CalculateDbzMean(const std::vector<std::vector<std::vector<float>>>& inDbz);


	std::vector<std::vector<std::vector<float>>> ErrorRemove(const std::vector<std::vector<std::vector<float>>>& unfoldDp);

	// 单独计算Kdp -- 小范围计算
	std::vector<std::vector<std::vector<float>>> kdpCalculationPre(const std::vector<std::vector<std::vector<float>>>& BinDiffReDp);
	// 计算Kdp的std，并根据此值进行Phidp的滤除
	std::vector<std::vector<std::vector<float>>> CalKdpStd1d(const std::vector<std::vector<std::vector<float>>>& KdpData, const std::vector<std::vector<std::vector<float>>>& PhidpData);

	// 噪声滤除
	std::vector<std::vector<std::vector<float>>> CalDpStdStd2d(const std::vector<std::vector<std::vector<float>>>& KdpStdReDp);


	std::vector<std::vector<std::vector<float>>> CalDpStdStd1d(const std::vector<std::vector<std::vector<float>>>& KdpStdReDp, const std::vector<std::vector<std::vector<float>>>& DpStd2D);


	std::vector<std::vector<std::vector<float>>> RmvRrroDp(const std::vector<std::vector<std::vector<float>>>& KdpStdReDp, const std::vector<std::vector<std::vector<float>>>& DpStd1D);




	// 离散点滤除
	std::vector<std::vector<std::vector<float>>> RemoveOutliers(const std::vector<std::vector<std::vector<float>>>& InDp, int size);
	// 存在异常问题
	std::vector<std::vector<std::vector<float>>> RmvIsoPointRadial(const std::vector<std::vector<std::vector<float>>>& RemoveOutDp);

	// 分段处理
	std::vector<Segment> segmentAndMerge(const std::vector<float>& data);

	std::vector<std::vector<std::vector<float>>> DpVolProc(const std::vector<std::vector<std::vector<float>>>& RmvIsoPointDp, std::vector<std::vector<std::vector<short>>>& Lable);





	std::vector<std::vector<std::vector<float>>> DpNegation(const std::vector<std::vector<std::vector<float>>>& original_data);

	// Old 
	//void SubtractInitialPhase(std::vector<std::vector<std::vector<float>>>& original_data,
	//	const std::vector<std::vector<std::vector<float>>>& inSnr);
	// New
	void SubtractInitialPhase(std::vector<std::vector<std::vector<float>>>& original_data);

	/*KDP函数*/

	std::vector<std::vector<std::vector<float>>> RadialSpaceFilling(const std::vector<std::vector<std::vector<float>>>& PhaseFoldp,
		const std::vector<std::vector<std::vector<float>>>& OriginalDp);

	std::vector<std::vector<std::vector<float>>> Db1LinearBinFill(const std::vector<std::vector<std::vector<float>>>& PhaseFoldp);

	std::pair<std::vector<std::vector<std::vector<float>>>, std::vector<std::vector<std::vector<short>>>> Db1LinearBinFill(const std::vector<std::vector<std::vector<float>>>& SmoothDp, const std::vector<std::vector<std::vector<short>>>& label);

	std::vector<std::vector<std::vector<float>>> KdpCalculationOnlyfit(
		const std::vector<std::vector<std::vector<float>>>& data,
		const std::vector<std::vector<std::vector<float>>>& dbzdata,
		const std::vector<std::vector<std::vector<short>>>& label,
		std::vector<std::vector<std::vector<float>>>& final_phidp);

	std::vector<std::vector<std::vector<float>>> ThreeWayMeanFilter(const std::vector<std::vector<std::vector<float>>>& inKdp);


private:

	int _elnum{ 0 };
	int _aznum{ 0 };
	int _binnum{ 0 };
	int _phidpSnrLimit{ 5 };
	int _kdpSnrLimit{ 15 };
	int _kdpDbzLimit{ 20 };
	int _windowSizeBase{ 10 };
	float _kdpFilterThreshold{ 0.1 };
	int _zeroLayerHeight{ 5000 };

	float _SnrStdVpt = 5;

	int _RadarMode = 0;


	std::vector<float> _initialPhaseList;
	std::vector<std::vector<std::vector<float>>> _dbzMean;

};

// Helper function to initialize non-NaN values and indices
inline void initNonNaNValues(const std::vector<float>& input, std::vector<float>& nonNaNValues, std::vector<int>& nonNaNIndices)
{
	for (int i = 0; i < input.size(); ++i)
	{
		if (input[i] != NanValue)
		{
			nonNaNValues.push_back(input[i]);
			nonNaNIndices.push_back(i);
		}
	}
}
