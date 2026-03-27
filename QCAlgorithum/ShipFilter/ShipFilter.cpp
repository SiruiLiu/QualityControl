#include "ShipFilter.h"



void initVec3(Vec3D<float>::Type& vec3, int x, int y, int z)
{
	vec3.resize(x);
	for (auto& vec2 : vec3)
	{
		vec2.resize(y);
		for (auto& vec1 : vec2)
		{
			vec1.resize(z, NanValue);
		}
	}
}



float calcMedian(std::vector<float>& values)
{
	std::size_t size = values.size();
	if (size == 0)
	{
		return 0.0f;
	}
	std::sort(values.begin(), values.end());
	size_t middle = size / 2;
	if (size % 2 == 0)
	{
		return ((values[middle - 1] + values[middle]) / 2.0);
	}
	else
	{
		return values[middle];
	}

}

ShipFilter::ShipFilter(const int32_t el, const int32_t az, const int32_t bin, const Vec1D<float>::Type& elList, bool bgrob, const Vec3D<unsigned char>::Type& grobFlag, json paramJson, json lsdParamJson)
{
	_elnum = el;
	_aznum = az;
	_binnum = bin;
	_elList = elList;
	_lsdJson = lsdParamJson;
	_bGrobRemove = bgrob;
	_grobRemoveFlag = grobFlag;
	initializeJson(paramJson);
	_elLimit = calcLimitElNum(_elLimitAngle);
	initTempData();
	initWaveShapeData(waveShape_raw);
}

void ShipFilter::Impl_ShipFilter(Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inVelv, Vec3D<float>::Type& inWid, 
	Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt)
{
	calcStaticData(inSnr, inVel, inWid, inZdr, inCc, inDp, inVelv);
	auto srcSnrCopy = inSnr;
	auto srcvelvCopy = inVelv;
	if (_bShipBodyFilterFlag)
		shipBodyFilter(srcSnrCopy, srcvelvCopy);
	modifyDataBasedOnFlag(_shipBodyZone, NanValue, inSnr, inVel, inWid, inZdr, inCc, inDp, inVelv);

 	
	calcLinalg(srcSnrCopy);

	// 开窗处理径向脉冲压缩
	if (_shipPulseCompressionFilterFlag)
		shipPulseCompressionFilter(_shipBodyZone, srcvelvCopy);

	// 信噪抑制器
	if (_pulseCompressionSuppressFlag)
		inSnr = pulseCompressionSuppress(srcSnrCopy, inSnr, _shipBodyZone, _shipPulseCompressioZone);
	else
		modifyDataBasedOnFlag(_shipPulseCompressioZone, NanValue, inSnr);
	
	if (_shipPulseCompressionFilterFlag)
		modifyDataBasedOnFlag(_shipPulseCompressioZone, NanValue, inVel, inWid, inZdr, inCc, inDp, inVelv);

	
	// 尖峰滤波
	Vec3D<bool>::Type spikeFilterZone(_elLimit, Vec2D<bool>::Type(_aznum, Vec1D<bool>::Type(_binnum, false)));
	if (_spikeRFIFilterFlag)
	{
		spikeFilterZone = spikeRFIFilter(inSnr);
		modifyDataBasedOnFlag(spikeFilterZone, NanValue, inSnr, inVel, inWid, inZdr, inCc, inDp, inVelv);
	}

	// 片状回波滤除
	Vec3D<bool>::Type flakyFilterZone(_elLimit, Vec2D<bool>::Type(_aznum, Vec1D<bool>::Type(_binnum, false)));
	if (_isFlakyFilterFlag)
	{
		flakyFilterZone = flakyFilter(inSnr, inVel, inWid, inZdr, inCc, inDp, inVelv);
		modifyDataBasedOnFlag(flakyFilterZone, NanValue, inSnr, inVel, inWid, inZdr, inCc, inDp, inVelv);
	}


	// 离散点滤除
	Vec3D<bool>::Type lsdFilterZone(_elLimit, Vec2D<bool>::Type(_aznum, Vec1D<bool>::Type(_binnum, false)));
	if (_isLsdFilterFlag)
	{
		lsdFilterZone = lsdFilter(inSnr, srcSnrCopy);
		modifyDataBasedOnFlag(lsdFilterZone, NanValue, inSnr, inVel, inWid, inZdr, inCc, inDp, inVelv);
	}

	// 其它参量滤除， 以信噪为标准
	otherVariablFilter(inSnr, indBZ, indBZv, inWidv, inKdp, indBt);

	//填充
	if (_isFillFlag)
	{
		Vec3D<bool>::Type unionZone(_elLimit, Vec2D<bool>::Type(_aznum, Vec1D<bool>::Type(_binnum, false)));
#pragma omp parallel for
		for (int i = 0; i < _elLimit; ++i)
		{
			for (int j = 0; j < _aznum; ++j)
			{
				for (int k = 0; k < _binnum; ++k)
				{
					unionZone[i][j][k] = _shipBodyZone[i][j][k] | _shipPulseCompressioZone[i][j][k] | spikeFilterZone[i][j][k] | flakyFilterZone[i][j][k] | lsdFilterZone[i][j][k];
					if (EqualFloat(srcSnrCopy[i][j][k], NanValue))
						unionZone[i][j][k] = false;
				}
			} 
		}
		
		if (_interpMethod == "Median")
			interp_median(unionZone, inSnr, indBZ, indBZv, inVel, inVelv, inWid, inWidv, inCc, inZdr, inDp, inKdp, indBt);
		else if(_interpMethod == "Near")
			interp_near(unionZone, inSnr, indBZ, indBZv, inVel, inVelv, inWid, inWidv, inCc, inZdr, inDp, inKdp, indBt);
	}
	dataRemove(inSnr, indBZ, indBZv, inVel, inVelv, inWid, inWidv, inCc, inZdr, inDp, inKdp, indBt);
}

void ShipFilter::otherVariablFilter(const Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt)
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		if(el >= _elLimit)
			break;
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (inSnr[el][az][bin] == NanValue)
				{
					indBZ[el][az][bin] = NanValue;
					indBZv[el][az][bin] = NanValue;
					inWidv[el][az][bin] = NanValue;
					inKdp[el][az][bin] = NanValue;
					indBt[el][az][bin] = NanValue;
				}
			}
		}
	}
}


void ShipFilter::dataRemove(Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inVelv, Vec3D<float>::Type& inWid,
	Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt)
{
	if (_bGrobRemove && _isWgileGrob)
	{
#pragma omp parallel for
		for (int el = 0; el < _elnum; ++el)
		{
			//if (el >= _elLimit)
			//	break;
			for (int az = 0; az < _aznum; ++az)
			{
				for (int bin = 0; bin < _binnum; ++bin)
				{
					if (_grobRemoveFlag[el][az][bin] == 1)
					{
						indBZ[el][az][bin] = NanValue;
						indBZv[el][az][bin] = NanValue;
						inVel[el][az][bin] = NanValue;
						inVelv[el][az][bin] = NanValue;
						inWid[el][az][bin] = NanValue;
						inWidv[el][az][bin] = NanValue;
						inCc[el][az][bin] = NanValue;
						inZdr[el][az][bin] = NanValue;
						inDp[el][az][bin] = NanValue;
						inKdp[el][az][bin] = NanValue;
						//indBt[el][az][bin] = NanValue;
						inSnr[el][az][bin] = NanValue;
					}
				}
			}
		}
	}
}

void ShipFilter::calcLinalg(const Vec3D<float>::Type& inSnr)
{
	auto zone = _shipBodyZone;
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		if (el >= _elLimit)
			break;
		for (int az = 0; az < _aznum; ++az)
		{
			int32_t binStart = 0, binEnd = 0;
			for (int bin = binEnd; bin < _binnum; ++bin)
			{
				if (!zone[el][az][bin])
					continue;
				binStart = bin >= 200 ? (bin - 200) : 0;
				binEnd = (bin + 200) < _binnum ? (bin + 200) : (_binnum - 1);
				for (int i = binStart; i <= binEnd; ++i)
				{
					zone[el][az][i] = true;
				}
			}
		}
	}


#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		if (el >= _elLimit)
			break;
		for (int az = 0; az < _aznum; ++az)
		{
			int32_t binStart = 0, binEnd = 0;
			for (int bin = binEnd; bin < _binnum; ++bin)
			{
				if (!zone[el][az][bin] || EqualFloat(inSnr[el][az][bin], NanValue))
					continue;
				float linalg = get_linalg_data(inSnr, 0, 200, el, az, bin);
				_linalg_data[el][az][bin] = linalg;
			}
		}
	}
}


//--------------------------------------------private---------------------------------------------------------------------------
void ShipFilter::calcStaticData(const Vec3D<float>::Type& inSnr, const Vec3D<float>::Type& inVel, const Vec3D<float>::Type& inWid, const Vec3D<float>::Type& inZdr, const Vec3D<float>::Type& inCc, const Vec3D<float>::Type& inDp, const Vec3D<float>::Type& inVelv)
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		if (el >= _elLimit)
			break;
		//float Vmax = 3 * 1.0 / (4 * GlobalParam::PRTwide1List[el] * MicrosecondToSeconds * 94);
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (EqualFloat(inSnr[el][az][bin], NanValue))
					continue;
				float Vmax = GlobalParam::GlobalVMAX[el][az][bin];
				float snrv = inSnr[el][az][bin];
				float sqi, snrmedian, snrmedian_ex, velvmedian, texture, vgz, linalg;
				float velstd1, velstd2, velvstd1, velvstd2, dpstd1, dpstd2, minvel, minvelv, mindp;
				sqi = get_sqi(inSnr, inWid[el][az][bin], Vmax / 2, el, az, bin);
				_sqi_data[el][az][bin] = sqi;
				snrmedian = get_median(inSnr, 0, 20, el, az, bin);
				_snr_median_data[el][az][bin] = snrmedian;
				_snr_diff_median_data[el][az][bin] = snrv - snrmedian;

				/*snrmedian_ex = get_median(inSnr, 0, 50, el, az, bin);
				_snr_medianEx_data[el][az][bin] = snrmedian_ex;
				_snr_diff_medianEx_data[el][az][bin] = snrv - snrmedian_ex;*/

				velvmedian = get_median(inVelv, 0, 10, el, az, bin, false);
				_velv_median_data[el][az][bin] = velvmedian;

				texture = get_std_data(inSnr, 2, 5, el, az, bin, false);
				_texture_data[el][az][bin] = texture;
				vgz = get_vgz_data(inSnr, 1, el, az, bin);
				_vgz_data[el][az][bin] = vgz;
				/*linalg = get_linalg_data(inSnr, 0, 200, el, az, bin);
				_linalg_data[el][az][bin] = linalg;*/

				// 折叠
				velstd1 = get_std_data(inVel, 0, 10, el, az, bin, false);
				velstd2 = get_std_data(inVel, 0, 10, el, az, bin, true, 2 * Vmax);
				_vel_std_data[el][az][bin] = velstd1;

				velvstd1 = get_std_data(inVelv, 0, 10, el, az, bin, false);
				velvstd2 = get_std_data(inVelv, 0, 10, el, az, bin, true, Vmax);
				minvelv = velvstd1 > velvstd2 ? velvstd2 : velvstd1;
				_velv_std_data[el][az][bin] = minvelv;

				dpstd1 = get_std_data(inDp, 0, 10, el, az, bin, false);
				dpstd2 = get_std_data(inDp, 0, 10, el, az, bin, true, 360);
				mindp = dpstd1 > dpstd2 ? dpstd2 : dpstd1;
				_dp_std_data[el][az][bin] = mindp;
			}
		}
	}
}

void ShipFilter::shipBodyFilter(Vec3D<float>::Type& inSnr, Vec3D<float>::Type& inVelv)
{
	Vec3D<bool>::Type corecond(_elLimit, Vec2D<bool>::Type(_aznum, Vec1D<bool>::Type(_binnum, false)));
	Vec3D<bool>::Type cond(_elLimit, Vec2D<bool>::Type(_aznum, Vec1D<bool>::Type(_binnum, false)));
	if (!_bShipBodyFilterFlag)
		return;
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		if (el >= _elLimit)
			break;
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{				
				if(EqualFloat(_snr_diff_median_data[el][az][bin], NanValue)/* || EqualFloat(_snr_diff_medianEx_data[el][az][bin], NanValue)*/ ||
					EqualFloat(_texture_data[el][az][bin], NanValue) || EqualFloat(_vgz_data[el][az][bin], NanValue) ||
					EqualFloat(_sqi_data[el][az][bin], NanValue) ||EqualFloat(_velv_std_data[el][az][bin], NanValue) )
					continue;
				bool shipBodyCore = ((_snr_diff_median_data[el][az][bin] >= _coreSnrDiffMedianth /*|| _snr_diff_medianEx_data[el][az][bin] >= 2 * _coreSnrDiffMedianth*/) &&
					_texture_data[el][az][bin] >= _texttureDatath && _vgz_data[el][az][bin] <= _vgzDatath && _sqi_data[el][az][bin] >= _bodySqiDatath /*&& std::abs(inVelv[el][az][bin] - _velv_median_data[el][az][bin]) <= _velvDiffMedianth*/);

				if (shipBodyCore)
				{
					corecond[el][az][bin] = true;
					int32_t azStart = az >= 2 ? (az - 2) : 0;
					int32_t azEnd = (az + 2) < _aznum ? (az + 2) : (_aznum - 1);

					int32_t binStart = bin >= 3 ? (bin - 3) : 0;
					int32_t binEnd = (bin + 3) < _binnum ? (bin + 3) : (_binnum - 1);
					for (int i = binStart; i <= binEnd; ++i)
					{
						if (!cond[el][az][i] && !EqualFloat(_snr_diff_median_data[el][az][i], NanValue)/* && !EqualFloat(_snr_diff_medianEx_data[el][az][i], NanValue)*/)
						{
							cond[el][az][i] = (_snr_diff_median_data[el][az][i] >= _snrDiffMedianth /*|| _snr_diff_medianEx_data[el][az][i] >= 2 * _snrDiffMedianth*/);
						}
					}
					for (int j = azStart; j <= azEnd; ++j)
					{
						if (!cond[el][j][bin] && !EqualFloat(_snr_diff_median_data[el][j][bin], NanValue)/* && !EqualFloat(_snr_diff_medianEx_data[el][j][bin], NanValue)*/)
						{
							cond[el][j][bin] = (_snr_diff_median_data[el][j][bin] >= _snrDiffMedianth /*|| _snr_diff_medianEx_data[el][j][bin] >= 2 * _snrDiffMedianth*/);
						}
					}
				}
			}
		}
	}
#pragma omp parallel for
	for (int el = 0; el < _elLimit; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				// 赋值
				_shipBodyZone[el][az][bin] = (corecond[el][az][bin] | cond[el][az][bin]);
			}
		}
	}

}

void ShipFilter::shipPulseCompressionFilter(Vec3D<bool>::Type& shipBodyCond, Vec3D<float>::Type& inVelv)
{
	Vec3D<bool>::Type shipPulseCompressionCoreZoneCond(_elLimit, Vec2D<bool>::Type(_aznum, Vec1D<bool>::Type(_binnum, false)));
	Vec3D<bool>::Type shipPulseCompressionEdgeZoneCond(_elLimit, Vec2D<bool>::Type(_aznum, Vec1D<bool>::Type(_binnum, false)));
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		if (el >= _elLimit)
			break;
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (shipBodyCond[el][az][bin])
				{
					int32_t binStart = bin >= 200 ? (bin - 200) : 0;
					int32_t binEnd = (bin + 200) < _binnum ? (bin + 200) : (_binnum - 1);
					if (!_shipPulseCompressionFilterCondFlag)
					{
						for (int j = binStart; j <= binEnd; ++j)
						{
							shipPulseCompressionCoreZoneCond[el][az][j] = true;
							shipPulseCompressionEdgeZoneCond[el][az][j] = true;
						}
					}
					else
					{
						
						for (int j = binStart; j <= binEnd; ++j)
						{
// 							if (!EqualFloat(inVelv[el][az][j], NanValue) && !EqualFloat(_velv_median_data[el][az][bin], NanValue))
// 							{
// 								_velv_diff_ShipBody_velv_data[el][az][j] = std::abs(inVelv[el][az][j] - _velv_median_data[el][az][bin]);
// 							}
							if (!EqualFloat(inVelv[el][az][j], NanValue) && !EqualFloat(inVelv[el][az][bin], NanValue))
							{
								_velv_diff_ShipBody_velv_data[el][az][j] = std::abs(inVelv[el][az][j] - inVelv[el][az][bin]);
							}

							if (!shipPulseCompressionCoreZoneCond[el][az][j])
							{
								if (EqualFloat(_velv_diff_ShipBody_velv_data[el][az][j], NanValue) || _velv_diff_ShipBody_velv_data[el][az][j] > _velvDiffShipBodyVelvDatath ||
									/*_sqi_data[el][az][j] < _pcSqith ||*/ _linalg_data[el][az][j] > _pcLinalgth || _texture_data[el][az][j] < _pcTextureth)
								{
									shipPulseCompressionCoreZoneCond[el][az][j] = false;
								}
								else
								{
									shipPulseCompressionCoreZoneCond[el][az][j] = true;
								}
							}
							
							if (!_shipPulseCompressionEdgeZoneCondFlag)
							{
								shipPulseCompressionEdgeZoneCond[el][az][j] = false;
							}
							else if(!shipPulseCompressionEdgeZoneCond[el][az][j])
							{
								if (EqualFloat(_dp_std_data[el][az][j], NanValue) || _dp_std_data[el][az][j] < _pcEdgeDpstdth || _vel_std_data[el][az][j] < _pcEdgeVelstdth ||
									_velv_std_data[el][az][j] < _pcEdgeVelvstdth || _sqi_data[el][az][j] > _pcEdgeSqith || _linalg_data[el][az][j] > _pcEdgeLinalgth)
								{
									shipPulseCompressionEdgeZoneCond[el][az][j] = false;
								}
								else
								{
									shipPulseCompressionEdgeZoneCond[el][az][j] = true;
								}
							}
						}

					}
				}
			}
		}
	}
#pragma omp parallel for
	for (int elIdx = 0; elIdx < _elLimit; ++elIdx)
	{
		for (int azIdx = 0; azIdx < _aznum; ++azIdx)
		{
			for (int binIdx = 0; binIdx < _binnum; ++binIdx)
			{
				bool bCond = shipBodyCond[elIdx][azIdx][binIdx];
				auto& coreFlag = shipPulseCompressionCoreZoneCond[elIdx][azIdx][binIdx];
				auto& edgeFlag = shipPulseCompressionEdgeZoneCond[elIdx][azIdx][binIdx];

				if (bCond)
					coreFlag = false;
				if (bCond || coreFlag)
					edgeFlag = false;
				_shipPulseCompressioZone[elIdx][azIdx][binIdx] = coreFlag | edgeFlag;
			}
		}
	}
}

/// <summary>
/// 信噪抑制
/// </summary>
/// <param name="inSnr">原始信噪数据</param>
/// <param name="shipBodyCond">船舶主体区域</param>
/// <param name="shipPulseCompressionZone">脉压区域</param>
/// <returns>滤除后信噪</returns>
Vec3D<float>::Type ShipFilter::pulseCompressionSuppress(const Vec3D<float>::Type& inSnr, const Vec3D<float>::Type& inSnrEx, const Vec3D<bool>::Type& shipBodyCond, const Vec3D<bool>::Type& shipPulseCompressionZone)
{
	Vec3D<float>::Type retSnr(inSnrEx);
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		if (el >= _elLimit)
			break;
		int32_t midIdx = _waveShapeSup.size()/2 - 1;
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (!shipBodyCond[el][az][bin])
					continue;
				int32_t binStart = bin >= 200 ? (bin - 200) : 0;
				int32_t binEnd = (bin + 200) < _binnum ? (bin + 200) : (_binnum - 1);
				
				int32_t binStartCut = midIdx - (bin - binStart) + 1;
				int32_t	binEndCut = midIdx + (binEnd - bin) + 1;
				Vec1D<float>::Type tmpSnrData(inSnr[el][az].begin() + binStart , inSnr[el][az].begin() + binEnd + 1);
				Vec1D<float>::Type tmpAfterSnrData(retSnr[el][az].begin() + binStart, retSnr[el][az].begin() + binEnd + 1);
				Vec1D<float>::Type waveShape_cut, min_diag;
				// 截取脉压波形
				if (binEnd >= _binnum - 1)
					waveShape_cut.assign(_waveShapeSup.begin() + binStartCut + 1, _waveShapeSup.begin() + binEndCut + 1);
				else
					waveShape_cut.assign(_waveShapeSup.begin() + binStartCut, _waveShapeSup.begin() + binEndCut + 1);
				float snrv = inSnr[el][az][bin];
				for (int i = 0; i < waveShape_cut.size() && i < tmpSnrData.size(); ++i)
				{
					if (EqualFloat(tmpSnrData[i], NanValue) || EqualFloat(tmpAfterSnrData[i], NanValue))
					{
						min_diag.emplace_back(NanValue);
						continue;
					}
					float deltaV = waveShape_cut[i] + snrv + 1;
					deltaV = deltaV < 0 ? 0 : deltaV;
					deltaV = tmpSnrData[i] - deltaV;
					deltaV = std::min(deltaV, tmpAfterSnrData[i]);
					min_diag.emplace_back(deltaV);
				}


				for (int i = binStart; i <= binEnd; ++i)
				{
					retSnr[el][az][i] = min_diag[i-binStart];
				}
			}
		}
	}
#pragma omp parallel for
	for (int elIdx = 0; elIdx < _elLimit; ++elIdx)
	{
		for (int azIdx = 0; azIdx < _aznum; ++azIdx)
		{
			for (int binIdx = 0; binIdx < _binnum; ++binIdx)
			{
				if (retSnr[elIdx][azIdx][binIdx] < 0)
				{
					retSnr[elIdx][azIdx][binIdx] = NanValue;
				}
				if(!(shipBodyCond[elIdx][azIdx][binIdx] || shipPulseCompressionZone[elIdx][azIdx][binIdx]))
					retSnr[elIdx][azIdx][binIdx] = inSnr[elIdx][azIdx][binIdx];
			}
		}
	}
	return retSnr;
}

float ShipFilter::calcRangeValidRate(const Vec3D<float>::Type& inData, int el, int az, int32_t start, int32_t end)
{
	auto data = inData[el][az];
	int32_t cnt = end - start + 1, validCnt = 0;
#pragma omp parallel for reduction(+: validCnt)
	for (int binIdx = start; binIdx <= end; ++binIdx)
	{
		//cnt += 1;
		if (!EqualFloat(data[binIdx], NanValue))
		{
			validCnt += 1;
		}
	}
	if (cnt > 0)
		return validCnt / (cnt * 1.0);
	return 0.0f;
}

float ShipFilter::calculateMeanWithRounding(const Vec3D<float>::Type& inData, int32_t elBe, int32_t elEnd, int32_t azBe, int32_t azEnd, int32_t binBe, int32_t binEnd, float resolution, bool bRound)
{
	float sum = 0.0f;
	int count = 0;
#pragma omp parallel for reduction(+:sum) reduction(+:count)
	for (int el = elBe; el <= elEnd; ++el)
	{
		for (int az = azBe; az <= azEnd; ++az)
		{
			for (int bin = binBe; bin <= binEnd; ++bin) 
			{
				float value = inData[el][az][bin];
				if (EqualFloat(value, NanValue))
				{
					continue;
				}
				sum += value;
				count++;
			}
		}
	}
	float mean = sum / (count * 1.0);
	float ret = std::round(mean / resolution) * resolution;
	return ret;
}

float ShipFilter::calculateMedian(const Vec3D<float>::Type& inData, int32_t elBe, int32_t elEnd, int32_t azBe, int32_t azEnd, int32_t binBe, int32_t binEnd)
{
	std::vector<float> flattenedData;
	flattenedData.reserve((elEnd - elBe + 1) * (azEnd - azBe + 1) * (binEnd - binBe + 1));

	for (int el = elBe; el <= elEnd; ++el) {
		for (int az = azBe; az <= azEnd; ++az) {
			for (int bin = binBe; bin <= binEnd; ++bin) {
				float value = inData[el][az][bin];
				if (EqualFloat(value, NanValue)) {
					continue;
				}
				flattenedData.emplace_back(value);
			}
		}
	}
	std::sort(flattenedData.begin(), flattenedData.end());
	const size_t size = flattenedData.size();
	const size_t middle = size / 2;

	if (size % 2 == 0) {
		return (flattenedData[middle - 1] + flattenedData[middle]) / 2.0f;
	}
	else {
		return flattenedData[middle];
	}
}

Vec3D<bool>::Type ShipFilter::spikeRFIFilter(const Vec3D<float>::Type& inSnr)
{
	Vec3D<bool>::Type spikeFlag(_elLimit, Vec2D<bool>::Type(_aznum, Vec1D<bool>::Type(_binnum, false)));
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		if (el >= _elLimit)
			break;
		for (int az = 0; az < _aznum; ++az)
		{
			bool left_sparse_flag = false, right_sparse_flag = false;
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if(EqualFloat(inSnr[el][az][bin], NanValue))
					continue;
				int32_t azStart = az >= _spike_az_win ? (az - _spike_az_win) : 0;
				int32_t azEnd = (az + _spike_az_win) < _aznum ? (az + _spike_az_win) : (_aznum - 1);
				int32_t binStart = bin >= 10 ? (bin - 10) : 0;
				int32_t binEnd = (bin + 10) < _binnum ? (bin + 10) : (_binnum - 1);
				float validRate = calcRangeValidRate(inSnr, el, az, binStart, binEnd);
				_validRecalcRate_data[el][az][bin] = validRate;
				if(validRate <  (1 -_spike_valid_point_rate_th))
					continue;
				// 开窗区间左侧寻早稀疏径向
				Vec1D<float>::Type left_sparse_az;
				for (int leftIdx = azStart; leftIdx < az; ++leftIdx)
				{
					validRate = calcRangeValidRate(inSnr, el, leftIdx, binStart, binEnd);
					_validRecalcRate_data[el][leftIdx][bin] = validRate;
					if (validRate < _spike_valid_point_rate_th)
						left_sparse_az.emplace_back(leftIdx);
				}
				if(left_sparse_az.empty())
					continue;
				// 开窗区间右侧寻早稀疏径向
				bool right_sparse_flag = false;
				Vec1D<float>::Type right_sparse_az;
				for (int rightIdx = az+1; rightIdx <= azEnd; ++rightIdx)
				{
					if(rightIdx >= _aznum)
					{
						right_sparse_flag = false;
						break;
					}
					validRate = calcRangeValidRate(inSnr, el, rightIdx, binStart, binEnd);
					_validRecalcRate_data[el][rightIdx][bin] = validRate;
					if (validRate < _spike_valid_point_rate_th)
					{
						right_sparse_flag = true;
						right_sparse_az.emplace_back(rightIdx);
					}
				}
				if(!right_sparse_flag)
					continue;
				bool flag = true;
				int32_t left_az = left_sparse_az.back();
				int32_t	right_az = right_sparse_az.front();
				for (int azIdx = left_az + 1; azIdx < right_az; ++azIdx)
				{
					validRate = calcRangeValidRate(inSnr, el, azIdx, binStart, binEnd);
					_validRecalcRate_data[el][azIdx][bin] = validRate;
					if (validRate < _spike_valid_point_rate_th)
					{
						flag = false;
						//break;  // 这里先屏蔽掉break， 是因为测试过程中记录了_validRecalcRate_data
					}
				}
				if (flag)
				{
					for (int i = left_az+1; i < right_az; ++i)
					{
						for (int j = binStart; j <= binEnd; ++j)
						{
							spikeFlag[el][i][j] = true;
						}
					}
				}
			}
		}
	}
	return spikeFlag;
}

Vec3D<bool>::Type ShipFilter::flakyFilter( Vec3D<float>::Type& inSnr, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inWid, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inVelv)
{
	Vec3D<bool>::Type flakyCond(_elLimit, Vec2D<bool>::Type(_aznum, Vec1D<bool>::Type(_binnum, false)));
	auto copySnr = inSnr;
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		if (el >= _elLimit)
			break;
		auto upElData = copySnr[el + 1];
		auto elData = copySnr[el];
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if(EqualFloat(copySnr[el][az][bin], NanValue))
					continue;
				int32_t azStart = az >= 5 ? (az - 5) : 0;
				int32_t azEnd = (az + 5) < _aznum ? (az + 5) : (_aznum - 1);
				int32_t binStart = bin >= 20 ? (bin - 20) : 0;
				int32_t binEnd = (bin + 20) < _binnum ? (bin + 20) : (_binnum - 1);

				int64_t validCnt = 0, upvalidCnt = 0;
				float rate = 0.0f;
				for (int i = azStart; i <= azEnd; ++i)
				{
					for (int j = binStart; j <= binEnd; ++j)
					{
						if (!EqualFloat(elData[i][j], NanValue))
							++validCnt;
						if (!EqualFloat(upElData[i][j], NanValue))
							++upvalidCnt;
					}
				}
				
				if (validCnt != 0)
				{
					rate = upvalidCnt / (validCnt * 1.0f);
					_flakyRate_data[el][az][bin] = rate;
				}
				else
					_flakyRate_data[el][az][bin] = 0;
				if (_flakyRate_data[el][az][bin] <= _flakyRate)
					flakyCond[el][az][bin] = true;
			}
		}
	}
	return flakyCond;
}

Vec3D<bool>::Type ShipFilter::lsdFilter( Vec3D<float>::Type& inSnr, Vec3D<float>::Type& oldSnr)
{
	DiscretePointRemove discreterm(_lsdJson);
	Vec3D<float>::Type retSnr = discreterm.Impl_RemoveDp(inSnr);
	Vec3D<bool>::Type cond(_elLimit, Vec2D<bool>::Type(_aznum, Vec1D<bool>::Type(_binnum, false)));
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		if (el >= _elLimit)
			continue;
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (EqualFloat(retSnr[el][az][bin], NanValue))
					cond[el][az][bin] = true;
				if (EqualFloat(oldSnr[el][az][bin], NanValue))
					cond[el][az][bin] = false;
			}
		}
	}
	return cond;
}


void ShipFilter::interp_fill(Vec3D<bool>::Type& cond, Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inVelv, Vec3D<float>::Type& inWid,
	Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt)
{
	auto copySnr(inSnr), copydBZ(indBZ), copydBZv(indBZv),  copyVel(inVel), copyVelv(inVelv), copyWid(inWid), copyWidv(inWidv), copyCc(inCc), copyzdr(inZdr), copyDp(inDp), copykdp(inKdp), copydBt(indBt) ;
	for (int el = 0; el < _elnum; ++el)
	{
		if (el >= _elLimit)
			break;
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if(!cond[el][az][bin])
					continue;
				int32_t elStart = el >= _fill_win_el ? (el - _fill_win_el) : 0;
				int32_t elEnd = (el + _fill_win_el) < _elnum ? (el + _fill_win_el) : (_elnum - 1);
				int32_t azStart = az >= _fill_win_az ? (az - _fill_win_az) : 0;
				int32_t azEnd = (az + _fill_win_az) < _aznum ? (az + _fill_win_az) : (_aznum - 1);
				int32_t binStart = bin >= _fill_win_bin ? (bin - _fill_win_bin) : 0;
				int32_t binEnd = (bin + _fill_win_bin) < _binnum ? (bin + _fill_win_bin) : (_binnum - 1);

				int64_t cnt = 0, validCnt = 0;
				int64_t cntSnr = 0, validCntSnr = 0;
				float validRate = 0.0f, validRateSnr = 0.0f;
				int64_t  tmpdis, tmpdisSnr;
				Vec1D<int32_t>::Type distanceList;
				Vec1D<std::tuple<int32_t, int32_t, int32_t>>::Type idxList;
				Vec1D<int32_t>::Type distanceListsnr;
				Vec1D<std::tuple<int32_t, int32_t, int32_t>>::Type idxListsnr;

				for (int i = 0 ; i <= elEnd - elStart; ++i)
				{
					for (int j = 0; j <= azEnd - azStart; ++j)
					{
						for (int k = 0; k <= binEnd - binStart; ++k)
						{
							cnt += 1;
							cntSnr += 1;
							
							if (!EqualFloat(copyVel[i +elStart][j+azStart][k+binStart], NanValue))
							{
								validCnt++;
								// 这里顺便吧临近点距离计算了
								tmpdis = std::abs(i - el) + std::abs(j - az) + std::abs(k - bin);
								distanceList.emplace_back(tmpdis);
								idxList.emplace_back(std::make_tuple(i + elStart, j+ azStart, k+ binStart));
							}
							if (!EqualFloat(copySnr[i + elStart][j + azStart][k + binStart], NanValue))
							{
								validCntSnr++;
								tmpdisSnr = std::abs(i - el) + std::abs(j - az) + std::abs(k - bin);
								distanceListsnr.emplace_back(tmpdisSnr);
								idxListsnr.emplace_back(std::make_tuple(i + elStart, j + azStart, k + binStart));
							}
						}
					}
				}
				if (cnt > 0)
					validRate = validCnt / (cnt * 1.0);
				if (cntSnr > 0)
					validRateSnr = validCntSnr / (cntSnr * 1.0);
				if ( (_fillType == "Rate" && validRate >= _fill_validRate) || (_fillType == "Sum" && validCnt >= _fill_validNumLimit))
				{
					if (_interpMethod == "MedOrMean")
					{
						if (!_pulseCompressionSuppressFlag)
							inSnr[el][az][bin] = calculateMeanWithRounding(copySnr, elStart, elEnd, azStart, azEnd, binStart, binEnd, _fillResolution.snr);
						inWid[el][az][bin] = calculateMeanWithRounding(copyWid, elStart, elEnd, azStart, azEnd, binStart, binEnd, _fillResolution.w);
						inCc[el][az][bin] = calculateMeanWithRounding(copyCc, elStart, elEnd, azStart, azEnd, binStart, binEnd, _fillResolution.cc);
						inZdr[el][az][bin] = calculateMeanWithRounding(copyzdr, elStart, elEnd, azStart, azEnd, binStart, binEnd, _fillResolution.zdr);
						inVel[el][az][bin] = calculateMedian(copyVel, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inDp[el][az][bin] = calculateMedian(copyDp, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inVelv[el][az][bin] = calculateMedian(copyVelv, elStart, elEnd, azStart, azEnd, binStart, binEnd);

						indBZ[el][az][bin] = calculateMedian(copydBZ, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						indBZv[el][az][bin] = calculateMedian(copydBZv, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inWidv[el][az][bin] = calculateMedian(copyWidv, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inKdp[el][az][bin] = calculateMedian(copykdp, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						indBt[el][az][bin] = calculateMedian(copydBt, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					}
					else if (_interpMethod == "Median")
					{
						if (!_pulseCompressionSuppressFlag)
							inSnr[el][az][bin] = calculateMedian(copySnr, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						indBZ[el][az][bin] = calculateMedian(copydBZ, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						indBZv[el][az][bin] = calculateMedian(copydBZv, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inWid[el][az][bin] = calculateMedian(copyWid, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inWidv[el][az][bin] = calculateMedian(copyWidv, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inVel[el][az][bin] = calculateMedian(copyVel, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inVelv[el][az][bin] = calculateMedian(copyVelv, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inCc[el][az][bin] = calculateMedian(copyCc, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inZdr[el][az][bin] = calculateMedian(copyzdr, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inKdp[el][az][bin] = calculateMedian(copykdp, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inDp[el][az][bin] = calculateMedian(copyDp, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						indBt[el][az][bin] = calculateMedian(copydBt, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					}
					else if (_interpMethod == "Near")
					{
						if(!distanceList.empty())
						{
							Vec1D<int32_t>::Type sortidx = SelfArgSort(distanceList);
							auto [x, y, z] = idxList[sortidx[0]];
							if (!_pulseCompressionSuppressFlag)
								inSnr[el][az][bin] = copySnr[x][y][z];
							indBZ[el][az][bin] = copydBZ[x][y][z];
							indBZv[el][az][bin] = copydBZv[x][y][z];
							inWid[el][az][bin] = copyWid[x][y][z];
							inWidv[el][az][bin] = copyWidv[x][y][z];
							inVel[el][az][bin] = copyVel[x][y][z];
							inVelv[el][az][bin] = copyVelv[x][y][z];
							inCc[el][az][bin] = copyCc[x][y][z];
							inZdr[el][az][bin] = copyzdr[x][y][z];
							inKdp[el][az][bin] = copykdp[x][y][z];
							inDp[el][az][bin] = copyDp[x][y][z];
							indBt[el][az][bin] = copydBt[x][y][z];
						}
						else
						{
							if (!_pulseCompressionSuppressFlag)
								inSnr[el][az][bin] = NanValue;
							indBZ[el][az][bin]  = NanValue;
							indBZv[el][az][bin] = NanValue;
							inWid[el][az][bin]  = NanValue;
							inWidv[el][az][bin] = NanValue;
							inVel[el][az][bin]  = NanValue;
							inVelv[el][az][bin] = NanValue;
							inCc[el][az][bin]   = NanValue;
							inZdr[el][az][bin]  = NanValue;
							inKdp[el][az][bin]  = NanValue;
							inDp[el][az][bin]   = NanValue;
							indBt[el][az][bin]  = NanValue;
						}
					}
				}
				else
				{
					if (!_pulseCompressionSuppressFlag)
						inSnr[el][az][bin] = NanValue;
					indBZ[el][az][bin] = NanValue;
					indBZv[el][az][bin] = NanValue;
					inWid[el][az][bin] = NanValue;
					inWidv[el][az][bin] = NanValue;
					inVel[el][az][bin] = NanValue;
					inVelv[el][az][bin] = NanValue;
					inCc[el][az][bin] = NanValue;
					inZdr[el][az][bin] = NanValue;
					inKdp[el][az][bin] = NanValue;
					inDp[el][az][bin] = NanValue;
					indBt[el][az][bin] = NanValue;
				}

				if (_pulseCompressionSuppressFlag && EqualFloat(copySnr[el][az][bin], NanValue))
				{
					if ((_fillType == "Rate" && validRateSnr >= _fill_validRate) || (_fillType == "Sum" && validCntSnr >= _fill_validNumLimit))
					{
						if (_interpMethod == "MedOrMean")
						{
							inSnr[el][az][bin] = calculateMeanWithRounding(copySnr, elStart, elEnd, azStart, azEnd, binStart, binEnd, _fillResolution.snr);
						}
						else if (_interpMethod == "Median")
						{
							inSnr[el][az][bin] = calculateMedian(copySnr, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						}
						else if (_interpMethod == "Near")
						{
							//if (minDistance != 99999)
							if (!distanceListsnr.empty())
							{
								Vec1D<int32_t>::Type sortidx = SelfArgSort(distanceListsnr);
								auto [x, y, z] = idxListsnr[sortidx[0]];
								inSnr[el][az][bin] = copySnr[x][y][z];
							}
							else
							{
								inSnr[el][az][bin] = NanValue;
							}
						}
					}
					else
						inSnr[el][az][bin] = NanValue;
				}
			}	
		}
	}
}

void ShipFilter::interp_fillnew(Vec3D<bool>::Type& cond, Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inVelv, Vec3D<float>::Type& inWid,
	Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt)
{
	auto copySnr(inSnr), copydBZ(indBZ), copydBZv(indBZv), copyVel(inVel), copyVelv(inVelv), copyWid(inWid), copyWidv(inWidv), copyCc(inCc), copyzdr(inZdr), copyDp(inDp), copykdp(inKdp), copydBt(indBt);
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		if (el >= _elLimit)
			break;
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (!cond[el][az][bin])
					continue;
				int32_t elStart = el >= _fill_win_el ? (el - _fill_win_el) : 0;
				int32_t elEnd = (el + _fill_win_el) < _elnum ? (el + _fill_win_el) : (_elnum - 1);
				int32_t azStart = az >= _fill_win_az ? (az - _fill_win_az) : 0;
				int32_t azEnd = (az + _fill_win_az) < _aznum ? (az + _fill_win_az) : (_aznum - 1);
				int32_t binStart = bin >= _fill_win_bin ? (bin - _fill_win_bin) : 0;
				int32_t binEnd = (bin + _fill_win_bin) < _binnum ? (bin + _fill_win_bin) : (_binnum - 1);

				int64_t cnt = 0, validCnt = 0;
				int64_t cntSnr = 0, validCntSnr = 0;
				float validRate = 0.0f, validRateSnr = 0.0f;
				int64_t   tmpdis, tmpdisSnr;
				Vec1D<int32_t>::Type distanceList;
				Vec1D<std::tuple<int32_t, int32_t, int32_t>>::Type idxList;
				Vec1D<int32_t>::Type distanceListsnr;
				Vec1D<std::tuple<int32_t, int32_t, int32_t>>::Type idxListsnr;

				for (int i = elStart; i <= elEnd; ++i)
				{
					for (int j = azStart; j <= azEnd; ++j)
					{
						for (int k = binStart; k <= binEnd; ++k)
						{
							cnt += 1;
							cntSnr += 1;
							if (!EqualFloat(copyVel[i][j][k], NanValue))
							{
								validCnt++;
								// 这里顺便吧临近点距离计算了
								tmpdis = std::abs(i - el) + std::abs(j - az) + std::abs(k - bin);
								distanceList.emplace_back(tmpdis);
								idxList.emplace_back(std::make_tuple(i, j, k));
							}
							if (!EqualFloat(copySnr[i][j][k], NanValue))
							{
								validCntSnr++;
								tmpdisSnr = std::abs(i - el) + std::abs(j - az) + std::abs(k - bin);
								distanceListsnr.emplace_back(tmpdisSnr);
								idxListsnr.emplace_back(std::make_tuple(i, j, k));
							}
						}
					}
				}
				if (cnt > 0)
					validRate = validCnt / (cnt * 1.0);
				if (cntSnr > 0)
					validRateSnr = validCntSnr / (cntSnr * 1.0);
				if ((_fillType == "Rate" && validRate >= _fill_validRate) || (_fillType == "Sum" && validCnt >= _fill_validNumLimit))
				{
					if (_interpMethod == "MedOrMean")
					{
						if (!_pulseCompressionSuppressFlag)
							inSnr[el][az][bin] = calculateMeanWithRounding(copySnr, elStart, elEnd, azStart, azEnd, binStart, binEnd, _fillResolution.snr);
						inWid[el][az][bin] = calculateMeanWithRounding(copyWid, elStart, elEnd, azStart, azEnd, binStart, binEnd, _fillResolution.w);
						inCc[el][az][bin] = calculateMeanWithRounding(copyCc, elStart, elEnd, azStart, azEnd, binStart, binEnd, _fillResolution.cc);
						inZdr[el][az][bin] = calculateMeanWithRounding(copyzdr, elStart, elEnd, azStart, azEnd, binStart, binEnd, _fillResolution.zdr);
						inVel[el][az][bin] = calculateMedian(copyVel, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inDp[el][az][bin] = calculateMedian(copyDp, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inVelv[el][az][bin] = calculateMedian(copyVelv, elStart, elEnd, azStart, azEnd, binStart, binEnd);

						indBZ[el][az][bin] = calculateMedian(copydBZ, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						indBZv[el][az][bin] = calculateMedian(copydBZv, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inWidv[el][az][bin] = calculateMedian(copyWidv, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inKdp[el][az][bin] = calculateMedian(copykdp, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						indBt[el][az][bin] = calculateMedian(copydBt, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					}
					else if (_interpMethod == "Median")
					{
						if (!_pulseCompressionSuppressFlag)
							inSnr[el][az][bin] = calculateMedian(copySnr, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						indBZ[el][az][bin] = calculateMedian(copydBZ, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						indBZv[el][az][bin] = calculateMedian(copydBZv, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inWid[el][az][bin] = calculateMedian(copyWid, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inWidv[el][az][bin] = calculateMedian(copyWidv, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inVel[el][az][bin] = calculateMedian(copyVel, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inVelv[el][az][bin] = calculateMedian(copyVelv, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inCc[el][az][bin] = calculateMedian(copyCc, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inZdr[el][az][bin] = calculateMedian(copyzdr, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inKdp[el][az][bin] = calculateMedian(copykdp, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						inDp[el][az][bin] = calculateMedian(copyDp, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						indBt[el][az][bin] = calculateMedian(copydBt, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					}
					else if (_interpMethod == "Near")
					{
						if (!distanceList.empty())
						{
							Vec1D<int32_t>::Type sortidx = SelfArgSort(distanceList);
							auto [x, y, z] = idxList[sortidx[0]];
							if (!_pulseCompressionSuppressFlag)
								inSnr[el][az][bin] = copySnr[x][y][z];
							indBZ[el][az][bin] = copydBZ[x][y][z];
							indBZv[el][az][bin] = copydBZv[x][y][z];
							inWid[el][az][bin] = copyWid[x][y][z];
							inWidv[el][az][bin] = copyWidv[x][y][z];
							inVel[el][az][bin] = copyVel[x][y][z];
							inVelv[el][az][bin] = copyVelv[x][y][z];
							inCc[el][az][bin] = copyCc[x][y][z];
							inZdr[el][az][bin] = copyzdr[x][y][z];
							inKdp[el][az][bin] = copykdp[x][y][z];
							inDp[el][az][bin] = copyDp[x][y][z];
							indBt[el][az][bin] = copydBt[x][y][z];
						}
						else
						{
							if (!_pulseCompressionSuppressFlag)
								inSnr[el][az][bin] = NanValue;
							indBZ[el][az][bin] = NanValue;
							indBZv[el][az][bin] = NanValue;
							inWid[el][az][bin] = NanValue;
							inWidv[el][az][bin] = NanValue;
							inVel[el][az][bin] = NanValue;
							inVelv[el][az][bin] = NanValue;
							inCc[el][az][bin] = NanValue;
							inZdr[el][az][bin] = NanValue;
							inKdp[el][az][bin] = NanValue;
							inDp[el][az][bin] = NanValue;
							indBt[el][az][bin] = NanValue;
						}
					}
				}
				else
				{
					if (!_pulseCompressionSuppressFlag)
						inSnr[el][az][bin] = NanValue;
					indBZ[el][az][bin] = NanValue;
					indBZv[el][az][bin] = NanValue;
					inWid[el][az][bin] = NanValue;
					inWidv[el][az][bin] = NanValue;
					inVel[el][az][bin] = NanValue;
					inVelv[el][az][bin] = NanValue;
					inCc[el][az][bin] = NanValue;
					inZdr[el][az][bin] = NanValue;
					inKdp[el][az][bin] = NanValue;
					inDp[el][az][bin] = NanValue;
					indBt[el][az][bin] = NanValue;
				}

				if (_pulseCompressionSuppressFlag && EqualFloat(copySnr[el][az][bin], NanValue))
				{
					if ((_fillType == "Rate" && validRateSnr >= _fill_validRate) || (_fillType == "Sum" && validCntSnr >= _fill_validNumLimit))
					{
						if (_interpMethod == "MedOrMean")
						{
							inSnr[el][az][bin] = calculateMeanWithRounding(copySnr, elStart, elEnd, azStart, azEnd, binStart, binEnd, _fillResolution.snr);
						}
						else if (_interpMethod == "Median")
						{
							inSnr[el][az][bin] = calculateMedian(copySnr, elStart, elEnd, azStart, azEnd, binStart, binEnd);
						}
						else if (_interpMethod == "Near")
						{
							if (!distanceListsnr.empty())
							{
								Vec1D<int32_t>::Type sortidx = SelfArgSort(distanceListsnr);
								auto [x, y, z] = idxListsnr[sortidx[0]];
								inSnr[el][az][bin] = copySnr[x][y][z];
							}
							else
							{
								inSnr[el][az][bin] = NanValue;
							}
						}
					}
					else
						inSnr[el][az][bin] = NanValue;
				}
			}
		}
	}
}


void ShipFilter::interp_median(Vec3D<bool>::Type& cond, Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inVelv, Vec3D<float>::Type& inWid,
	Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt)
{
	auto copySnr(inSnr), copydBZ(indBZ), copydBZv(indBZv), copyVel(inVel), copyVelv(inVelv), copyWid(inWid), copyWidv(inWidv), copyCc(inCc), copyzdr(inZdr), copyDp(inDp), copykdp(inKdp), copydBt(indBt);
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		if (el >= _elLimit)
			break;
		int32_t elStart = el >= _fill_win_el ? (el - _fill_win_el) : 0;
		int32_t elEnd = (el + _fill_win_el) < _elnum ? (el + _fill_win_el) : (_elnum - 1);
		for (int az = 0; az < _aznum; ++az)
		{
			int32_t azStart = az >= _fill_win_az ? (az - _fill_win_az) : 0;
			int32_t azEnd = (az + _fill_win_az) < _aznum ? (az + _fill_win_az) : (_aznum - 1);
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (!cond[el][az][bin])
					continue;
				int32_t binStart = bin >= _fill_win_bin ? (bin - _fill_win_bin) : 0;
				int32_t binEnd = (bin + _fill_win_bin) < _binnum ? (bin + _fill_win_bin) : (_binnum - 1);

				int64_t cnt = (elEnd - elStart + 1) * (azEnd - azStart + 1) * (binEnd - binStart + 1);
				int64_t validCnt = 0;
				int64_t cntSnr = cnt, validCntSnr = 0;
				float validRate = 0.0f, validRateSnr = 0.0f;
				for (int i = elStart; i <= elEnd; ++i)
				{
					for (int j = azStart; j <= azEnd; ++j)
					{
						for (int k = binStart; k <= binEnd; ++k)
						{
							if (!EqualFloat(copyVel[i][j][k], NanValue))
							{
								validCnt++;
							}
							if (!EqualFloat(copySnr[i][j][k], NanValue))
							{
								validCntSnr++;
							}
						}
					}
				}
				if (cnt > 0)
					validRate = validCnt / (cnt * 1.0);
				if (cntSnr > 0)
					validRateSnr = validCntSnr / (cntSnr * 1.0);
				if ((_fillType == "Rate" && validRate >= _fill_validRate) || (_fillType == "Sum" && validCnt >= _fill_validNumLimit))
				{
					if (!_pulseCompressionSuppressFlag)
						inSnr[el][az][bin] = calculateMedian(copySnr, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					indBZ[el][az][bin] = calculateMedian(copydBZ, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					indBZv[el][az][bin] = calculateMedian(copydBZv, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					inWid[el][az][bin] = calculateMedian(copyWid, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					inWidv[el][az][bin] = calculateMedian(copyWidv, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					inVel[el][az][bin] = calculateMedian(copyVel, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					inVelv[el][az][bin] = calculateMedian(copyVelv, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					inCc[el][az][bin] = calculateMedian(copyCc, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					inZdr[el][az][bin] = calculateMedian(copyzdr, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					inKdp[el][az][bin] = calculateMedian(copykdp, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					inDp[el][az][bin] = calculateMedian(copyDp, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					indBt[el][az][bin] = calculateMedian(copydBt, elStart, elEnd, azStart, azEnd, binStart, binEnd);
				}
				else
				{
					if (!_pulseCompressionSuppressFlag)
						inSnr[el][az][bin] = NanValue;
					indBZ[el][az][bin] = NanValue;
					indBZv[el][az][bin] = NanValue;
					inWid[el][az][bin] = NanValue;
					inWidv[el][az][bin] = NanValue;
					inVel[el][az][bin] = NanValue;
					inVelv[el][az][bin] = NanValue;
					inCc[el][az][bin] = NanValue;
					inZdr[el][az][bin] = NanValue;
					inKdp[el][az][bin] = NanValue;
					inDp[el][az][bin] = NanValue;
					indBt[el][az][bin] = NanValue;
				}

				if (_pulseCompressionSuppressFlag && EqualFloat(copySnr[el][az][bin], NanValue))
				{
					if ((_fillType == "Rate" && validRateSnr >= _fill_validRate) || (_fillType == "Sum" && validCntSnr >= _fill_validNumLimit))
					{
						inSnr[el][az][bin] = calculateMedian(copySnr, elStart, elEnd, azStart, azEnd, binStart, binEnd);
					}
					else
						inSnr[el][az][bin] = NanValue;
				}
			}
		}
	}
}


void ShipFilter::interp_near(Vec3D<bool>::Type& cond, Vec3D<float>::Type& inSnr, Vec3D<float>::Type& indBZ, Vec3D<float>::Type& indBZv, Vec3D<float>::Type& inVel, Vec3D<float>::Type& inVelv, Vec3D<float>::Type& inWid,
	Vec3D<float>::Type& inWidv, Vec3D<float>::Type& inCc, Vec3D<float>::Type& inZdr, Vec3D<float>::Type& inDp, Vec3D<float>::Type& inKdp, Vec3D<float>::Type& indBt)
{
	auto copySnr(inSnr), copydBZ(indBZ), copydBZv(indBZv), copyVel(inVel), copyVelv(inVelv), copyWid(inWid), copyWidv(inWidv), copyCc(inCc), copyzdr(inZdr), copyDp(inDp), copykdp(inKdp), copydBt(indBt);
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		if (el >= _elLimit)
			break;
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (!cond[el][az][bin])
					continue;
				int32_t elStart = el >= _fill_win_el ? (el - _fill_win_el) : 0;
				int32_t elEnd = (el + _fill_win_el) < _elnum ? (el + _fill_win_el) : (_elnum - 1);
				int32_t azStart = az >= _fill_win_az ? (az - _fill_win_az) : 0;
				int32_t azEnd = (az + _fill_win_az) < _aznum ? (az + _fill_win_az) : (_aznum - 1);
				int32_t binStart = bin >= _fill_win_bin ? (bin - _fill_win_bin) : 0;
				int32_t binEnd = (bin + _fill_win_bin) < _binnum ? (bin + _fill_win_bin) : (_binnum - 1);

				int64_t cnt = 0, validCnt = 0;
				int64_t cntSnr = 0, validCntSnr = 0;
				float validRate = 0.0f, validRateSnr = 0.0f;
				int64_t   tmpdis, tmpdisSnr;
				Vec1D<int32_t>::Type distanceList;
				Vec1D<std::tuple<int32_t, int32_t, int32_t>>::Type idxList;
				Vec1D<int32_t>::Type distanceListsnr;
				Vec1D<std::tuple<int32_t, int32_t, int32_t>>::Type idxListsnr;

				for (int i = elStart; i <= elEnd; ++i)
				{
					for (int j = azStart; j <= azEnd; ++j)
					{
						for (int k = binStart; k <= binEnd; ++k)
						{
							cnt += 1;
							cntSnr += 1;
							if (!EqualFloat(copyVel[i][j][k], NanValue))
							{
								validCnt++;
								tmpdis = std::abs(i - el) + std::abs(j - az) + std::abs(k - bin);
								distanceList.emplace_back(tmpdis);
								idxList.emplace_back(std::make_tuple(i, j, k));
							}
							if (!EqualFloat(copySnr[i][j][k], NanValue))
							{
								validCntSnr++;
								tmpdisSnr = std::abs(i - el) + std::abs(j - az) + std::abs(k - bin);
								distanceListsnr.emplace_back(tmpdisSnr);
								idxListsnr.emplace_back(std::make_tuple(i, j, k));
							}
						}
					}
				}
				if (cnt > 0)
					validRate = validCnt / (cnt * 1.0);
				if (cntSnr > 0)
					validRateSnr = validCntSnr / (cntSnr * 1.0);
				if ((_fillType == "Rate" && validRate >= _fill_validRate) || (_fillType == "Sum" && validCnt >= _fill_validNumLimit))
				{
					if (!distanceList.empty())
					{
						Vec1D<int32_t>::Type sortidx = SelfArgSort(distanceList);
						auto [x, y, z] = idxList[sortidx[0]];
						if (!_pulseCompressionSuppressFlag)
							inSnr[el][az][bin] = copySnr[x][y][z];
						indBZ[el][az][bin] = copydBZ[x][y][z];
						indBZv[el][az][bin] = copydBZv[x][y][z];
						inWid[el][az][bin] = copyWid[x][y][z];
						inWidv[el][az][bin] = copyWidv[x][y][z];
						inVel[el][az][bin] = copyVel[x][y][z];
						inVelv[el][az][bin] = copyVelv[x][y][z];
						inCc[el][az][bin] = copyCc[x][y][z];
						inZdr[el][az][bin] = copyzdr[x][y][z];
						inKdp[el][az][bin] = copykdp[x][y][z];
						inDp[el][az][bin] = copyDp[x][y][z];
						indBt[el][az][bin] = copydBt[x][y][z];
					}
					else
					{
						if (!_pulseCompressionSuppressFlag)
							inSnr[el][az][bin] = NanValue;
						indBZ[el][az][bin] = NanValue;
						indBZv[el][az][bin] = NanValue;
						inWid[el][az][bin] = NanValue;
						inWidv[el][az][bin] = NanValue;
						inVel[el][az][bin] = NanValue;
						inVelv[el][az][bin] = NanValue;
						inCc[el][az][bin] = NanValue;
						inZdr[el][az][bin] = NanValue;
						inKdp[el][az][bin] = NanValue;
						inDp[el][az][bin] = NanValue;
						indBt[el][az][bin] = NanValue;
					}
				}
				else
				{
					if (!_pulseCompressionSuppressFlag)
						inSnr[el][az][bin] = NanValue;
					indBZ[el][az][bin] = NanValue;
					indBZv[el][az][bin] = NanValue;
					inWid[el][az][bin] = NanValue;
					inWidv[el][az][bin] = NanValue;
					inVel[el][az][bin] = NanValue;
					inVelv[el][az][bin] = NanValue;
					inCc[el][az][bin] = NanValue;
					inZdr[el][az][bin] = NanValue;
					inKdp[el][az][bin] = NanValue;
					inDp[el][az][bin] = NanValue;
					indBt[el][az][bin] = NanValue;
				}

				if (_pulseCompressionSuppressFlag && EqualFloat(copySnr[el][az][bin], NanValue))
				{
					if ((_fillType == "Rate" && validRateSnr >= _fill_validRate) || (_fillType == "Sum" && validCntSnr >= _fill_validNumLimit))
					{
						if (!distanceListsnr.empty())
						{
							Vec1D<int32_t>::Type sortidx = SelfArgSort(distanceListsnr);
							auto [x, y, z] = idxListsnr[sortidx[0]];
							inSnr[el][az][bin] = copySnr[x][y][z];
						}
						else
						{
							inSnr[el][az][bin] = NanValue;
						}
					}
					else
						inSnr[el][az][bin] = NanValue;
				}
			}
		}
	}
}


//-----------------------------------------------------private func------------------------------------------------------------------------------------
void ShipFilter::initializeJson(json paramJson)
{
	_elLimitAngle = paramJson["Angle"];
	_waveShapeOffset = paramJson["waveShape1"];
	_waveShapeSupOffset = paramJson["waveShape2"];
	_bShipBodyFilterFlag = paramJson["ShipBodyFilter"];
	_coreSnrDiffMedianth = paramJson["core_snr_diff_median_th"];
	_snrDiffMedianth = paramJson["snr_diff_median_th"];
	_texttureDatath = paramJson["texture_data_th"];
	_vgzDatath = paramJson["vgz_data_th"];
	_bodySqiDatath = paramJson["body_sqi_data_th"];
	_velvDiffMedianth = paramJson["velv_diff_velv_median_th"];
	_shipPulseCompressionFilterFlag = paramJson["ShipPulseCompressionFilter"];
	_shipPulseCompressionFilterCondFlag = paramJson["ShipPulseCompressionFilterCond"];
	_velvDiffShipBodyVelvDatath = paramJson["velv_diff_ShipBody_velv_data_th"];
	_pcSqith = paramJson["PC_sqi_data_th"];
	_pcLinalgth = paramJson["PC_linalg_data_th"];
	_pcTextureth = paramJson["PC_texture_data_th"];

	_shipPulseCompressionEdgeZoneCondFlag = paramJson["ShipPulseCompressionEdgeZoneCond"];

	_pcEdgeDpstdth = paramJson["PCEdge_dp_std_data_th"];
	_pcEdgeVelstdth = paramJson["PCEdge_vel_std_data_th"];
	_pcEdgeVelvstdth = paramJson["PCEdge_velv_std_data_th"];
	_pcEdgeSqith = paramJson["PCEdge_sqi_data_th"];
	_pcEdgeLinalgth = paramJson["PCEdge_linalg_data_th"];
	_pulseCompressionSuppressFlag = paramJson["PulseCompressionSuppress"];
	_spikeRFIFilterCondFlag = paramJson["spikeRFIFilter"];
	_spike_az_win = paramJson["spike_az_win"];
	_spike_valid_point_rate_th = paramJson["spike_valid_point_rate_th"];
	_isFlakyFilterFlag = paramJson["isFlakyFilter"];
	_flakyRate = paramJson["flakyRate_th"];
	_isLsdFilterFlag = paramJson["lsdFilter"];
	_isFillFlag = paramJson["isFill"];
	_fill_win_el = paramJson["fill_el_step"];
	_fill_win_az = paramJson["fill_az_step"];
	_fill_win_bin = paramJson["fill_range_step"];
	_fill_validRate = paramJson["validRateLimit"];
	_fill_validNumLimit = paramJson["validSumLimit"];
	_fillType = paramJson["fill_th_type"];

	_interpMethod = paramJson["interpMethod"];
	_isWgileGrob = paramJson["isWhileGrob"];
}

void ShipFilter::initWaveShapeData(const Vec1D<float>::Type& inData)
{
	if (inData.empty())
		return;
	for (const float& v : inData)
	{
		if (v < -30.0f)
		{
			_waveShape.emplace_back(v + _waveShapeOffset );
			_waveShapeSup.emplace_back(v + _waveShapeSupOffset);
		}
		else
		{
			_waveShape.emplace_back(v);
			_waveShapeSup.emplace_back(v);
		}
	}
}

int32_t ShipFilter::calcLimitElNum(float angle)
{
	if (_elList.empty())
		return -1;
	int index = -1;
	for (int i = 0; i < _elList.size(); ++i)
	{
		if (_elList[i] >= angle)
		{
			index = i;
			break;
		}
	}
	if (-1 == index)
	{
		index = _elList.size() - 1;
	}
	return index;
}

void ShipFilter::initTempData()
{
	if (_elLimit <= 0)
		return; // 初始化失败

	initVec3(_sqi_data, _elLimit, _aznum, _binnum);
	initVec3(_vgz_data, _elLimit, _aznum, _binnum);
	initVec3(_texture_data, _elLimit, _aznum, _binnum);
	initVec3(_snr_median_data, _elLimit, _aznum, _binnum);
	//initVec3(_snr_medianEx_data, _elLimit, _aznum, _binnum);
	initVec3(_snr_diff_median_data, _elLimit, _aznum, _binnum);
	//initVec3(_snr_diff_medianEx_data, _elLimit, _aznum, _binnum);
	initVec3(_velv_median_data, _elLimit, _aznum, _binnum);
	initVec3(_linalg_data, _elLimit, _aznum, _binnum);
	initVec3(_vel_std_data, _elLimit, _aznum, _binnum);
	initVec3(_velv_std_data, _elLimit, _aznum, _binnum);
	initVec3(_dp_std_data, _elLimit, _aznum, _binnum);
	initVec3(_velv_diff_ShipBody_velv_data, _elLimit, _aznum, _binnum);
	initVec3(_validRecalcRate_data, _elLimit, _aznum, _binnum);
	initVec3(_flakyRate_data, _elLimit, _aznum, _binnum);

	this->_shipBodyZone = Vec3D<bool>::Type(_elLimit, Vec2D<bool>::Type(_aznum, Vec1D<bool>::Type(_binnum, false)));
	this->_shipPulseCompressioZone = Vec3D<bool>::Type(_elLimit, Vec2D<bool>::Type(_aznum, Vec1D<bool>::Type(_binnum, false)));
}

//float ShipFilter::get_median(const Vec3D<float>::Type& inData, int32_t azwin, int32_t binwin, int32_t elIdx, int32_t azIdx, int32_t binIdx, bool bZero)
//{
//	if (azwin + binwin <= 0)
//		return 0.0f;
//	int32_t azStart = azIdx >= azwin ? (azIdx - azwin) : 0;
//	int32_t azEnd = (azIdx + azwin) < _aznum ? (azIdx + azwin) : (_aznum - 1);
//
//	int32_t binStart = binIdx >= binwin ? (binIdx - binwin) : 0;
//	int32_t binEnd = (binIdx + binwin) < _binnum ? (binIdx + binwin) : (_binnum - 1);
//
//	Vec1D<float>::Type tempVec;
//	auto& elData = inData[elIdx];
//	for (int i = azStart; i <= azEnd; ++i)
//	{
//		for (int j = binStart; j <= binEnd; ++j)
//		{
//			if (elData[i][j] != NanValue)
//				tempVec.emplace_back(elData[i][j]);
//			else if(bZero)
//				tempVec.emplace_back(0);
//		}
//	}
//	float result = calcMedian(tempVec);
//	return result;
//}


float ShipFilter::get_median(const Vec3D<float>::Type& inData, int32_t azwin, int32_t binwin, int32_t elIdx, int32_t azIdx, int32_t binIdx, bool bZero)
{
	if (azwin + binwin <= 0)
		return 0.0f;
	int32_t azStart = azIdx >= azwin ? (azIdx - azwin) : 0;
	int32_t azEnd = (azIdx + azwin) < _aznum ? (azIdx + azwin) : (_aznum - 1);

	int32_t binStart = binIdx >= binwin ? (binIdx - binwin) : 0;
	int32_t binEnd = (binIdx + binwin + 1) < _binnum ? (binIdx + binwin + 1) : (_binnum );

	Vec1D<float>::Type tempVec;
	auto& elData = inData[elIdx];

	for (int i = azStart; i <= azEnd; ++i)
	{
		vector<float> tempVec_temp;
		tempVec_temp.insert(tempVec_temp.end(), elData[i].begin() + binStart, elData[i].begin() + binEnd);

		if (bZero == true)
		{
			std::replace(tempVec_temp.begin(), tempVec_temp.end(), NanValue, float(0.0));
		}
		else if (bZero == false)
		{
			auto new_end = std::remove(tempVec_temp.begin(), tempVec_temp.end() , NanValue);
			tempVec_temp.erase(new_end, tempVec_temp.end());
		}
		tempVec.insert(tempVec.end(), tempVec_temp.begin(), tempVec_temp.end());
	}
	float result = calcMedian(tempVec);
	return result;
}


float ShipFilter::get_sqi(const Vec3D<float>::Type& inData, float inWid, float halfVmax, int32_t elIdx, int32_t azIdx, int32_t binIdx)
{
	if (EqualFloat(inWid, NanValue))
		return NanValue;
	float invalue = inData[elIdx][azIdx][binIdx];
	float tempValue = PI * inWid / halfVmax;
	float squarevalue = tempValue * tempValue;
	tempValue = std::exp(-squarevalue / 2);
	return (invalue / (invalue + 1)) * tempValue;
}

float ShipFilter::get_std_data(const Vec3D<float>::Type& inData, int32_t azwin, int32_t binwin, int32_t elIdx, int32_t azIdx, int32_t binIdx, bool negatives, float extra)
{
	if (azwin + binwin <= 0)
		return 0.0f;
	int32_t azStart = azIdx >= azwin ? (azIdx - azwin) : 0;
	int32_t azEnd = (azIdx + azwin) < _aznum ? (azIdx + azwin) : (_aznum - 1);

	int32_t binStart = binIdx >= binwin ? (binIdx - binwin) : 0;
	int32_t binEnd = (binIdx + binwin) < _binnum ? (binIdx + binwin) : (_binnum - 1);

	float sum = 0.0f, sumEx = 0.0f, resultStd = 0.0f;
	int count = 0;
	auto& elData = inData[elIdx];
	for (int i = azStart; i <= azEnd; ++i)
	{
		for (int j = binStart; j <= binEnd; ++j)
		{
			float tempValue = elData[i][j];
			if (EqualFloat(tempValue, NanValue))
				continue;
			if (negatives && tempValue < 0)
			{
				float tempValueEx = tempValue + extra;
				if (!EqualFloat(tempValueEx, NanValue))
				{
					count++;
					sum += tempValueEx;
					sumEx += tempValueEx * tempValueEx;
					continue;
				}
			}
			count++;
			sum += tempValue;
			sumEx += tempValue * tempValue;
		}
	}
	if (0 != count)
	{
		float delta = sumEx / count - std::powf(sum / count, 2);
		resultStd = std::sqrtf(std::max(delta, 0.0f));
	}
	return resultStd;
}

float ShipFilter::get_vgz_data(const Vec3D<float>::Type& inData, const int32_t elStep, int32_t elIdx, int32_t azIdx, int32_t binIdx)
{
	float Vgz = 0.0f;
	int elEndIdx = std::min(elIdx + elStep, _elnum - 1);
	float endValue = inData[elEndIdx][azIdx][binIdx];
	float startValue = inData[elIdx][azIdx][binIdx];
	if (EqualFloat(startValue, NanValue))
		return NanValue;
	if (elEndIdx != elIdx)
	{
		if (EqualFloat(endValue, NanValue))
		{
			Vgz = (0 - startValue) / ((elEndIdx - elIdx) * 1.5);
		}
		else
			Vgz = (endValue - startValue) / ((elEndIdx - elIdx) * 72 / (48*1.0));
	}
	else
		Vgz = NanValue;
	return Vgz;
}

float ShipFilter::get_linalg_data(const Vec3D<float>::Type& inData, int32_t azwin, int32_t binwin, int32_t elIdx, int32_t azIdx, int32_t binIdx)
{
	if (azwin + binwin <= 0)
		return NanValue;
	auto& elData = inData[elIdx];
	if (EqualFloat(elData[azIdx][binIdx], NanValue))
		return NanValue;
	int32_t azStart = azIdx >= azwin ? (azIdx - azwin) : 0;
	int32_t azEnd = (azIdx + azwin) < _aznum ? (azIdx + azwin) : (_aznum - 1);
	int32_t binStart = binIdx >= binwin ? (binIdx - binwin) : 0;
	int32_t binEnd = (binIdx + binwin) < _binnum ? (binIdx + binwin) : (_binnum - 1);

	Vec1D<float>::Type tempVec;
	float maxvalue = -999999, tmp;
	for (int i = azStart; i <= azEnd; ++i)
	{
		for (int j = binStart; j <= binEnd; ++j)
		{
			tmp = elData[i][j];
			if (EqualFloat(tmp, NanValue))
			{
				tmp = 0;
			}
			tempVec.emplace_back(tmp);
			if (tmp > maxvalue)
				maxvalue = tmp;
		}
	}

	int32_t mid_idx = waveShape_raw.size() / 2 - 1;
	int32_t binStartCut = mid_idx - (binIdx - binStart) + 1;
	int32_t binEndCut = mid_idx + (binEnd - binIdx) + 1;
	Vec1D<float>::Type waveShapCut;
	if (binEnd >= _binnum-1)
	{
		waveShapCut.assign(_waveShape.begin() + binStartCut + 1, _waveShape.begin() + binEndCut + 1);
	}
	else
	{
		waveShapCut.assign(_waveShape.begin() + binStartCut, _waveShape.begin() + binEndCut + 1);
	}

	//std::transform(tempVec.begin(), tempVec.end(), tempVec.begin(), [&](float value) { return value - maxvalue;  });
	float retvalue = 0.0f;
	for (int i = 0; i < tempVec.size() && i < waveShapCut.size(); ++i)
	{
		float deltaV = tempVec[i] - maxvalue - waveShapCut[i];
		retvalue += (deltaV * deltaV);
	}
	retvalue = std::sqrtf(retvalue);
	return retvalue;
}

void ShipFilter::WriteDataTestZone(Vec3D<bool>::Type& src, Vec3D<float>::Type& dst)
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (el >= _elLimit)
					dst[el][az][bin] = NanValue;
				else
				{
					//dst[el][az][bin] = src[el][az][bin] ? dst[el][az][bin] : NanValue;
					dst[el][az][bin] = src[el][az][bin] ? NanValue : dst[el][az][bin];
				}

			}
		}
	}
}

void ShipFilter::WriteDataTestZone(Vec3D<bool>::Type& cond1, Vec3D<bool>::Type& cond2, Vec3D<float>::Type& dst)
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (el >= _elLimit)
					dst[el][az][bin] = NanValue;
				else
				{
					dst[el][az][bin] = (cond1[el][az][bin] || cond2[el][az][bin]) ? dst[el][az][bin] : NanValue;
					//dst[el][az][bin] = (cond1[el][az][bin] || cond2[el][az][bin]) ? NanValue : dst[el][az][bin];
				}

			}
		}
	}
}



void ShipFilter::WriteDataTest(Vec3D<float>::Type& src, Vec3D<float>::Type& dst, bool bnegative)
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (el >= _elLimit)
					dst[el][az][bin] = NanValue;
				else
				{
					if (!bnegative)
						dst[el][az][bin] = src[el][az][bin];
					else
					{
						dst[el][az][bin] = src[el][az][bin] > 0 ? NanValue : src[el][az][bin];
					}
				}

			}
		}
	}
}
