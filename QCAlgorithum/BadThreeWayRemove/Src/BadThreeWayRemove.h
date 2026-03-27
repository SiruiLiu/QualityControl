#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"


class BadThreeWave
{
public:
	BadThreeWave() = default;
	~BadThreeWave();

	BadThreeWave(const std::vector<float> elVList);

	std::vector<std::vector<std::vector<float>>> Impl_BadThreeWave(
		const std::vector<std::vector<std::vector<float>>>& inDbz,
		const std::vector<std::vector<std::vector<float>>>& inCc);


private:

	int _elnum;
	int _aznum;
	int _binnum;
	std::vector<float> _elVList;



	// 根据高度判断阈值
	std::map<int, float> _MapCcYz{ {0,0},{1,0.92},{2,0.95} };

	// 强度判断阈值
	int _DbzYz = 30;
private:

	// 筛选出来强度最大值
	std::vector<std::vector<float>> StatisticsBigPdata(std::vector<std::vector<std::vector<float>>>& inDbz);
	// 筛选有效点分布的区域
	std::vector<std::vector<float>> StatisticsBigunNandata(std::vector<std::vector<std::vector<float>>>& inDbz);

	// 筛选出来强度大值区域（snr>15）,有效点分布区域
	std::vector<std::vector<float>> FiltePdataBigPdata(std::vector<std::vector<float>>& BigPdata);
	
	// 获取有效点数的概率分布
	std::vector<std::vector<float>> FiltePdataunNandata(std::vector<std::vector<float>>& BigunNandata);

	// 求两者交集
	std::vector<std::vector<float>> GetFBigFunNanUnite(std::vector<std::vector<float>>& FBigP, std::vector<std::vector<float>>& FunNan);

	// 根据交集计各仰角算交集区域内的有效点数 / 仰角总点数之比，然后滤除
	std::vector<std::vector<std::vector<float>>> RemoveThreeWave(std::vector<std::vector<std::vector<float>>>& inDbz,
																std::vector<std::vector<std::vector<float>>>& CcMeanPPI,
																std::vector<std::vector<float>>& UniteArea,
																std::vector<std::vector<std::vector<float>>>& CCRHIMean,
																std::vector<std::vector<std::vector<short>>>& PointHeight);

	// 计算每一个点对应的高度，<5000为0，5000~9000 为1，9000以上为2
	std::vector<std::vector<std::vector<short>>> CountPointHeight();

	// 根据交集区域计算每一个点基于ppi的均值
	std::vector<std::vector<std::vector<float>>> CountUniteMean(std::vector<std::vector<float>>& UniteArea,
		const std::vector<std::vector<std::vector<float>>>& InputData,
		int azwins, int binwins);

	// 根据交集区域计算每一个点基于RHI的均值
	std::vector<std::vector<std::vector<float>>> CountRHIUniteMean(const std::vector<std::vector<std::vector<float>>>& InputData,
		int elwins, int binwins);

	// 计算每一个点基于ppi的均值
	std::vector<std::vector<std::vector<float>>> CountUniteMean(const std::vector<std::vector<std::vector<float>>>& InputData, int azwins, int binwins);

	// 计算当前仰角交集区域的均值
	float CountUniteMean(const std::vector<std::vector<std::vector<float>>>& InputData, std::vector<std::vector<float>>& UniteArea, int elindex);
	// 计算当前仰角交集区域的均值

	// 进行根据条件进行三波位滤除
	std::vector<std::vector<std::vector<float>>> RemoveThreeWaveLTY(const std::vector<std::vector<std::vector<float>>>& InputData,
		std::vector<std::vector<std::vector<float>>>& CcMean,
		std::vector<std::vector<std::vector<float>>>& DbzMean,
		std::vector<std::vector<std::vector<short>>>& PointHeight, std::vector<std::vector<std::vector<float>>>& LTY);

	// 进行根据条件进行三波位滤除
	std::vector<std::vector<std::vector<float>>> BossRemoveThreeWave(const std::vector<std::vector<std::vector<float>>>& InputData,
		std::vector<std::vector<std::vector<float>>>& CcMean,
		std::vector<std::vector<std::vector<float>>>& DbzMean,
		std::vector<std::vector<std::vector<short>>>& PointHeight);

	// 在滤除后进行简单的RHI面的离散点滤除 -- 15层仰角开始判断RHI 沿着径向方向
	std::vector<std::vector<std::vector<float>>> RHIRemoveBadData(std::vector<std::vector<std::vector<float>>>& InputData);

	// 统计交集区域的均值
	int RemoveTUniteMean(
		const std::vector<std::vector<std::vector<float>>>& InputData,
		const std::vector<std::vector<std::vector<float>>>& InputData1,
		std::vector<std::vector<float>>& UniteArea, std::vector<std::vector<std::vector<float>>>& FlagData);

	std::vector<std::vector<std::vector<float>>> PointsFlag(std::vector<std::vector<std::vector<float>>>& inData, int discrtArea);

	std::vector<std::vector<std::vector<float>>> PointsFlag(std::vector<std::vector<std::vector<float>>>& inData);

	void SmallRegionPoints(cv::Mat& Src, cv::Mat& Dst, int AreaLimit, int CheckMode, int NeihborMode);

};
