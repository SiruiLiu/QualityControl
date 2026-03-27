#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../Tools/RunTimeRecord.h"
#include "../../../Tools/UtilSpdlog.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"


using json = nlohmann::json;




class FillHole
{
public:
	int _ltysnrMinFlag = 1;
	float _ltyArea = 100;
	Vec3D<unsigned char>::Type _remove_flags;
	void DoFillHole(SVariableData& data, json jsonParamObj);
	void DoFillHole_snr(SVariableData& data, const Vec3D<unsigned char>::Type remove_flag, json jsonParamObj);
	/*µ¥¶ÀÅ×³ökdpµÄÌî³ä*/
	void fill_MeanKdp(vector<vector<vector<float>>>& arrDbz,
		vector<vector<vector<float>>>& arrKdp,
		int el_Winds, int az_Winds, int bin_Winds);
private:

	float _pim = 3.141592653;
	bool Equal_Float(float a, float b, float epsilon = 0.001f);

	vector<vector<vector<float>>> vel_Even(const vector<vector<vector<float>>>& inVel);
	void fill_Basic(vector<vector<vector<float>>>& arrVel, vector<vector<vector<float>>>& arrDbz, vector<vector<vector<float>>>& arrWid, vector<vector<vector<float>>>& arrSnr, float minSnr, int holeRange, float foleRatio);
	void fill_Basic_snr(vector<vector<vector<float>>>& arrVel, vector<vector<vector<float>>>& arrDbz, vector<vector<vector<float>>>& arrWid, vector<vector<vector<float>>>& arrSnr, float minSnr, int holeRange, float foleRatio);

	void fill_DoubleBias(vector<vector<vector<float>>>& arrDbz,
		vector<vector<vector<float>>>& arrCc,
		vector<vector<vector<float>>>& arrZdr,
		vector<vector<vector<float>>>& arrDp,
		int el_Winds, int az_Winds, int bin_Winds, float Max);

	void three_Fill(vector<vector<vector<float>>>& arrDbz, int holeRange, float foleRatio);
	vector<vector<vector<float>>> weightBinFill(const vector<vector<vector<float>>>& IuputData, int az_Winds, int bin_Winds);
	vector<vector<vector<float>>> weightBinFill_snr(const vector<vector<vector<float>>>& IuputData, const vector<vector<vector<float>>> inSnr, float snr_thr, int az_Winds, int bin_Winds);

	float GetVelDataMode(std::vector<float>& vec);
	void SmallRegionPointsRemove(cv::Mat& Src, cv::Mat& Dst, int AreaLimit, int CheckMode, int NeihborMode);
	vector<float> CountQuartile(vector<float>& intsets);
};