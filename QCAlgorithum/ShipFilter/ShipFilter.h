#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../Tools/cnpy.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../DiscretePointRemove/Src/DiscretePointRemove.h"

using json = nlohmann::json;


const std::vector<float> waveShape_raw = { -89.14792271, -89.21101513, -88.87748067, -88.71008756, -88.11968649, -88.10397614, -88.30686606, -88.30598199, -87.33494223, -86.3150318, -86.16628134, -86.20976415, -85.03580632,
-84.38552948, -83.81614513, -83.29694908, -82.85700143, -82.54057116, -81.88924647, -81.11832549, -81.26700211, -80.46077783, -79.98263922, -80.09370761, -78.82694058, -78.70179698, -78.45027635, -77.66253749, -77.90869937,
-77.11943479, -77.10565768, -76.37996652, -76.08510011, -76.00014544, -75.45488393, -75.19967795, -74.8454414, -74.7307033, -74.26455474, -74.0799683, -73.76152111, -73.51723833, -73.22839369, -72.84071395, -72.86552407, 
-72.36617131, -72.50467874, -71.71346997, -72.04213085, -71.31300595, -71.44705235, -71.02606899, -70.78616049, -70.76413672, -70.33422592, -70.44416289, -69.96654321, -69.81599372, -69.76424308, -69.45804394, -69.42195724,
-69.08551885, -68.93223154, -68.96177557, -68.54409467, -68.37298564, -68.52383469, -68.18583718, -67.80273959, -67.94438068, -67.98569684, -67.60205342, -67.31521473, -67.35030552, -67.43201537, -67.22093003, -66.84088246,
-66.6711617, -66.76166833, -66.8647212, -66.77911836, -66.52860809, -66.26442286, -66.11424012, -66.05985281, -66.03996159, -66.04514065, -66.08432812, -66.13458174, -66.1374283, -66.00650861, -65.74894178, -65.42160545,
-65.11999604, -64.88097118, -64.71167616, -64.6218734, -64.60203012, -64.63406405, -64.68548245, -64.73590765, -64.77737088, -64.80004509, -64.79429503, -64.73340885, -64.64297255, -64.57191781, -64.53873543, -64.55163218,
-64.62764573, -64.77233199, -64.96449845, -65.11443371, -65.09276558, -64.8452035, -64.49065352, -64.21370537, -64.29293428, -64.98122441, -66.21302255, -67.11913703, -66.25017715, -64.42594002, -63.33354814, -63.68384267,
-65.76369217, -68.21295353, -66.35761303, -63.89915132, -63.65721367, -65.78979342, -67.87765951, -65.74024945, -64.37314979, -65.32680717, -66.87037453, -66.4796002, -65.80138528, -65.447596, -65.97848819, -67.77850095, 
-65.91399076, -64.62176307, -68.55859212, -66.90011105, -63.90917727, -69.44264313, -66.48030276, -63.76817634, -72.82976123, -64.70899257, -65.34353339, -71.55455407, -63.74689023, -71.31690841, -65.67678246, -66.46044592,
-69.95273516, -65.40973525, -72.35455892, -66.21775621, -70.04912039, -68.09122298, -67.8811717, -70.52071458, -66.57981169, -73.16079736, -65.61301055, -74.14016787, -65.09807887, -70.7176364, -65.46638631, -66.4326808,
-67.77310449, -63.46386717, -74.44683135, -62.46077453, -68.73003265, -64.43227026, -62.92336017, -71.27566662, -62.24191696, -64.74424573, -67.77882026, -61.96020754, -65.67127157, -67.41105666, -62.18485412, -64.89511468,
-69.73240188, -63.15853046, -63.48890942, -69.67324611, -66.97562143, -63.85378197, -64.38769403, -56.7511556, -25.12360444, -10.28845872, -2.47023202, 0, -2.470225351, -10.28845956, -25.12378526, -56.75589883, -64.3797875,
-63.8470974, -66.96718681, -69.67974967, -63.47667449, -63.17308216, -69.68910431, -64.90182986, -62.16992637, -67.41018429, -65.68695157, -61.9433137, -67.7932293, -64.80635433, -62.23791323, -71.22492419, -62.94601825,
-64.41973974, -68.77984538, -62.4451898, -74.43947959, -63.495557, -67.7450254, -66.45185584, -65.42913482, -70.67793138, -65.09398115, -74.06254054, -65.63094756, -73.12637853, -66.58825491, -70.57473484, -67.9103662,
-68.02418946, -69.9934192, -66.21771265, -72.31650955, -65.41463785, -69.96740381, -66.46219049, -65.68553677, -71.35825819, -63.77230535, -71.61277122, -65.29231542, -64.71252363, -72.8244693, -63.78074501, -66.48991089, 
-69.47642572, -63.91868296, -66.88858427, -68.5468163, -64.65913789, -65.95609796, -67.76473994, -65.96181653, -65.44915039, -65.80972628, -66.44298995, -66.78658929, -65.32923395, -64.3764083, -65.74642054, -67.9074693,
-65.78171565, -63.65217802, -63.9000729, -66.34623295, -68.20205999, -65.75320274, -63.67951411, -63.33754928, -64.43238182, -66.2561769, -67.14101645, -66.19175157, -64.939809, -64.27414147, -64.22102275, -64.53027906, 
-64.90581394, -65.14451202, -65.15029771, -64.96642107, -64.75624607, -64.61193844, -64.53405942, -64.53598177, -64.6032975, -64.68826087, -64.76702255, -64.8122839, -64.82371439, -64.80147648, -64.75632821, -64.70617223,
-64.65163704, -64.61317593, -64.62126516, -64.70689146, -64.89004612, -65.14467772, -65.44925334, -65.76900075, -66.02970072, -66.16536217, -66.16485168, -66.11959953, -66.06470931, -66.03436639, -66.0651723, -66.12810695,
-66.28129051, -66.53568139, -66.73896217, -66.77702579, -66.69220259, -66.68617015, -66.88764361, -67.23781975, -67.45655337, -67.36502497, -67.28956524, -67.57010783, -67.96966879, -67.91364552, -67.85453391, -68.24556016,
-68.56157751, -68.3827634, -68.57932455, -68.98662757, -68.90011355, -69.11152497, -69.47671039, -69.36160738, -69.65703939, -69.85735979, -69.96489497, -70.35256983, -70.28848961, -70.83484376, -70.75395068, -70.9250616,
-71.40171738, -71.29164789, -72.05750322, -71.72018011, -72.40632776, -72.27972461, -72.77766692, -72.91592004, -73.276675, -73.46918551, -73.79006631, -74.0608421, -74.22851639, -74.63721508, -74.95588488, -75.29234549,
-75.3862504, -75.95556012, -76.13392679, -76.6425817, -77.0005645, -76.99751072, -77.74252967, -77.72445513, -78.46731249, -78.82510814, -78.7802972, -80.0506893, -79.93769367, -80.02815666, -81.18631568, -81.16942529,
-81.38857877, -82.45153724, -82.72229267, -83.56319266, -84.07256348, -83.98573821, -84.8819804, -85.27385065, -86.33015344, -87.07524898, -87.04120571, -87.57742983, -87.95321121, -88.71176616, -89.01269931, -89.06978316,
-88.81440615, -89.29710535, -88.97616215 };

struct FillValueResolution
{
	float snr = 1;
	float vel = 0.5;
	float w = 1;
	float cc = 0.01;
	float zdr = 0.1;
	float dp = 1;
	float velv = 0.5;
};


class ShipFilter
{
public:
	ShipFilter(const int32_t el, const int32_t az, const int32_t bin, const Vec1D<float>::Type& elList, bool bgrob, const Vec3D<unsigned char>::Type& grobFlag, json paramJson, json lsdParamJson);
	void Impl_ShipFilter(Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inVelv, Vec3D<float>::Type& inWid, 
		Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt);
private:
	void calcLinalg(const Vec3D<float>::Type& inSnr);

	void calcStaticData(const Vec3D<float>::Type& inSnr, const Vec3D<float>::Type& inVel, const Vec3D<float>::Type& inWid, const Vec3D<float>::Type& inZdr, const Vec3D<float>::Type& inCc, const Vec3D<float>::Type& inDp, const Vec3D<float>::Type& inVelv);
	// 找出ShipBodyZone， 船体区域
	void shipBodyFilter(Vec3D<float>::Type& inSnr, Vec3D<float>::Type& inVelv);
	void shipPulseCompressionFilter(Vec3D<bool>::Type& shipBodyCond, Vec3D<float>::Type& inVelv);
	// 信噪抑制
	Vec3D<float>::Type pulseCompressionSuppress(const Vec3D<float>::Type& inSnr, const Vec3D<float>::Type& inSnrEx,const Vec3D<bool>::Type& shipBodyCond, const Vec3D<bool>::Type& shipPulseCompressionZone);

	// 尖峰滤波器
	Vec3D<bool>::Type spikeRFIFilter(const Vec3D<float>::Type& inSnr);

	// 层状天气滤除
	Vec3D<bool>::Type flakyFilter( Vec3D<float>::Type& inSnr, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inWid, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inVelv);

	// 离散点滤除
	Vec3D<bool>::Type lsdFilter( Vec3D<float>::Type& inSnr, Vec3D<float>::Type& oldSnr);

	// 填充(差值填充)
	void interp_fill(Vec3D<bool>::Type& cond, Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inVelv, Vec3D<float>::Type& inWid,
		Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt);

	void interp_fillnew(Vec3D<bool>::Type& cond, Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inVelv, Vec3D<float>::Type& inWid,
			Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt);

	void interp_median(Vec3D<bool>::Type& cond, Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inVelv, Vec3D<float>::Type& inWid,
		Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt);

	void interp_near(Vec3D<bool>::Type& cond, Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inVelv, Vec3D<float>::Type& inWid,
		Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt);

	void otherVariablFilter(const Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt);

	void dataRemove(Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inVelv, Vec3D<float>::Type& inWid,
		Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt);

	void initializeJson(json paramJson);
	// 计算限制仰角层
	int32_t calcLimitElNum(float angle);

	void initTempData();

	// 信处脉压波形图数据
	void initWaveShapeData(const Vec1D<float>::Type& inData);

	// 二维开窗取中值
	float get_median(const Vec3D<float>::Type& inData, int32_t azwin, int32_t binwin, int32_t elIdx, int32_t azIdx, int32_t binIdx, bool bZero = true);
	float get_sqi(const Vec3D<float>::Type& inData, float inWid, float halfVmax, int32_t elIdx, int32_t azIdx, int32_t binIdx);
	float get_std_data(const Vec3D<float>::Type& inData, int32_t azwin, int32_t binwin, int32_t elIdx, int32_t azIdx, int32_t binIdx, bool negatives, float extra = 0.0f);
	float get_vgz_data(const Vec3D<float>::Type& inData, const int32_t elStep, int32_t elIdx, int32_t azIdx, int32_t binIdx);
	float get_linalg_data(const Vec3D<float>::Type& inData, int32_t azwin, int32_t binwin, int32_t elIdx, int32_t azIdx, int32_t binIdx);
	float calcRangeValidRate(const Vec3D<float>::Type& inData, int el, int az, int32_t start, int32_t end);
	float calculateMeanWithRounding(const Vec3D<float>::Type& inData, int32_t elBe, int32_t elEnd, int32_t azBe, int32_t azEnd, int32_t binBe, int32_t binEnd, float resolution, bool bRound = true);
	float calculateMedian(const Vec3D<float>::Type& inData, int32_t elBe, int32_t elEnd, int32_t azBe, int32_t azEnd, int32_t binBe, int32_t binEnd);

	void WriteDataTestZone(Vec3D<bool>::Type& src, Vec3D<float>::Type& dst);
	void WriteDataTestZone(Vec3D<bool>::Type& cond1, Vec3D<bool>::Type& cond2, Vec3D<float>::Type& dst);
	void WriteDataTest(Vec3D<float>::Type& src, Vec3D<float>::Type& dst, bool bnegative);
	int32_t		_elnum;
	int32_t		_aznum;
	int32_t		_binnum;
	int32_t		_elLimit;
	Vec1D<float>::Type	_elList;
	json _lsdJson;

	// 存储特征量计算数据
	Vec3D<float>::Type _sqi_data;
	Vec3D<float>::Type _vgz_data;
	Vec3D<float>::Type _texture_data;
	Vec3D<float>::Type _snr_median_data;
	Vec3D<float>::Type _snr_diff_median_data;
	//Vec3D<float>::Type _snr_medianEx_data;
	//Vec3D<float>::Type _snr_diff_medianEx_data;
	Vec3D<float>::Type _velv_median_data;
	Vec3D<float>::Type _linalg_data;
	Vec3D<float>::Type _vel_std_data;
	Vec3D<float>::Type _velv_std_data;
	Vec3D<float>::Type _dp_std_data;
	Vec3D<float>::Type _velv_diff_ShipBody_velv_data;
	Vec3D<float>::Type _validRecalcRate_data;
	Vec3D<float>::Type _flakyRate_data;
	Vec3D<unsigned char>::Type _grobRemoveFlag;
	bool _bGrobRemove;

	// json解析后参数
	float _elLimitAngle;
	Vec1D<float>::Type _waveShape;
	Vec1D<float>::Type _waveShapeSup;
	Vec3D<bool>::Type _shipBodyZone;
	Vec3D<bool>::Type _shipPulseCompressioZone;

	float _waveShapeOffset;
	float _waveShapeSupOffset;
	bool _bShipBodyFilterFlag;
	float _coreSnrDiffMedianth; // 船舶核心信噪阈值
	float _snrDiffMedianth;
	float _texttureDatath;
	float _vgzDatath;
	float _bodySqiDatath;
	float _velvDiffMedianth;
	bool _shipPulseCompressionFilterFlag;
	bool _shipPulseCompressionFilterCondFlag;
	float _velvDiffShipBodyVelvDatath;
	float _pcSqith;
	float _pcLinalgth;
	float _pcTextureth;
	bool _shipPulseCompressionEdgeZoneCondFlag;
	float _pcEdgeDpstdth;
	float _pcEdgeVelstdth;
	float _pcEdgeVelvstdth;
	float _pcEdgeSqith;
	float _pcEdgeLinalgth;
	bool _pulseCompressionSuppressFlag;  // 信噪抑制标记
	bool _spikeRFIFilterFlag;
	bool _spikeRFIFilterCondFlag;
	int32_t _spike_az_win;
	float _spike_valid_point_rate_th;
	bool _isFlakyFilterFlag;
	float _flakyRate;
	bool _isLsdFilterFlag;
	bool _isFillFlag;
	int32_t _fill_win_el;
	int32_t _fill_win_az;
	int32_t _fill_win_bin;
	float _fill_validRate;
	int32_t _fill_validNumLimit;
	std::string _fillType;
	std::string _interpMethod;
	bool _isWgileGrob;
	FillValueResolution _fillResolution;
};



float calcMedian(std::vector<float>& values);


void initVec3(Vec3D<float>::Type& vec3, int x, int y, int z);


// 注意这里没有检查flagCond条件的维度数据是否与inputDatas维度的安全性(理论要求flagCond的维度信息是多于inputDatas)
// 不然要宕机

template<typename... InputDatas>
void modifyDataBasedOnFlag(const Vec3D<bool>::Type& flagCond, float nanValue, InputDatas&... inputDatas) {
	(([&](auto& inputData) {
		const int32_t numElements = flagCond.size();
#pragma omp parallel for
		for (int32_t el = 0; el < numElements; ++el) {
			const int32_t numAzimuths = flagCond[el].size();

			for (int32_t az = 0; az < numAzimuths; ++az) {
				const int32_t numBins = flagCond[el][az].size();

				for (int32_t bin = 0; bin < numBins; ++bin) {
					if (flagCond[el][az][bin]) {
						inputData[el][az][bin] = nanValue;
					}
				}
			}
		}
		})(inputDatas), ...);
}


template <typename T>
std::vector<int> SelfArgSort(const std::vector<T>& v)
{
	std::vector<int> idx(v.size());
	std::iota(idx.begin(), idx.end(), 0);
	std::sort(idx.begin(), idx.end(), [&v](int i1, int i2) { return v[i1] < v[i2]; });
	return idx;
}