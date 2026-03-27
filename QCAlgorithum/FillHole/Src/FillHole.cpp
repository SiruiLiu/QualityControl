//-----------------------------------------------------------------------------------------------------------------------------------------
#include "FillHole.h"

vector<vector<vector<float>>> FillHole::vel_Even(const vector<vector<vector<float>>>& inVel)
{
	vector<vector<vector<float>>> outVel = inVel;
	int iEl(RadarData::get_iEl()), iAz(RadarData::get_iAz());
	vector<int> el_rangeList = RadarData::get_el_rangeList();
	int box_r = 3, box_az = 1;
#pragma omp parallel for 
	for (int zi = 0; zi < iEl; zi++)
	{
		for (int yi = 0; yi < iAz; yi++)
		{
			for (int xi = 0; xi < el_rangeList[zi]; xi++)
			{
				if (Equal_Float(inVel[zi][yi][xi], NanValue))
					continue;
				int count = 0;
				float vel_value = 0;
				for (int deltaX = -box_r; deltaX <= box_r; deltaX++)
				{
					int	dxi = xi + deltaX;
					if (dxi < 0 || dxi >= el_rangeList[zi])
					{
						continue;
					}
					for (int deltaY = -box_az; deltaY <= box_az; deltaY++)
					{
						int dyi = yi + deltaY;
						if (dyi < 0 || dyi >= iAz)
						{
							dyi = dyi < 0 ? dyi + iAz : dyi - iAz;
						}
						if (inVel[zi][dyi][dxi] != NanValue)
						{
							count++;
							vel_value += inVel[zi][dyi][dxi];
						}
					}
				}
				if (count > 0)
				{
					float value_temp = vel_value / count * 1.0;
					int offect = 0;
					float integer = 0.0;
					float decimals = modf(value_temp, &integer);
					if (fabs(decimals) <= 0.2)
					{
						offect = 0;
					}
					else
					{
						offect = value_temp < 0 ? -1 : 1;
					}
					outVel[zi][yi][xi] = integer + offect;;
				}
			}
		}
	}
	return outVel;
}

void FillHole::DoFillHole(SVariableData& data, json jsonParamObj)
{
	int az_winds = jsonParamObj["azWinds"];
	int bin_winds = jsonParamObj["binWinds"];
	float snrMinValue = jsonParamObj["snrMin"];
	float holeRange = jsonParamObj["holrRange"];
	float holeRatio = jsonParamObj["holeRatio"];
	int doublBias_el_winds = jsonParamObj["doublBiasElWinds"];
	int doublBias_az_winds = jsonParamObj["doublBiasAzWinds"];
	int doublBias_bin_winds = jsonParamObj["doublBiasBinWinds"];
	vector<vector<vector<float>>> temparrVel = vel_Even(data.arrVel);
	data.arrDbz = weightBinFill(data.arrDbz, az_winds, bin_winds);
	data.arrSnr = weightBinFill(data.arrSnr, az_winds, bin_winds);
	data.arrWid = weightBinFill(data.arrWid, az_winds, bin_winds);
	data.arrCc = weightBinFill(data.arrCc, az_winds, bin_winds);
	data.arrZdr = weightBinFill(data.arrZdr, az_winds, bin_winds);
	//data.arrDp = weightBinFill(data.arrDp, az_winds, bin_winds);
	temparrVel = weightBinFill(temparrVel, az_winds, bin_winds);
	fill_Basic(temparrVel, data.arrDbz, data.arrWid, data.arrSnr, snrMinValue, holeRange, holeRatio);
	fill_DoubleBias(data.arrDbz, data.arrCc, data.arrZdr, data.arrDp, doublBias_el_winds, doublBias_az_winds, doublBias_bin_winds, 180);
	//three_Fill(data.arrSnr, holeRange, holeRatio);
	//three_Fill(data.arrDbt, holeRange, holeRatio); //TODO: Dbt 填充
	int iEl(RadarData::get_iEl()), iAz(RadarData::get_iAz());
	for (int i = 0; i < iEl; i++)
	{
		vector<int> el_rangeList = RadarData::get_el_rangeList();
		int iRange = el_rangeList[i];
		for (int j = 0; j < iAz; j++)
		{
			for (int k = 0; k < iRange; k++)
			{
				if (Equal_Float(data.arrVel[i][j][k], NanValue) && (temparrVel[i][j][k]!= NanValue))
				{
					data.arrVel[i][j][k] = temparrVel[i][j][k];
				}
			}
		}
	}
}

void FillHole::DoFillHole_snr(SVariableData& data, const Vec3D<unsigned char>::Type remove_flag, json jsonParamObj)
{
	int az_winds = 1;
	int bin_winds = 5;
	float snrMinValue = 10;
	float holeRange = 1;
	float holeRatio = 0.1;
	int doublBias_el_winds = 1;
	int doublBias_az_winds = 2;
	int doublBias_bin_winds = 5;


	if (!jsonParamObj.empty())
	{
		az_winds = jsonParamObj.value("azWinds", 1);
		bin_winds = jsonParamObj.value("binWinds", 5);
		snrMinValue = jsonParamObj.value("snrMin", 10);
		holeRange = jsonParamObj.value("holrRange", 1);
		holeRatio = jsonParamObj.value("holeRatio", 0.1);
		doublBias_el_winds = jsonParamObj.value("doublBiasElWinds", 1);
		doublBias_az_winds = jsonParamObj.value("doublBiasAzWinds", 2);
		doublBias_bin_winds = jsonParamObj.value("doublBiasBinWinds", 5);
		_ltysnrMinFlag = jsonParamObj.value("ltysnrMinFlag", 0);
		_ltyArea = jsonParamObj.value("ltyArea", 100);

	}

	_remove_flags = remove_flag;
	vector<vector<vector<float>>> temparrVel = vel_Even(data.arrVel);
	data.arrDbz = weightBinFill_snr(data.arrDbz, data.arrSnr, snrMinValue, az_winds, bin_winds);
	data.arrSnr = weightBinFill_snr(data.arrSnr, data.arrSnr, snrMinValue, az_winds, bin_winds);
	data.arrWid = weightBinFill_snr(data.arrWid, data.arrSnr, snrMinValue, az_winds, bin_winds);
	data.arrCc = weightBinFill_snr(data.arrCc, data.arrSnr, snrMinValue, az_winds, bin_winds);
	data.arrZdr = weightBinFill_snr(data.arrZdr, data.arrSnr, snrMinValue, az_winds, bin_winds);
	//data.arrDp = weightBinFill(data.arrDp, az_winds, bin_winds);
	temparrVel = weightBinFill_snr(temparrVel, data.arrSnr, snrMinValue, az_winds, bin_winds);

	fill_Basic_snr(temparrVel, data.arrDbz, data.arrWid, data.arrSnr, snrMinValue, holeRange, holeRatio);

	fill_DoubleBias(data.arrDbz, data.arrCc, data.arrZdr, data.arrDp, doublBias_el_winds, doublBias_az_winds, doublBias_bin_winds, 180);
	//three_Fill(data.arrSnr, holeRange, holeRatio);
	//three_Fill(data.arrDbt, holeRange, holeRatio); //TODO: Dbt 填充
	int iEl(RadarData::get_iEl()), iAz(RadarData::get_iAz());
	vector<int> el_rangeList = RadarData::get_el_rangeList();
#pragma omp parallel for
	for (int i = 0; i < iEl; i++)
	{
		int iRange = el_rangeList[i];
		for (int j = 0; j < iAz; j++)
		{
			for (int k = 0; k < iRange; k++)
			{
				if (Equal_Float(data.arrVel[i][j][k], NanValue) && (temparrVel[i][j][k]!= NanValue))
				{
					data.arrVel[i][j][k] = temparrVel[i][j][k];
				}
			}
		}
	}
}

void FillHole::fill_MeanKdp(vector<vector<vector<float>>>& arrDbz, vector<vector<vector<float>>>& arrKdp, int el_Winds, int az_Winds, int bin_Winds)
{
	int elnum(RadarData::get_iEl()), aznum(RadarData::get_iAz());
	vector<int> el_rangeList = RadarData::get_el_rangeList();
	int binnum = el_rangeList[0];
	vector<vector<vector<float>>>new_dbzV = arrDbz;
	vector<vector<vector<float>>>new_kdpV = arrKdp;

#pragma omp parallel for
	for (int el = 0; el < elnum; el++)
	{
		int minel = el - el_Winds < 0 ? 0 : el - el_Winds;
		int maxel = el + el_Winds > elnum - 1 ? elnum - 1 : el + el_Winds;
		for (int az = 0; az < aznum; az++)
		{
			int minaz = az - az_Winds < 0 ? 0 : az - az_Winds;
			int maxaz = az + az_Winds > aznum - 1 ? aznum - 1 : az + az_Winds;
			int binnum = el_rangeList[el];
			for (int bin = 0; bin < binnum; bin++)
			{
				/*确定边界范围*/
				int mini = bin - bin_Winds < 0 ? 0 : bin - bin_Winds;
				int maxi = bin + bin_Winds > binnum - 1 ? binnum - 1 : bin + bin_Winds;
				/*如果强度有值，其他无值，必须填充 -- 可以迭代 -- Phidp 均值 -- 迭代*/
				if ((arrDbz[el][az][bin]!= NanValue) && Equal_Float(arrKdp[el][az][bin] , NanValue))
				{
					float KdpSum = 0.0f, tempKdp = 0.0f;
					int KdpNum = 0;
					for (int el_index = minel; el_index <= maxel; el_index++)
					{
						for (int az_index = minaz; az_index <= maxaz; az_index++)
						{
							for (int bin_index = mini; bin_index <= maxi; bin_index++)
							{
								tempKdp = arrKdp[el_index][az_index][bin_index];
								if (tempKdp != NanValue)
								{
									KdpSum += tempKdp;
									KdpNum++;

								}
							}
						}
					}
					if (KdpNum <= 0)
						continue;
					arrKdp[el][az][bin] = KdpSum / KdpNum * 1.0;
				}
			}
		}
	}
}

bool FillHole::Equal_Float(float a, float b, float epsilon)
{
	return fabs(a - b) < epsilon;
}

void FillHole::fill_Basic(vector<vector<vector<float>>>& arrVel, vector<vector<vector<float>>>& arrDbz, vector<vector<vector<float>>>& arrWid, vector<vector<vector<float>>>& arrSnr, float minSnr, int holeRange, float foleRatio)
{

	int iEl(RadarData::get_iEl()), iAz(RadarData::get_iAz());
	vector<int> el_rangeList = RadarData::get_el_rangeList();

	vector<vector<vector<float>>>new_dbzV = arrDbz;
	vector<vector<vector<float>>>new_velV = arrVel;
	vector<vector<vector<float>>>new_widV = arrWid;
	vector<vector<vector<float>>>new_snr = arrSnr;
	int iRange = el_rangeList[0];
#pragma omp parallel for 
	for (int i = 0; i < iEl; i++)
	{
		for (int j = 0; j < iAz; j++)
		{
			for (int k = 0; k < iRange; k++)
			{
				if (Equal_Float(new_dbzV[i][j][k], NanValue))
				{
					//四个方向上寻找有效点，都找到时进行填充
					int fillCount = 0;
					for (int n = j + 1; n < j + 2 * holeRange + 1; n++)
					{
						if (n >= iAz)
						{
							continue;
						}
						if (new_dbzV[i][n][k] != NanValue)
						{
							fillCount++;
							break;
						}
					}
					for (int n = j - 1; n > j - 2 * holeRange - 1; n--)
					{
						if (n < 0)
						{
							continue;
						}
						if (new_dbzV[i][n][k] != NanValue)
						{
							fillCount++;
							break;
						}
					}
					for (int o = k + 1; o < k + 5 * holeRange + 1; o++)
					{
						if (o >= iRange)
						{
							continue;
						}
						if (new_dbzV[i][j][o] != NanValue)
						{
							fillCount++;
							break;
						}
					}
					for (int o = k - 1; o > k - 5 * holeRange - 1; o--)
					{
						if (o < 0)
						{
							continue;
						}
						if (new_dbzV[i][j][o] != NanValue)
						{
							fillCount++;
							break;
						}
					}
					if (fillCount < 3)
					{
						continue;
					}

					//dbz总和 、dbz个数
					float snrSum = 0, snrNum = 0;
#if 1
					for (int n = j - 2 * holeRange; n < j + 2 * holeRange + 1; n++)
					{
						for (int o = k - 5 * holeRange; o < k + 5 * holeRange + 1; o++)
						{
							if (n < 0 || n >= iAz || o < 0 || o >= iRange)
							{
								continue;
							}
							if (arrSnr[i][n][o] != NanValue)
							{
								snrSum += arrSnr[i][n][o];
								snrNum++;
							}
						}
					}

					if (snrSum * 1.0 / snrNum < minSnr && snrNum > 0)
					{
						continue;
					}
#endif 
					//单偏振空洞填充

					float effortSum = 0, allSum = 0, dbzSum = 0, velSum = 0, widSum = 0;
					snrSum = 0;

					vector<float > velMode;
					int zhengnum = 0, funum = 0;
					for (int n = j - 2 * holeRange; n < j + 2 * holeRange + 1; n++)
					{
						for (int o = k - 11 * holeRange; o < k + 11 * holeRange + 1; o++)
						{
							if (n < 0 || n >= iAz || o < 0 || o >= iRange)
							{
								continue;
							}
							if ((new_dbzV[i][n][o] != NanValue) && (new_velV[i][n][o] != NanValue) &&
								(new_widV[i][n][o] != NanValue) && (new_snr[i][n][o] != NanValue))
							{
								dbzSum += new_dbzV[i][n][o];
								snrSum += new_snr[i][n][o];
								velSum += new_velV[i][n][o];
								widSum += new_widV[i][n][o];
								velMode.emplace_back(abs(new_velV[i][n][o]));

								if (new_velV[i][n][o] >= 0)
									zhengnum++;
								else
									funum++;
								effortSum++;
							}
							allSum++;
						}
					}

					if (effortSum / allSum > foleRatio && effortSum > 0)
					{
						arrDbz[i][j][k] = dbzSum / effortSum;
						arrSnr[i][j][k] = snrSum / effortSum;
						float velmodevalue = GetVelDataMode(velMode);
						if (velmodevalue != -1.0f)
							arrVel[i][j][k] = zhengnum >= funum ? velmodevalue : velmodevalue * -1;
						else
							arrVel[i][j][k] = velSum / effortSum;
						arrWid[i][j][k] = widSum / effortSum;
					}
				}
			}
		}
	}

	new_dbzV = arrDbz;
	new_velV = arrVel;
	new_widV = arrWid;
	new_snr = arrSnr;
#pragma omp parallel for
	for (int i = 0; i < iEl; i++)
	{
		Mat src(iAz, iRange, CV_8UC1);
		unsigned char* ptmp = NULL;
		for (int j = 0; j < iAz; j++)
		{
			ptmp = src.ptr<uchar>(j);
			for (int k = 0; k < iRange; k++)
			{
				ptmp[k] = (arrDbz[i][j][k] != NanValue) ? 0 : NanValue;
			}
		}
		Mat src2(iAz, iRange, CV_8UC1);
		threshold(src, src2, 128, NanValue, CV_THRESH_BINARY_INV);
		SmallRegionPointsRemove(src, src2, 500, 1, 0);

		unsigned char* ptmp2 = NULL;
		for (int j = 0; j < iAz; j++)
		{
			ptmp = src.ptr<uchar>(j);
			ptmp2 = src2.ptr<uchar>(j);
			for (int k = 0; k < iRange; k++)
			{
				if (ptmp2[k] == 0 && Equal_Float(arrDbz[i][j][k], NanValue))
				{
					int effortSum = 0, allSum = 0, dbzSum = 0, velSum = 0, widSum = 0, snrSum = 0;
					for (int n = j - 2 * holeRange; n < j + 2 * holeRange + 1; n++)
					{
						for (int o = k - 11 * holeRange; o < k + 11 * holeRange + 1; o++)
						{
							if (n < 0 || n >= iAz || o < 0 || o >= iRange)
							{
								continue;
							}
							if ((new_dbzV[i][n][o] != NanValue) && (new_velV[i][n][o] != NanValue) &&
								(new_widV[i][n][o] != NanValue) && (new_snr[i][n][o] != NanValue))
							{
								dbzSum += new_dbzV[i][n][o];
								velSum += new_velV[i][n][o];
								widSum += new_widV[i][n][o];
								snrSum += new_snr[i][n][o];
								effortSum++;
							}
							allSum++;
						}
					}

					if (effortSum > 0)
					{
						arrDbz[i][j][k] = dbzSum / effortSum;
						arrVel[i][j][k] = velSum / effortSum;
						arrWid[i][j][k] = widSum / effortSum;
						arrSnr[i][j][k] = snrSum / effortSum;
					}
				}
			}
		}
	}
}

void FillHole::fill_Basic_snr(vector<vector<vector<float>>>& arrVel, vector<vector<vector<float>>>& arrDbz, vector<vector<vector<float>>>& arrWid, vector<vector<vector<float>>>& arrSnr, float minSnr, int holeRange, float foleRatio)
{

	int iEl(RadarData::get_iEl()), iAz(RadarData::get_iAz());
	vector<int> el_rangeList = RadarData::get_el_rangeList();

	vector<vector<vector<float>>>new_dbzV = arrDbz;
	vector<vector<vector<float>>>new_velV = arrVel;
	vector<vector<vector<float>>>new_widV = arrWid;
	vector<vector<vector<float>>>new_snr = arrSnr;
	int iRange = el_rangeList[0];
#pragma omp parallel for 
	for (int i = 0; i < iEl; i++)
	{
		for (int j = 0; j < iAz; j++)
		{
			for (int k = 0; k < iRange; k++)
			{
				if (new_dbzV[i][j][k] == NanValue)
				{
					//四个方向上寻找有效点，都找到时进行填充
					int fillCount = 0;
					for (int n = j + 1; n < j + 2 * holeRange + 1; n++)
					{
						if (n >= iAz)
						{
							continue;
						}
						if ((new_dbzV[i][n][k] != NanValue))
						{
							fillCount++;
							break;
						}
					}
					for (int n = j - 1; n > j - 2 * holeRange - 1; n--)
					{
						if (n < 0)
						{
							continue;
						}
						if ((new_dbzV[i][n][k] != NanValue))
						{
							fillCount++;
							break;
						}
					}
					for (int o = k + 1; o < k + 5 * holeRange + 1; o++)
					{
						if (o >= iRange)
						{
							continue;
						}
						if ((new_dbzV[i][j][o] != NanValue))
						{
							fillCount++;
							break;
						}
					}
					for (int o = k - 1; o > k - 5 * holeRange - 1; o--)
					{
						if (o < 0)
						{
							continue;
						}
						if ((new_dbzV[i][j][o] != NanValue))
						{
							fillCount++;
							break;
						}
					}
					if (fillCount < 3)
					{
						continue;
					}

					//dbz总和 、dbz个数
					float snrSum = 0, snrNum = 0;
#if 1
					for (int n = j - 2 * holeRange; n < j + 2 * holeRange + 1; n++)
					{
						for (int o = k - 5 * holeRange; o < k + 5 * holeRange + 1; o++)
						{
							if (n < 0 || n >= iAz || o < 0 || o >= iRange)
							{
								continue;
							}
							if (!Equal_Float(arrSnr[i][n][o], NanValue))
							{
								snrSum += arrSnr[i][n][o];
								snrNum++;
							}
						}
					}

					if (snrNum > 0 && snrSum * 1.0 / snrNum < minSnr)
					{
						continue;
					}
#endif 
					//单偏振空洞填充

					float effortSum = 0, allSum = 0, dbzSum = 0, velSum = 0, widSum = 0;
					snrSum = 0;

					vector<float > velMode;
					int zhengnum = 0, funum = 0;
					for (int n = j - 2 * holeRange; n < j + 2 * holeRange + 1; n++)
					{
						for (int o = k - 11 * holeRange; o < k + 11 * holeRange + 1; o++)
						{
							if (n < 0 || n >= iAz || o < 0 || o >= iRange)
							{
								continue;
							}
							if ((new_dbzV[i][n][o]!= NanValue) && (new_velV[i][n][o] != NanValue) &&
								(new_widV[i][n][o]!= NanValue) && (new_snr[i][n][o] != NanValue))
							{
								dbzSum += new_dbzV[i][n][o];
								snrSum += new_snr[i][n][o];
								velSum += new_velV[i][n][o];
								widSum += new_widV[i][n][o];
								velMode.emplace_back(abs(new_velV[i][n][o]));

								if (new_velV[i][n][o] >= 0)
									zhengnum++;
								else
									funum++;
								effortSum++;
							}
							allSum++;
						}
					}

					if (effortSum / allSum > foleRatio && effortSum > 0 && _remove_flags[i][j][k] == 1)
					{

						arrDbz[i][j][k] = dbzSum / effortSum;
						arrSnr[i][j][k] = snrSum / effortSum;
						float velmodevalue = GetVelDataMode(velMode);
						if ((velmodevalue != -1.0f))
							arrVel[i][j][k] = zhengnum >= funum ? velmodevalue : velmodevalue * -1;
						else
							arrVel[i][j][k] = velSum / effortSum;
						arrWid[i][j][k] = widSum / effortSum;
					}
				}
			}
		}
	}

	new_dbzV = arrDbz;
	new_velV = arrVel;
	new_widV = arrWid;
	new_snr = arrSnr;
#pragma omp parallel for
	for (int i = 0; i < iEl; i++)
	{
		Mat src(iAz, iRange, CV_8UC1);
		unsigned char* ptmp = NULL;
		for (int j = 0; j < iAz; j++)
		{
			ptmp = src.ptr<uchar>(j);
			for (int k = 0; k < iRange; k++)
			{
				ptmp[k] = (arrDbz[i][j][k] != NanValue) ? 0 : NanValue;
			}
		}
		Mat src2(iAz, iRange, CV_8UC1);
		threshold(src, src2, 128, NanValue, CV_THRESH_BINARY_INV);
		SmallRegionPointsRemove(src, src2, _ltyArea, 1, 0);

		unsigned char* ptmp2 = NULL;
		for (int j = 0; j < iAz; j++)
		{
			ptmp = src.ptr<uchar>(j);
			ptmp2 = src2.ptr<uchar>(j);
			for (int k = 0; k < iRange; k++)
			{
				if (ptmp2[k] == 0 && Equal_Float(arrDbz[i][j][k], NanValue))
				{
					int effortSum = 0, allSum = 0, dbzSum = 0, velSum = 0, widSum = 0, snrSum = 0;
					for (int n = j - 2 * holeRange; n < j + 2 * holeRange + 1; n++)
					{
						for (int o = k - 11 * holeRange; o < k + 11 * holeRange + 1; o++)
						{
							if (n < 0 || n >= iAz || o < 0 || o >= iRange)
							{
								continue;
							}
							if ((new_dbzV[i][n][o]!= NanValue) && (new_velV[i][n][o] != NanValue) &&
								(new_widV[i][n][o] != NanValue) && (new_snr[i][n][o] != NanValue))
							{
								dbzSum += new_dbzV[i][n][o];
								velSum += new_velV[i][n][o];
								widSum += new_widV[i][n][o];
								snrSum += new_snr[i][n][o];
								effortSum++;
							}
							allSum++;
						}
					}

					if (effortSum <= 0) continue;
					float tmp_Snr = snrSum / effortSum;
					if ((tmp_Snr < minSnr) && (_ltysnrMinFlag == 1)) continue;
					else {
						if (_remove_flags[i][j][k] == 1)
						{
							arrDbz[i][j][k] = dbzSum / effortSum;
							arrVel[i][j][k] = velSum / effortSum;
							arrWid[i][j][k] = widSum / effortSum;
							arrSnr[i][j][k] = tmp_Snr;
						}
					}

				}
			}
		}
	}
}


void FillHole::fill_DoubleBias(vector<vector<vector<float>>>& arrDbz,
	vector<vector<vector<float>>>& arrCc,
	vector<vector<vector<float>>>& arrZdr,
	vector<vector<vector<float>>>& arrDp,
	int el_Winds, int az_Winds, int bin_Winds, float Max)
{
	int elnum(RadarData::get_iEl()), aznum(RadarData::get_iAz());
	vector<int> el_rangeList = RadarData::get_el_rangeList();

	int binnum = el_rangeList[0];
// 	vector<vector<vector<float>>>new_dbzV = arrDbz;
// 	vector<vector<vector<float>>>new_ccV = arrCc;
// 	vector<vector<vector<float>>>new_zdrV = arrZdr;
// 	vector<vector<vector<float>>>new_dpV = arrDp;

 #pragma omp parallel for
 	for (int el = 0; el < elnum; el++)
 	{
 		int minel = el - el_Winds < 0 ? 0 : el - el_Winds;
 		int maxel = el + el_Winds > elnum - 1 ? elnum - 1 : el + el_Winds;
 		for (int az = 0; az < aznum; az++)
 		{
 			int minaz = az - az_Winds < 0 ? 0 : az - az_Winds;
 			int maxaz = az + az_Winds > aznum - 1 ? aznum - 1 : az + az_Winds;
 			for (int bin = 0; bin < binnum; bin++)
 			{
 				/*确定边界范围*/
 				int mini = bin - bin_Winds < 0 ? 0 : bin - bin_Winds;
 				int maxi = bin + bin_Winds > binnum - 1 ? binnum - 1 : bin + bin_Winds;
 				/*如果强度有值，其他无值，必须填充 -- 可以迭代 -- cc 填充 75分位 -- 迭代*/
 				if ((arrDbz[el][az][bin]!= NanValue) && Equal_Float(arrCc[el][az][bin], NanValue))
 				{
 					vector<float> cctemp;
 					float tempV = NanValue;
 					for (int el_index = minel; el_index <= maxel; el_index++)
 					{
 						for (int az_index = minaz; az_index <= maxaz; az_index++)
 						{
 							for (int bin_index = mini; bin_index <= maxi; bin_index++)
 							{
 								tempV = arrCc[el_index][az_index][bin_index];
 								if ((tempV != NanValue))
 								{
 									cctemp.emplace_back(tempV);
 								}
 							}
 						}
 					}
 					if (cctemp.size() <= 0)
 						continue;
 					float ccnew = CountQuartile(cctemp)[3];
 					if (ccnew != 0)
 					{
 						arrCc[el][az][bin] = ccnew;
 						//cout << ccnew << endl;
 					}
 
 					else
 						arrCc[el][az][bin] = 0.99;
 				}
 
 				/*如果强度有值，其他无值，必须填充 -- 可以迭代 -- zdr 填充 50分位 -- 迭代*/
 				if ((arrDbz[el][az][bin]!= NanValue) && Equal_Float(arrZdr[el][az][bin], NanValue))
 				{
 					vector<float> zdrtemp;
 					float tempZdr = NanValue;
 					for (int el_index = minel; el_index <= maxel; el_index++)
 					{
 						for (int az_index = minaz; az_index <= maxaz; az_index++)
 						{
 							for (int bin_index = mini; bin_index <= maxi; bin_index++)
 							{
 								tempZdr = arrZdr[el_index][az_index][bin_index];
 								if ((tempZdr != NanValue))
 								{
 									zdrtemp.emplace_back(tempZdr);
 								}
 							}
 						}
 					}
 					if (zdrtemp.size() <= 0)
 						continue;
 					int zdrnew = CountQuartile(zdrtemp)[2];
 					arrZdr[el][az][bin] = zdrnew;
 				}
 			}
 		}
 	}
}

/// <summary>
/// 
/// </summary>
/// <param name="arrDbz">待处理数据</param>
/// <param name="holeRange">填充窗口大小</param>
/// <param name="foleRatio">最小有效点比例</param>
void FillHole::three_Fill(vector<vector<vector<float>>>& arrDbz, int holeRange, float foleRatio)
{

	int iEl(RadarData::get_iEl()), iAz(RadarData::get_iAz());
	vector<int> el_rangeList = RadarData::get_el_rangeList();
	vector<vector<vector<float>>>new_dbzV = arrDbz;
	int iRange = el_rangeList[0];
#pragma omp parallel for 
	for (int i = 0; i < iEl; i++)
	{

		for (int j = 0; j < iAz; j++)
		{
			for (int k = 0; k < iRange; k++)
			{
				if (new_dbzV[i][j][k] != NanValue)
				{
					//四个方向上寻找有效点，都找到时进行填充
					int fillCount = 0;

					int start = j - 2 * holeRange - 1;
					int end = j + 2 * holeRange + 1;
					start = std::max(start, 0);
					end = std::min(end, iAz);
					for (int n = start; n < end; n++)
					{
						if ((new_dbzV[i][n][k] != NanValue))
							fillCount++;
					}
					start = k - 5 * holeRange - 1;
					end = k + 5 * holeRange + 1;
					start = std::max(start, 0);
					end = std::min(end, iRange);

					for (int o = start; o < end; o++)
					{
						if (new_dbzV[i][j][o] != NanValue)
						{
							fillCount++;
						}
					}
					if (fillCount < 3)
					{
						continue;
					}

					int effortSum = 0;
					int allSum = 0;
					int dbzSum = 0;
					for (int m = i - holeRange; m < i + holeRange + 1; m++)
					{
						for (int n = j - 2 * holeRange; n < j + 2 * holeRange + 1; n++)
						{
							for (int o = k - 5 * holeRange; o < k + 5 * holeRange + 1; o++)
							{
								if (m < 0 || m >= iEl || n < 0 || n >= iAz || o < 0 || o >= iRange)
								{
									continue;
								}
								if (new_dbzV[m][n][o] != NanValue)
								{
									dbzSum += new_dbzV[m][n][o];

									effortSum++;
								}
								allSum++;
							}
						}
					}
					if (allSum > 0 and effortSum * 1.0 / allSum > foleRatio)
					{
						arrDbz[i][j][k] = dbzSum / effortSum;
					}
				}
			}
		}
	}
	new_dbzV = arrDbz;

	//单偏振连通域填充
#pragma omp parallel for
	for (int i = 0; i < iEl; i++)
	{

		Mat src(iAz, iRange, CV_8UC1);
		unsigned char* ptmp = NULL;
		for (int j = 0; j < iAz; j++)
		{
			ptmp = src.ptr<uchar>(j);
			for (int k = 0; k < iRange; k++)
			{
				ptmp[k] = (arrDbz[i][j][k] != NanValue) ? 0 : NanValue;
			}
		}
		Mat src2(iAz, iRange, CV_8UC1);
		threshold(src, src2, 128, NanValue, CV_THRESH_BINARY_INV);
		SmallRegionPointsRemove(src, src2, 300, 1, 0);
		unsigned char* ptmp2 = NULL;
		for (int j = 0; j < iAz; j++)
		{
			ptmp = src.ptr<uchar>(j);
			ptmp2 = src2.ptr<uchar>(j);
			for (int k = 0; k < iRange; k++)
			{
				if (ptmp2[k] == 0 && Equal_Float(arrDbz[i][j][k], NanValue))
				{
					int effortSum = 0;
					int allSum = 0;
					int dbzSum = 0;
					float velSum = 0;
					int widSum = 0;
					for (int m = i - holeRange; m < i + holeRange + 1; m++)
					{
						for (int n = j - 2 * holeRange; n < j + 2 * holeRange + 1; n++)
						{
							for (int o = k - 5 * holeRange; o < k + 5 * holeRange + 1; o++)
							{
								if (m < 0 || m >= iEl || n < 0 || n >= iAz || o < 0 || o >= iRange)
								{
									continue;
								}
								if (Equal_Float(new_dbzV[m][n][o], NanValue))
								{
									dbzSum += new_dbzV[m][n][o];

									effortSum++;
								}
								allSum++;
							}
						}
					}

					if (effortSum > 0)
					{
						arrDbz[i][j][k] = dbzSum / effortSum;
					}
				}
			}
		}
	}
}

/// <summary>
/// 填充后数据
/// </summary>
/// <param name="IuputData"></param>
/// <param name="az_Winds">方位角开窗大小</param>
/// <param name="bin_Winds">径向上开窗大小</param>
/// <returns></returns>
vector<vector<vector<float>>> FillHole::weightBinFill(const vector<vector<vector<float>>>& IuputData, int az_Winds, int bin_Winds)
{
	int elnum(RadarData::get_iEl()), aznum(RadarData::get_iAz());
	vector<int> del_rangeList = RadarData::get_el_rangeList();
	int binnum = del_rangeList[0];
	// 输出出去的是全部填充后的值
	vector<vector<vector<float>>> Filldata = IuputData;
#pragma omp parallel for
	for (int el = 0; el < elnum; ++el)
	{
		for (int az = 0; az < aznum; ++az)
		{
			int Frist_Xnum = count_if(IuputData[el][az].begin(), IuputData[el][az].end(), [&](const float value) {return (value != NanValue); });
			if (Frist_Xnum < 2)
				continue;
			for (int bin = 0; bin < binnum - 1; )
			{
				int nextbin = bin; // 寻找第一个有效点的下标
				while (Equal_Float(IuputData[el][az][nextbin], NanValue) && nextbin < binnum - 1) nextbin++;
				if (nextbin >= binnum - 1)break;

				int nanbin = nextbin + 1;// 寻找在有效点后的第一个无效点的位置
				while (!Equal_Float(IuputData[el][az][nanbin], NanValue) && nanbin < binnum - 1) nanbin++;
				if (nanbin >= binnum - 1)break;

				int followbin = nanbin + 1;// 寻找接下来有效点的位置
				while (Equal_Float(IuputData[el][az][followbin], NanValue) && followbin < binnum && nanbin < binnum) followbin++;
				if (followbin >= binnum)break;

				int front = nanbin - 1;
				int diffNanNum = followbin - nanbin;
				//沿着当前径向寻找无效点，找到下一个有效点的位置，判断两者之前的差距，差距大于20不进行填充
				if (diffNanNum <= 20 && diffNanNum > 0)
				{
					// 当前点无效值，往下找10个点、往上找10个点，判断各个有效点比例，小于50%不进行填充
					// 边界值判断
					int DownLimit = front - 10, UpLimit = followbin + 10;
					if (DownLimit < 0)DownLimit = 0;
					if (UpLimit >= binnum)UpLimit = binnum - 1;

					int DownValueNum = 0, UpValueNum = 0;
					int Downallnum = 0, Upallnum = 0;
					float DownSum = 0, UpSum = 0;
					float DownMean = 0, UpMean = 0;
					for (int i = front; i > DownLimit; i--)
					{
						Downallnum++;
						if (IuputData[el][az][i]!= NanValue)
						{
							DownValueNum++;
							DownSum += IuputData[el][az][i];
						}
					}

					for (int i = followbin; i < UpLimit; i++)
					{
						Upallnum++;
						if (IuputData[el][az][i] != NanValue)
						{
							UpValueNum++;
							UpSum += IuputData[el][az][i];
						}
					}
					if (DownValueNum > 0 and UpValueNum > 0)
					{
						DownMean = DownSum / DownValueNum * 1.0;
						UpMean = UpSum / UpValueNum * 1.0;
						if ((DownValueNum + UpValueNum) * 1.0 / (Downallnum + Upallnum) * 1.0 > 0.5)
						{
							for (int i = nanbin, j = 0; i < followbin, j < diffNanNum; i++, j++)
							{
								float downratio = (diffNanNum - j) * 1.0 / diffNanNum * 1.0;
								float upratio = j * 1.0 / diffNanNum * 1.0;
								Filldata[el][az][i] = DownMean * downratio + UpMean * upratio;
							}
						}

					}

				}
				bin = followbin;
			}
#if 1

			int nextbin = 0; // 寻找第一个有效点的下标
			while (Equal_Float(IuputData[el][az][nextbin], NanValue) && nextbin < binnum)nextbin++;

			for (int bin = 0; bin < nextbin; bin++)
			{
				/*确定边界范围*/
				int minaz = az - az_Winds < 0 ? 0 : az - az_Winds;
				int maxaz = az + az_Winds > aznum - 1 ? aznum - 1 : az + az_Winds;

				int mini = bin - bin_Winds < 0 ? 0 : bin - bin_Winds;
				int maxi = bin + bin_Winds > binnum - 1 ? binnum - 1 : bin + bin_Winds;
				if (Equal_Float(IuputData[el][az][bin], NanValue))
				{
					float sum = 0;
					int sum_conut = 0;
					int all_Count = 0;
					/*取均值进行填充*/
					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							all_Count++;
							if (IuputData[el][az_index][bin_index] != NanValue)
							{
								sum_conut++;
								sum += IuputData[el][az_index][bin_index];
							}
						}
					}
					/*进行填充*/
					if (sum_conut > 0 && (sum_conut * 1.0 / all_Count * 1.0 > 0.5))
						//Filldata[el][az][bin] = 20;
						Filldata[el][az][bin] = sum / sum_conut * 1.0;
				}
			}

			int overbin = binnum - 1;
			while (Equal_Float(IuputData[el][az][overbin], NanValue) && overbin > 0) overbin--;


			for (int bin = overbin + 1; bin < binnum; bin++)
			{
				/*确定边界范围*/
				int minaz = az - az_Winds < 0 ? 0 : az - az_Winds;
				int maxaz = az + az_Winds > aznum - 1 ? aznum - 1 : az + az_Winds;

				int mini = bin - bin_Winds < 0 ? 0 : bin - bin_Winds;
				int maxi = bin + bin_Winds > binnum - 1 ? binnum - 1 : bin + bin_Winds;
				if (Equal_Float(IuputData[el][az][bin], NanValue))
				{
					float sum = 0;
					int sum_conut = 0;
					int all_Count = 0;
					/*取均值进行填充*/
					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							all_Count++;
							if (IuputData[el][az_index][bin_index] != NanValue)
							{
								sum_conut++;
								sum += IuputData[el][az_index][bin_index];
							}
						}
					}
					/*进行填充*/
					if (sum_conut > 0 && (sum_conut * 1.0 / all_Count * 1.0 > 0.5))
						Filldata[el][az][bin] = sum / sum_conut * 1.0;
				}
			}
#endif
		}
	}
	return Filldata;
}

/// <summary>
/// 径向填充带信噪限制
/// </summary>
/// <param name="IuputData"></param>
/// <param name="az_Winds">方位角开窗大小</param>
/// <param name="bin_Winds">径向上开窗大小</param>
/// <returns></returns>
vector<vector<vector<float>>> FillHole::weightBinFill_snr(const vector<vector<vector<float>>>& IuputData, const vector<vector<vector<float>>> inSnr, float snr_thr, int az_Winds, int bin_Winds)
{
	int elnum(RadarData::get_iEl()), aznum(RadarData::get_iAz());
	vector<int> del_rangeList = RadarData::get_el_rangeList();
	int binnum = del_rangeList[0];
	// 输出出去的是全部填充后的值
	vector<vector<vector<float>>> Filldata = IuputData;
#pragma omp parallel for
	for (int el = 0; el < elnum; ++el)
	{
		for (int az = 0; az < aznum; ++az)
		{
			int Frist_Xnum = count_if(IuputData[el][az].begin(), IuputData[el][az].end(), [&](const float value) {return !Equal_Float(value, NanValue); });
			if (Frist_Xnum < 2)
				continue;
			for (int bin = 0; bin < binnum - 1; )
			{
				int nextbin = bin; // 寻找第一个有效点的下标
				while (Equal_Float(IuputData[el][az][nextbin], NanValue) && nextbin < binnum - 1) nextbin++;
				if (nextbin >= binnum - 1)break;

				int nanbin = nextbin + 1;// 寻找在有效点后的第一个无效点的位置
				while (!Equal_Float(IuputData[el][az][nanbin], NanValue) && nanbin < binnum - 1) nanbin++;
				if (nanbin >= binnum - 1)break;

				int followbin = nanbin + 1;// 寻找接下来有效点的位置
				while (Equal_Float(IuputData[el][az][followbin], NanValue) && followbin < binnum && nanbin < binnum) followbin++;
				if (followbin >= binnum)break;

				int front = nanbin - 1;
				int diffNanNum = followbin - nanbin;
				//沿着当前径向寻找无效点，找到下一个有效点的位置，判断两者之前的差距，差距大于20不进行填充
				if (diffNanNum <= 20 && diffNanNum > 0)
				{
					// 当前点无效值，往下找10个点、往上找10个点，判断各个有效点比例，小于50%不进行填充
					// 边界值判断
					int DownLimit = front - 10, UpLimit = followbin + 10;
					if (DownLimit < 0)DownLimit = 0;
					if (UpLimit >= binnum)UpLimit = binnum - 1;

					int DownValueNum = 0, UpValueNum = 0;
					int Downallnum = 0, Upallnum = 0;
					float DownSum = 0, UpSum = 0;
					float DownMean = 0, UpMean = 0;
					float DownSum_snr = 0, UpSum_snr = 0;
					float Mean_snr = 0;
					for (int i = front; i > DownLimit; i--)
					{
						Downallnum++;
						if (IuputData[el][az][i] != NanValue)
						{
							DownValueNum++;
							DownSum += IuputData[el][az][i];
							DownSum_snr += inSnr[el][az][i];
						}
					}

					for (int i = followbin; i < UpLimit; i++)
					{
						Upallnum++;
						if (IuputData[el][az][i] != NanValue)
						{
							UpValueNum++;
							UpSum += IuputData[el][az][i];
							UpSum_snr += inSnr[el][az][i];
						}
					}
					if (DownValueNum > 0 and UpValueNum > 0)
					{
						DownMean = DownSum / DownValueNum * 1.0;
						UpMean = UpSum / UpValueNum * 1.0;
						Mean_snr = (DownSum_snr + UpSum_snr) / (DownValueNum + UpValueNum) * 1.0;
						if (((DownValueNum + UpValueNum) * 1.0 / (Downallnum + Upallnum) * 1.0) > 0.5 && Mean_snr > snr_thr)
						{
							for (int i = nanbin, j = 0; i < followbin, j < diffNanNum; i++, j++)
							{
								if (_remove_flags[el][az][i] == 1)
								{
									float downratio = (diffNanNum - j) * 1.0 / diffNanNum * 1.0;
									float upratio = j * 1.0 / diffNanNum * 1.0;
									Filldata[el][az][i] = DownMean * downratio + UpMean * upratio;
								}
							}
						}

					}

				}
				bin = followbin;
			}
#if 1

			int nextbin = 0; // 寻找第一个有效点的下标
			while (Equal_Float(IuputData[el][az][nextbin], NanValue) && nextbin < binnum)nextbin++;

			for (int bin = 0; bin < nextbin; bin++)
			{
				/*确定边界范围*/
				int minaz = az - az_Winds < 0 ? 0 : az - az_Winds;
				int maxaz = az + az_Winds > aznum - 1 ? aznum - 1 : az + az_Winds;

				int mini = bin - bin_Winds < 0 ? 0 : bin - bin_Winds;
				int maxi = bin + bin_Winds > binnum - 1 ? binnum - 1 : bin + bin_Winds;
				if (Equal_Float(IuputData[el][az][bin], NanValue))
				{
					float sum = 0;
					int sum_conut = 0;
					int all_Count = 0;
					float sum_snr = 0;
					/*取均值进行填充*/
					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							all_Count++;
							if (IuputData[el][az_index][bin_index] != NanValue)
							{
								sum_conut++;
								sum += IuputData[el][az_index][bin_index];
								sum_snr += inSnr[el][az_index][bin_index];
							}
						}
					}
					/*进行填充*/
					if ((sum_conut > 0 && (sum_conut * 1.0 / all_Count * 1.0 > 0.5)) && (sum_snr / sum_conut) > snr_thr && _remove_flags[el][az][bin] == 1)
						//Filldata[el][az][bin] = 20;

					{
						Filldata[el][az][bin] = sum / sum_conut * 1.0;
					}
				}
			}

			int overbin = binnum - 1;
			while (Equal_Float(IuputData[el][az][overbin], NanValue) && overbin > 0) overbin--;


			for (int bin = overbin + 1; bin < binnum; bin++)
			{
				/*确定边界范围*/
				int minaz = az - az_Winds < 0 ? 0 : az - az_Winds;
				int maxaz = az + az_Winds > aznum - 1 ? aznum - 1 : az + az_Winds;

				int mini = bin - bin_Winds < 0 ? 0 : bin - bin_Winds;
				int maxi = bin + bin_Winds > binnum - 1 ? binnum - 1 : bin + bin_Winds;
				if (Equal_Float(IuputData[el][az][bin], NanValue))
				{
					float sum = 0;
					int sum_conut = 0;
					int all_Count = 0;
					float sum_snr = 0;

					/*取均值进行填充*/
					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							all_Count++;
							if (IuputData[el][az_index][bin_index] != NanValue)
							{
								sum_conut++;
								sum += IuputData[el][az_index][bin_index];
								sum_snr += inSnr[el][az_index][bin_index];

							}
						}
					}
					/*进行填充*/
					if ((sum_conut > 0 && (sum_conut * 1.0 / all_Count * 1.0 > 0.5)) && (sum_snr / sum_conut) > snr_thr && _remove_flags[el][az][bin] == 1)
					{
						Filldata[el][az][bin] = sum / sum_conut * 1.0;

					}
				}
			}
#endif
		}
	}
	return Filldata;
}

void FillHole::SmallRegionPointsRemove(cv::Mat& Src, cv::Mat& Dst, int AreaLimit, int CheckMode, int NeihborMode)
{
	int RemoveCount = 0;
	//新建一幅标签图像初始化为0像素点，为了记录每个像素点检验状态的标签，0代表未检查，1代表正在检查,2代表检查不合格（需要反转颜色），3代表检查合格或不需检查   
	//初始化的图像全部为0，未检查  
	cv::Mat PointLabel = cv::Mat::zeros(Src.size(), CV_8UC1);
	if (CheckMode == 1)//去除小连通区域的白色点  
	{
		for (int i = 0; i < Src.rows; i++)
		{
			for (int j = 0; j < Src.cols; j++)
			{
				if (Src.at<uchar>(i, j) < 10)
				{
					PointLabel.at<uchar>(i, j) = 3;//将背景黑色点标记为合格，像素为3  
				}
			}
		}
	}
	else//去除孔洞，黑色点像素  
	{
		for (int i = 0; i < Src.rows; i++)
		{
			for (int j = 0; j < Src.cols; j++)
			{
				if (Src.at<uchar>(i, j) > 10)
				{
					PointLabel.at<uchar>(i, j) = 3;//如果原图是白色区域，标记为合格，像素为3  
				}
			}
		}
	}


	vector<cv::Point2i>NeihborPos;//将邻域压进容器  
	NeihborPos.push_back(cv::Point2i(-1, 0));
	NeihborPos.push_back(cv::Point2i(1, 0));
	NeihborPos.push_back(cv::Point2i(0, -1));
	NeihborPos.push_back(cv::Point2i(0, 1));
	if (NeihborMode == 1)
	{
		NeihborPos.push_back(cv::Point2i(-1, -1));
		NeihborPos.push_back(cv::Point2i(-1, 1));
		NeihborPos.push_back(cv::Point2i(1, -1));
		NeihborPos.push_back(cv::Point2i(1, 1));
	}
	else int a = 0;
	int NeihborCount = 4 + 4 * NeihborMode;
	int CurrX = 0, CurrY = 0;
	int count = 0;

#if 1
	//开始检测  
	for (int i = 0; i < Src.rows; i++)
	{
		for (int j = 0; j < Src.cols; j++)
		{
			if (PointLabel.at<uchar>(i, j) == 0)//标签图像像素点为0，表示还未检查的不合格点  
			{   //开始检查  
				std::vector<cv::Point2i>GrowBuffer;//记录检查像素点的个数  
				GrowBuffer.emplace_back(cv::Point2i(j, i));
				PointLabel.at<uchar>(i, j) = 1;//标记为正在检查  
				int CheckResult = 0;

				for (int z = 0; z < GrowBuffer.size(); z++)
				{
					for (int q = 0; q < NeihborCount; q++)
					{
						CurrX = GrowBuffer.at(z).x + NeihborPos.at(q).x;
						CurrY = GrowBuffer.at(z).y + NeihborPos.at(q).y;
						if (CurrX >= 0 && CurrX < Src.cols && CurrY >= 0 && CurrY < Src.rows)  //防止越界    
						{
							if (PointLabel.at<uchar>(CurrY, CurrX) == 0)
							{
								GrowBuffer.emplace_back(cv::Point2i(CurrX, CurrY));  //邻域点加入buffer    
								PointLabel.at<uchar>(CurrY, CurrX) = 1;           //更新邻域点的检查标签，避免重复检查    
							}
						}
					}
				}
				if (GrowBuffer.size() > AreaLimit) //判断结果（是否超出限定的大小），1为未超出，2为超出    
					CheckResult = 2;
				else
				{
					CheckResult = 1;
					RemoveCount++;//记录有多少区域被去除  
				}

				for (int z = 0; z < GrowBuffer.size(); z++)
				{
					CurrX = GrowBuffer.at(z).x;
					CurrY = GrowBuffer.at(z).y;
					PointLabel.at<uchar>(CurrY, CurrX) += CheckResult;//标记不合格的像素点，像素值为2  
				}
				//********结束该点处的检查**********    
			}
		}
	}

#endif

	CheckMode = NanValue * (1 - CheckMode);
	//开始反转面积过小的区域    
	for (int i = 0; i < Src.rows; ++i)
	{
		for (int j = 0; j < Src.cols; ++j)
		{
			if (PointLabel.at<uchar>(i, j) == 2)                                                //如果标记为2，表示不合格，反转成白色
			{
				Dst.at<uchar>(i, j) = CheckMode;
			}
			else if (PointLabel.at<uchar>(i, j) == 3)
			{
				Dst.at<uchar>(i, j) = Src.at<uchar>(i, j);
			}
		}
	}
}

float FillHole::GetVelDataMode(std::vector<float>& vec)
{
	std::map<float, int> frequency;

	for (const float& num : vec)
	{
		frequency[num]++;
	}

	float mostFrequentNumber = -1.0f;
	int maxFrequency = 0;

	for (const auto& pair : frequency)
	{
		if (pair.second > maxFrequency)
		{
			mostFrequentNumber = pair.first;
			maxFrequency = pair.second;
		}
	}
	return mostFrequentNumber;
}

vector<float> FillHole::CountQuartile( vector<float>& intsets) {
	vector<float> Quartile(5, 0.0f);
	const size_t size = intsets.size();

	if (size < 1) return Quartile;

	// 复制数据以避免修改原数组
	vector<float> sorted = intsets;

	// 计算最小值(Q0)和最大值(Q4)
	Quartile[0] = *min_element(sorted.begin(), sorted.end());
	Quartile[4] = *max_element(sorted.begin(), sorted.end());

	if (size < 2) return Quartile;

	// 排序数据（对于四分位数计算，完全排序更可靠）
	sort(sorted.begin(), sorted.end());

	// 计算中位数(Q2)
	const size_t mid = size / 2;
	Quartile[2] = (size % 2 == 0) ?
		(sorted[mid - 1] + sorted[mid]) / 2.0f :
		sorted[mid];

	if (size < 4) return Quartile;

	// 计算下四分位数(Q1)
	const size_t q1_pos = size / 4;
	if (size % 4 == 0) {
		Quartile[1] = (sorted[q1_pos - 1] + sorted[q1_pos]) / 2.0f;
	}
	else {
		Quartile[1] = sorted[q1_pos];
	}

	// 计算上四分位数(Q3)
	const size_t q3_pos = size - q1_pos - 1;
	if (size % 4 == 0) {
		Quartile[3] = (sorted[q3_pos] + sorted[q3_pos + 1]) / 2.0f;
	}
	else {
		Quartile[3] = sorted[q3_pos];
	}

	return Quartile;
}
//-----------------------------------------------------------------------------------------------------------------------------------------