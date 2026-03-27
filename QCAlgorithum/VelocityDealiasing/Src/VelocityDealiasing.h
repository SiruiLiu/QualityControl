#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../Tools/RunTimeRecord.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../Config/VelocityDealiasingConfig.h"

using json = nlohmann::json;

class VelocityDealiasing
{
public:

	VelocityDealiasing(const json& VelPara, bool diag, const vector<float>& nyquist_velocity,const int RadarMode);

	std::vector<std::vector<std::vector<float>>> Impl_DealiasingProcess(bool useNew = false);

	std::vector<std::vector<std::vector<float>>> DataResorted(
		const std::vector<std::vector<std::vector<float>>>& data1,
		const std::vector<int>& azimuth_sort);

	void Impl_PreTreatment(SVariableData& radar_data);

	std::vector<std::vector<std::vector<float>>> Impl_PostProcess(
		const std::vector<std::vector<std::vector<float>>>& vel_result);

private:

	void JsonParse(const json& VelPara);

	std::vector<std::vector<std::vector<int>>> MakeVelVynqHv();

	int SeedFilling(std::vector<std::vector<short>>& labelled, bool diag);

	std::vector<float> CaculateRadialParameter(const std::vector<std::vector<float>>& inRows);

	std::vector<std::pair<int, int>> GetNeighborIndices(int row, int col, const std::vector<std::pair<int, int>>& offsets);

	std::vector<std::vector<float>> SelectGoodRadial(const std::vector<std::vector<float>>& inVel, float nyquist_velocity);

	std::vector<int> PPI_SelectReferenceRadial(const std::vector<float>& vm2, const std::vector<std::vector<float>>& orig_vel);

	std::vector<std::pair<int, int>> ExtractContinuousOnesIndices(const std::vector<int>& list);

	bool SecondSelectGoodRadial(const std::vector<std::vector<float>>& orig_vel, int indices);

	int MakeDecision(float velocity_reference, float velocity_to_check, float vnyq, float alpha);

	float UnFolding(float ref_vel, float current_vel, float vnyqVmax);

	void AzimuthUnFold(int elindex, int current_pos, int pos_good, const std::vector<std::vector<float>>& vel,
		std::vector<std::vector<float>>& final_velocity, std::vector<std::vector<int>>& final_flag);

	std::vector<std::vector<float>> FlipudAzm(const std::vector<float>& arr, const std::vector<std::vector<float>>& vynq);

	template <typename T>
	static std::vector<int> ArgSort(const std::vector<T>& v);



	/*寻找参考径向*/
	std::vector<std::vector<int>> FindReferenceRadial(const std::vector<std::vector<std::vector<int>>>& newFlag, bool diag);
	/*参考径向退模糊*/
	void ReferenceRaidalUnFold(const std::vector<std::vector<std::vector<float>>>& raw_vv_sort,
		const std::vector<std::vector<int>>& valid_radial_list,
		const std::vector<std::vector<std::vector<int>>>& new_flag);


	void ReferenceRaidalUnFold(
		const std::vector<std::vector<int>>& valid_radial_list,
		const std::vector<std::vector<std::vector<int>>>& new_flag);
	/*第一轮退模糊*/
	void FisrtDealiasing(const std::vector<std::vector<int>>& valid_radial_list);

	/*沿径向退模糊*/
	void CorrectVelocity_AwayFromRadar();

	/*沿雷达退模糊*/
	void CorrectVelocity_TowardsRadar();

	/*逆时针退模糊*/
	void CorrectVelocity_CounterClockWise();

	/*顺时针处理孤立回波*/
	void HandleIsolatedEchoes();
	void HandleIsolatedEchoes_old();

	/*逆时针处理孤立回波*/
	void HandleIsolatedEchoes_CounterClockWise();

	/*再次沿径向退模糊*/
	void CorrectVelocity_AwayFromRadar_Loop();

	/*再次沿雷达退模糊*/
	void CorrectVelocity_TowardsRadar_Loop();

	/*再次沿顺时针处理标志为-1和0的数据*/
	void ProcessFlag01_ClockWise();

	/*再次逆时针处理标志为-1和0的数据*/
	void ProcessFlag01_CounterClockWise();


	/*根据外部输入的方位角信息进行转换为排序后的方位角度信息*/
	int ActualAzToSortAz();
	/*对所选中的数据进行异常点去除 -- 采用中位数*/
	int MedianChangeBadVel();


private:
	/*基本输入数据*/
	std::vector<int> _radarRange;
	std::vector<float> _azimuth;
	std::vector<float> _sortedAzimuth;
	std::vector<std::vector<std::vector<float>>> _sortedVel;

	/*外部参数*/
	int _connected_domain_size{ 400 };

	/*外部参数-孤立回波顺时针*/
	int _validDistance{ 15000 };
	int _maxAngle{ 60 };
	std::vector<int> _first_layer_limits{ 5000, 30, 5000 };
	std::vector<int> _second_layer_limits{ 5000, 10000, 45, 7000 };
	std::vector<int> _third_layer_limits{ 10000, 20000, 60, 10000 };
	std::vector<int> _forth_layer_limits{ 20000, 60, 15000 };
	int _angle_radial_diff_low{ 30 };
	int _angle_radial_diff_high{ 45 };
	float _alpha_1{ 0.3 };
	float _alpha_2{ 0.4 };
	float _alpha_3{ 0.5 };

	/*外部参数-孤立回波逆时针*/
	int _validDistanceCounter{ 15000 };
	int _maxAngleCounter{ 60 };
	std::vector<int> _first_layer_limits_counter{ 5000, 30, 5000 };
	std::vector<int> _second_layer_limits_counter{ 5000, 10000, 45, 7000 };
	std::vector<int> _third_layer_limits_counter{ 10000, 20000, 60, 10000 };
	std::vector<int> _forth_layer_limits_counter{ 20000, 60, 15000 };
	int _angle_radial_diff_low_counter{ 30 };
	int _angle_radial_diff_high_counter{ 45 };
	float _alpha_1_couter{ 0.3 };
	float _alpha_2_couter{ 0.4 };
	float _alpha_3_couter{ 0.5 };

	//波束个数
	int _VmaxVn = 1;

	int _elnum{};
	int _aznum{};
	int _binnum{};
	vector<float> _nyquistVelocity;
	bool _diag;
	int _RadarMode;
	/*重要中间数据*/
	std::vector<std::vector<int>> _radialInformation;
	std::vector<std::vector<std::vector<float>>> _finalVelocity;
	std::vector<std::vector<std::vector<int>>> _finalFlag;
	std::vector<int> _processFlag;
	std::vector<std::vector<std::vector<float>>> _vynq3D;
	std::vector<std::vector<std::vector<float>>> _rawVvSort;
	std::vector<int> _azimuthSort;



	int _SubjectivityFlag = 0;
	std::vector<vector<AzRangeArea>> _AzBinArea;
	std::vector<int> _Subjectivity_Elindex;
	std::vector<vector<float>> _SubjectivityRef;
	std::vector<vector<int>> _SubjectivityAz;

	std::vector < vector<vector<int>>> _good_point_mask;
};


inline std::vector<float> CalculateAbsoluteDifferences(const std::vector<float>& inputVector);

inline double CalculateNanMean(const std::vector<short>& vec, size_t start, size_t end);

inline float CalculateMedian(std::vector<float>& values);


