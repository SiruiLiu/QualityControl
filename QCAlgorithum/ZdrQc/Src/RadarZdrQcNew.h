#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../../../Tools/RunTimeRecord.h"

const Vec2D<double>::Type gaussian_kenerl = {
	{8.64405711e-22, 4.24835426e-18, 7.68120469e-15, 5.10908903e-12,
		1.25015287e-09, 1.12535175e-07, 3.72665317e-06, 4.53999298e-05,
		2.03468369e-04, 3.35462628e-04, 2.03468369e-04, 4.53999298e-05,
		3.72665317e-06, 1.12535175e-07, 1.25015287e-09, 5.10908903e-12,
		7.68120469e-15, 4.24835426e-18, 8.64405711e-22},
	{ 3.48726153e-19, 1.71390843e-15, 3.09881914e-12, 2.06115362e-09,
		5.04347663e-07, 4.53999298e-05, 1.50343919e-03, 1.83156389e-02,
		8.20849986e-02, 1.35335283e-01, 8.20849986e-02, 1.83156389e-02,
		1.50343919e-03, 4.53999298e-05, 5.04347663e-07, 2.06115362e-09,
		3.09881914e-12, 1.71390843e-15, 3.48726153e-19 },
	{ 2.57675711e-18, 1.26641655e-14, 2.28973485e-11, 1.52299797e-08,
		3.72665317e-06, 3.35462628e-04, 1.11089965e-02, 1.35335283e-01,
		6.06530660e-01, 1.00000000e+00, 6.06530660e-01, 1.35335283e-01,
		1.11089965e-02, 3.35462628e-04, 3.72665317e-06, 1.52299797e-08,
		2.28973485e-11, 1.26641655e-14, 2.57675711e-18 },
	{ 3.48726153e-19, 1.71390843e-15, 3.09881914e-12, 2.06115362e-09,
		5.04347663e-07, 4.53999298e-05, 1.50343919e-03, 1.83156389e-02,
		8.20849986e-02, 1.35335283e-01, 8.20849986e-02, 1.83156389e-02,
		1.50343919e-03, 4.53999298e-05, 5.04347663e-07, 2.06115362e-09,
		3.09881914e-12, 1.71390843e-15, 3.48726153e-19 },
	{ 8.64405711e-22, 4.24835426e-18, 7.68120469e-15, 5.10908903e-12,
		1.25015287e-09, 1.12535175e-07, 3.72665317e-06, 4.53999298e-05,
		2.03468369e-04, 3.35462628e-04, 2.03468369e-04, 4.53999298e-05,
		3.72665317e-06, 1.12535175e-07, 1.25015287e-09, 5.10908903e-12,
		7.68120469e-15, 4.24835426e-18, 8.64405711e-22 }
};


using json = nlohmann::json;

class RadarZdrQcNew
{
public:
	RadarZdrQcNew();
	Vec3D<float>::Type Impl_RadarZdrQcNew_ZdrQc(const Vec3D<float>::Type& inZdr, const Vec3D<float>::Type& indBZ, int32_t iel, int32_t iaz, int32_t irange, json& param);
	Vec3D<float>::Type Impl_RadarZdrQc_quickQCFilter(const Vec3D<float>::Type& inZdr, json& param);
private:
	void initializeParam(int32_t iel, int32_t iaz, int32_t irange, json& param);
	Vec3D<float>::Type outlierFilter_bin(const Vec3D<float>::Type& inZdr);
	Vec3D<float>::Type outlierFilter_az(const Vec3D<float>::Type& inZdr);
	bool isEdgePoint(float preV, float afterV);
	Vec3D<float>::Type outlierFilter_edge(const Vec3D<float>::Type& inZdr, const Vec3D<float>::Type& indBZ);
	Vec3D<float>::Type gaussian_zdr_filter(const Vec3D<float>::Type& inZdrEdge, const Vec3D<float>::Type& inZdr);
	std::pair<Vec2D<double>::Type, Vec2D<double>::Type> meshgrid(float startx, int32_t numx, float stepx, float starty, int32_t numy, float stepy);
	void generate_gaussian_kernel(int32_t wid_bin, int32_t wid_az, float sigma_x, float sigma_y);
	int32_t generateWinData(const Vec3D<float>::Type& inZdr, int32_t el, int32_t azBe, int32_t azEnd, int32_t binBe, int32_t binEnd, Vec2D<float>::Type& ret);

	Vec3D<float>::Type RadarZdrQcNew::Impl_BinRestrainShake(const Vec3D<float>::Type& inZdr);
private:
	int32_t _elnum;			//仰角层数
	int32_t _aznum;			//方位角个数
	int32_t _binnum;		//距离库数
	int32_t _gaussiankenerlFlag;
	Vec2D<double>::Type _gaussian_kenerl;

	float	_outlier_bin_th;	// 径向异常值剔除阈值
	float	_outlier_az_th;		// 方位异常值剔除阈值
	int32_t	_gaussian_az_win;
	int32_t	_gaussian_bin_win;
	float _gaussian_sigma_az;
	float _gaussian_sigma_bin;

	float _quickQC_thr1 = 2;
	float _quickQC_thr2 = 3;

};
