#include "RadarZdrQcNew.h"

RadarZdrQcNew::RadarZdrQcNew()
{
	_outlier_bin_th = 3;
	_outlier_az_th = 2;
	_gaussian_az_win = 2;
	_gaussian_bin_win = 9;
	_gaussian_sigma_az = 1.0f;
	_gaussian_sigma_bin = 0.5;
}

Vec3D<float>::Type RadarZdrQcNew::Impl_RadarZdrQcNew_ZdrQc(const Vec3D<float>::Type& inZdr, const Vec3D<float>::Type& indBZ, int32_t iel, int32_t iaz, int32_t irange, json& param)
{
	initializeParam(iel, iaz, irange, param);
	generate_gaussian_kernel(_gaussian_bin_win, _gaussian_az_win, _gaussian_sigma_az, _gaussian_sigma_bin);

	Vec3D<float>::Type zdrbin = outlierFilter_bin(inZdr);

	Vec3D<float>::Type zdrAz = outlierFilter_az(zdrbin);

	Vec3D<float>::Type zdrEdge = outlierFilter_edge(zdrAz, indBZ);

	Vec3D<float>::Type outZdr = gaussian_zdr_filter(zdrEdge, inZdr);

	return outZdr;
}

Vec3D<float>::Type RadarZdrQcNew::Impl_RadarZdrQc_quickQCFilter(const Vec3D<float>::Type& inZdr, json& param)
{
	if (!param.empty())
	{
		_quickQC_thr1 = param.value("remove_thr1", 2);
		_quickQC_thr2 = param.value("remove_thr2", 3);
	}
	Vec3D<float>::Type outZdr = Impl_BinRestrainShake(inZdr);

	return outZdr;
}


void RadarZdrQcNew::initializeParam(int32_t iel, int32_t iaz, int32_t irange, json& param)
{
	_elnum = iel;
	_aznum = iaz;
	_binnum = irange;
	if (param.contains("gaussian_kenerl"))
		_gaussiankenerlFlag = param["gaussian_kenerl"];
	if (param.contains("range_th"))
		_outlier_bin_th = param["range_th"];
	if (param.contains("az_th"))
		_outlier_az_th = param["az_th"];
	json tmpjson = param["gaussian_param"];
	if (tmpjson.contains("az_win"))
		_gaussian_az_win = tmpjson["az_win"];
	if (tmpjson.contains("bin_win"))
		_gaussian_bin_win = tmpjson["bin_win"];
	if (tmpjson.contains("sigma_x"))
		_gaussian_sigma_az = tmpjson["sigma_x"];
	if (tmpjson.contains("sigma_x"))
		_gaussian_sigma_bin = tmpjson["sigma_y"];
}

Vec3D<float>::Type RadarZdrQcNew::outlierFilter_bin(const Vec3D<float>::Type& inZdr)
{
	auto outZdr(inZdr);
#pragma omp parallel for
	for (int32_t el = 0; el < _elnum; ++el)
	{
		for (int32_t az = 0; az < _aznum; ++az)
		{
			for (int32_t bin = 1; bin < _binnum - 1; ++bin)
			{
				float curValue = inZdr[el][az][bin];
				float preValue = inZdr[el][az][bin - 1];
				float nextValue = inZdr[el][az][bin + 1];
				if (!EqualFloat(curValue, NanValue) && !EqualFloat(preValue, NanValue) && !EqualFloat(nextValue, NanValue) &&
					std::abs(curValue - preValue) > _outlier_bin_th)
				{
					outZdr[el][az][bin] = (preValue + nextValue) / 2.0f;
				}
			}
		}
	}
	return outZdr;
}
Vec3D<float>::Type RadarZdrQcNew::Impl_BinRestrainShake(const Vec3D<float>::Type& inZdr)
{
	/*只是用cc -- 不进行删除数值，平滑*/
	_elnum = inZdr.size();
	_aznum = inZdr[0].size();
	_binnum = inZdr[0][0].size();


	Vec3D<float>::Type out_zdr(inZdr);
	//先采用滤除比较宽松的滤除方式
//#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (el == 1 && az == 190 && bin == 402)
				{
					int a = 1;
				}
				if (inZdr[el][az][bin] != NanValue)
				{

					int mini = std::max(0, bin - 3);
					int maxi = std::min(_binnum - 1, bin + 3);
					if ((maxi - mini) > 4)
					{
						int count_left = 0;
						int count_right = 0;
						float tmp_sum_zdr_left = 0.0;
						float tmp_sum_zdr_right = 0.0;


						for (int i = mini; i < bin; i++)
						{
							if (inZdr[el][az][i] != NanValue)
							{
								tmp_sum_zdr_left += inZdr[el][az][i];
								count_left++;
							}
						}
						for (int i = bin + 1; i < maxi; i++)
						{
							if (inZdr[el][az][i] != NanValue)
							{
								tmp_sum_zdr_right += inZdr[el][az][i];
								count_right++;
							}
						}

						if (count_left != 0 && count_right != 0)
						{
							if (abs(inZdr[el][az][bin] - tmp_sum_zdr_left / count_left) > _quickQC_thr1 && abs(inZdr[el][az][bin] - tmp_sum_zdr_right / count_right) > _quickQC_thr1)
							{
								out_zdr[el][az][bin] = (tmp_sum_zdr_left + tmp_sum_zdr_right) / (count_left + count_right);
							}
						}
						else if (count_left == 0 && count_left != 0)
						{
							if (abs(inZdr[el][az][bin] - tmp_sum_zdr_left / count_left) > _quickQC_thr2)
							{
								out_zdr[el][az][bin] = tmp_sum_zdr_left / count_left;
							}
						}
						else if (count_left != 0 && count_left == 0)
						{
							if (abs(inZdr[el][az][bin] - tmp_sum_zdr_right / count_right) > _quickQC_thr2)
							{
								out_zdr[el][az][bin] = tmp_sum_zdr_right / count_right;
							}
						}

					}
				}
			}
		}
	}
	//Vec3D<float>::Type bbox_zdr(out_zdr);
	////再采用滤除比较宽松的滤除方式

	//for (int el = 0; el < _elnum; ++el)
	//{
	//	for (int az = 0; az < _aznum; ++az)
	//	{
	//		for (int bin = 0; bin < _binnum; ++bin)
	//		{
	//			if (el == 1 && az == 202 && bin == 613)
	//			{
	//				int a = 1;
	//			}
	//			if (bbox_zdr[el][az][bin] != NanValue)
	//			{
	//				int mini = std::max(0, bin - 1);
	//				int maxi = std::min(_binnum - 1, bin + 1);
	//				if (bbox_zdr[el][az][mini] != 0 && bbox_zdr[el][az][mini] != NanValue && bbox_zdr[el][az][maxi] != 0&& bbox_zdr[el][az][maxi] != NanValue)
	//				{
	//					if (abs(bbox_zdr[el][az][bin] - bbox_zdr[el][az][mini]) > 3 && abs(bbox_zdr[el][az][bin] - bbox_zdr[el][az][maxi] ) > 3)
	//					{
	//						out_zdr[el][az][bin] = (bbox_zdr[el][az][mini] + bbox_zdr[el][az][maxi]) / 2;
	//					}
	//				}
	//				
	//			}
	//		}
	//	}
	//}
	return out_zdr;
}






Vec3D<float>::Type RadarZdrQcNew::outlierFilter_az(const Vec3D<float>::Type& inZdr)
{
	auto outZdr(inZdr);
#pragma omp parallel for
	for (int32_t el = 0; el < _elnum; ++el)
	{
		for (int32_t az = 0; az < _aznum; ++az)
		{
			int32_t preAz = (az - 1 + _aznum) % _aznum;
			int32_t nextAz = (az + 1) % _aznum;
			for (int32_t bin = 1; bin < _binnum; ++bin)
			{
				float curValue = inZdr[el][az][bin];
				float preValue = inZdr[el][preAz][bin];
				float nextValue = inZdr[el][nextAz][bin];
				float diff1, diff2;
				if (!EqualFloat(curValue, NanValue) && !EqualFloat(preValue, NanValue) && !EqualFloat(nextValue, NanValue))
				{
					diff1 = std::abs(curValue - preValue);
					diff2 = std::abs(curValue - nextValue);
					if (diff1 > _outlier_az_th && diff2 > _outlier_az_th)
						outZdr[el][az][bin] = (preValue + nextValue) / 2.0f;
				}
			}
		}
	}
	return outZdr;
}

bool RadarZdrQcNew::isEdgePoint(float preV, float afterV)
{
	if (!EqualFloat(preV, NanValue) && !EqualFloat(afterV, NanValue))
		return false;
	return true;
}

Vec3D<float>::Type RadarZdrQcNew::outlierFilter_edge(const Vec3D<float>::Type& inZdr, const Vec3D<float>::Type& indBZ)
{
	auto outZdr(inZdr);
	//#pragma omp parallel for
	for (int32_t el = 0; el < _elnum; ++el)
	{
		for (int32_t az = 0; az < _aznum; ++az)
		{
			int32_t preAz = (az - 1 + _aznum) % _aznum;
			int32_t nextAz = (az + 1) % _aznum;
			for (int32_t bin = 1; bin < _binnum; ++bin)
			{
				float curValue = inZdr[el][az][bin];
				float preValue = inZdr[el][preAz][bin];
				float nextValue = inZdr[el][nextAz][bin];
				float tmpValue;
				if (!EqualFloat(curValue, NanValue) && isEdgePoint(preValue, nextValue))
				{
					float dbzvalue = int64_t(indBZ[el][az][bin] / 10) + 1;
					if (curValue > dbzvalue)
					{
						outZdr[el][az][bin] = NanValue;
						for (int32_t idx = 0; idx < _elnum; ++idx)
						{
							tmpValue = inZdr[idx][az][bin];
							float tmpdbzv = int64_t(indBZ[idx][az][bin] / 10) + 1;
							if (!EqualFloat(tmpValue, NanValue) && tmpValue > tmpdbzv)
								outZdr[idx][az][bin] = NanValue;
						}
					}
				}
			}
		}
	}
	return outZdr;
}

std::pair<Vec2D<double>::Type, Vec2D<double>::Type> RadarZdrQcNew::meshgrid(float startx, int32_t numx, float stepx, float starty, int32_t numy, float stepy)
{
	Vec2D<double>::Type generatex(numy, Vec1D<double>::Type(numx, 0));
	Vec2D<double>::Type generatey(numy, Vec1D<double>::Type(numx, 0));
#pragma omp parallel for
	for (int32_t i = 0; i < numy; i++)
	{
		for (int32_t j = 0; j < numx; j++)
		{
			generatex[i][j] = startx + j * stepx;
			generatey[i][j] = starty + i * stepy;
		}
	}
	return std::pair(generatex, generatey);
}

void RadarZdrQcNew::generate_gaussian_kernel(int32_t wid_bin, int32_t wid_az, float sigma_x, float sigma_y)
{
	if (_gaussiankenerlFlag <= 0)
	{
		_gaussian_kenerl = gaussian_kenerl;
	}
	else
	{
		int32_t x_num = wid_bin * 2 + 1;
		int32_t y_num = wid_az * 2 + 1;
		auto [x_x, y_y] = meshgrid(-wid_bin, x_num, 1, -wid_az, y_num, 1);

		_gaussian_kenerl = std::vector<std::vector<double>>(y_num, std::vector<double>(x_num));
#pragma omp parallel for
		for (int32_t i = 0; i < y_num; i++)
		{
			for (int32_t j = 0; j < x_num; j++)
			{
				double x_squared = x_x[i][j] * x_x[i][j];
				double y_squared = y_y[i][j] * y_y[i][j];
				double exponent = -(x_squared / (2 * sigma_x * sigma_x) + y_squared / (2 * sigma_y * sigma_y));
				_gaussian_kenerl[i][j] = std::exp(exponent);
			}
		}
	}
}

int32_t RadarZdrQcNew::generateWinData(const Vec3D<float>::Type& inZdr, int32_t el, int32_t azBe, int32_t azEnd, int32_t binBe, int32_t binEnd, Vec2D<float>::Type& ret)
{
	int32_t valid_count = 0;
	int tmpIdx = 0;
	ret.reserve(azEnd - azBe);
	for (int32_t azIdx = azBe; azIdx < azEnd; ++azIdx)
	{
		tmpIdx = (azIdx + _aznum) % _aznum;
		Vec1D<float>::Type tmpVec(binEnd - binBe);
		for (int32_t binIdx = binBe, i = 0; binIdx < binEnd; ++binIdx)
		{
			if (!EqualFloat(inZdr[el][tmpIdx][binIdx], NanValue))
				++valid_count;
			tmpVec[i++] = inZdr[el][tmpIdx][binIdx];
		}
		ret.emplace_back(std::move(tmpVec));
	}
	return valid_count;
}

float calcValue(const Vec2D<double>::Type& weightVec_2, Vec2D<float>::Type& dataVec_2, int32_t idx)
{
	if (weightVec_2.empty() || dataVec_2.empty())
		return NanValue;
	int32_t wSize = weightVec_2.size();
	int32_t dSize = dataVec_2.size();
	double sum_total = 0.0f;
	double sum_weight = 0.0f;
	int iSize = std::min(wSize, dSize);

#pragma omp parallel for reduction(+:sum_total, sum_weight)
	for (int32_t i = 0; i < iSize; ++i)
	{
		auto tmpweight = weightVec_2[i];
		auto tmpdata = dataVec_2[i];
		int32_t wlen = tmpweight.size();
		int32_t dlen = tmpdata.size();
		for (int32_t ii = idx, jj = idx; ii < wlen && jj < dlen; ++ii, ++jj)
		{
			if (tmpdata[jj] != NanValue)
			{
				sum_total += (tmpdata[jj] * tmpweight[ii]);
				sum_weight += tmpweight[ii];
			}
		}
	}
	if (sum_weight > 0)
		return sum_total / sum_weight;
	return NanValue;
}

Vec3D<float>::Type RadarZdrQcNew::gaussian_zdr_filter(const Vec3D<float>::Type& inZdrEdge, const Vec3D<float>::Type& inZdr)
{
	auto outZdr(inZdrEdge);
	int32_t numCnt = 2 * _gaussian_bin_win + 1;
#pragma omp parallel for
	for (int32_t el = 0; el < _elnum; ++el)
	{
		for (int32_t az = 0; az < _aznum; ++az)
		{
			int32_t pre_az = az - _gaussian_az_win;
			int32_t aft_az = az + _gaussian_az_win + 1;
			float sum_total = 0.0f, sum_weight = 0.0f;
			for (int32_t bin = 0; bin < _binnum; ++bin)
			{
				float srcValue = inZdr[el][az][bin];
				if (EqualFloat(srcValue, NanValue))
				{
					continue;
				}
				int32_t pre_bin = std::max(0, bin - _gaussian_bin_win);
				int32_t aft_bin = std::min(bin + _gaussian_bin_win + 1, _binnum);
				int32_t valid_count = 0;
				int32_t tmpIdx = 0;
				Vec2D<float>::Type winData;
				valid_count = generateWinData(inZdrEdge, el, pre_az, aft_az, pre_bin, aft_bin, winData);
				if (valid_count > 0)
				{
					if (aft_bin - pre_bin != numCnt)
					{
						tmpIdx = pre_bin - (bin - _gaussian_bin_win);
					}
					outZdr[el][az][bin] = calcValue(_gaussian_kenerl, winData, tmpIdx);
				}
			}
		}
	}
	return outZdr;
}