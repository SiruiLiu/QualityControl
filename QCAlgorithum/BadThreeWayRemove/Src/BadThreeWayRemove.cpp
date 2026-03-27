#include "BadThreeWayRemove.h"
#include "../Config/BadThreeWayRemoveConfig.h"

BadThreeWave::BadThreeWave(const std::vector<float> elVList) :
	_elVList(elVList)
{
}

BadThreeWave::~BadThreeWave()
{
}

std::vector<std::vector<std::vector<float>>> BadThreeWave::Impl_BadThreeWave(
	const std::vector<std::vector<std::vector<float>>>& inDbz,
	const std::vector<std::vector<std::vector<float>>>& inCc)
{
	_elnum = inDbz.size();
	_aznum = inDbz[0].size();
	_binnum = inDbz[0][0].size();

#if 1
	auto DbzDataTemp(inDbz);
	auto DbzDataTemp1(inDbz);
	// 排除近端前400点
	//for (int az = 0; az < _aznum; ++az)
	//{
	//	for (int bin = 0; bin < 400; ++bin)
	//	{
	//		for (int el = 0; el < _elnum; ++el)
	//		{
	//			PdataTemp[el][az][bin] = 255;
	//		}
	//	}
	//}
	// 筛选出来强度最大值 40db
	auto BigPdata = StatisticsBigPdata(DbzDataTemp);

	// 筛选有效点分布的区域
	auto BigunNandata = StatisticsBigunNandata(DbzDataTemp);

	// 筛选出来强度大值区域（snr>15 dbz>25）,有效点分布区域
	auto FBigP = FiltePdataBigPdata(BigPdata);

	// 获取有效点数的概率分布  <20个
	auto FunNan = FiltePdataunNandata(BigunNandata);

	// 求两者交集
	auto UniteArea = GetFBigFunNanUnite(FBigP, FunNan);

	// 计算每一个点对应的高度
	auto PointHeight = CountPointHeight();

	// 计算交集区域的每一个点对应的均值 cc
	auto CcMean = CountUniteMean(UniteArea, inCc, cc_window_az, cc_window_bin);

	// 计算交集区域的每一个点对应的均值 cc
	auto CcMeanPPI = CountUniteMean(UniteArea, inCc, 1, 5);
	// 对RHI开窗统计均值
	auto CcMeanRHI = CountRHIUniteMean(inCc, 1, 5);

	// 计算交集区域的每一个点对应的均值 dbz
	auto DbzMean = CountUniteMean(UniteArea, DbzDataTemp, dbz_window_az, dbz_window_bin);

	// 删除有效点比例待删除的点
	auto ElFlagData = RemoveThreeWave(DbzDataTemp1, CcMeanPPI, UniteArea, CcMeanRHI, PointHeight);

	// 对RHI开窗统计均值
	auto RhiMean = CountRHIUniteMean(ElFlagData, 1, 5);
	// 滤除三波位
	auto Remove = RemoveThreeWaveLTY(ElFlagData, CcMean, DbzMean, PointHeight, RhiMean);
	// 在滤除三波位之后，对离散点的数据进行二次滤除 通过RHI面的离散点滤除剔除离散点
	return PointsFlag(Remove,100);
	//return Remove;
#endif /*结合版本*/
}




std::vector<std::vector<float>> BadThreeWave::StatisticsBigPdata(std::vector<std::vector<std::vector<float>>> & inDbz)
{
	std::vector<vector<float>> BigPdata(_aznum, std::vector<float>(_binnum, NanValue));
#pragma omp parallel for
	for (int az = 0; az < _aznum; ++az)
	{
		for (int bin = 0; bin < _binnum; ++bin)
		{
			int bigValue = -999;
			for (int el = 0; el < _elnum; ++el)
			{
				if (inDbz[el][az][bin] != NanValue)
				{
					bigValue = inDbz[el][az][bin] > bigValue ? inDbz[el][az][bin] : bigValue;
				}
			}
			if (bigValue != -999)
				BigPdata[az][bin] = bigValue;
		}
	}
	return BigPdata;
}

std::vector<std::vector<float>> BadThreeWave::StatisticsBigunNandata(std::vector<std::vector<std::vector<float>>>& inDbz)
{
	std::vector<std::vector<float>> unNandata(_aznum, vector<float>(_binnum, NanValue));
#pragma omp parallel for
	for (int az = 0; az < _aznum; ++az)
	{
		for (int bin = 0; bin < _binnum; ++bin)
		{
			int unNanCount = 0;
			for (int el = 0; el < _elnum; ++el)
			{
				if (inDbz[el][az][bin] != NanValue)
				{
					unNanCount++;
				}
			}
			if (unNanCount > 0)
				unNandata[az][bin] = unNanCount;
		}
	}
	return unNandata;
}

std::vector<std::vector<float>> BadThreeWave::FiltePdataBigPdata(std::vector<std::vector<float>> & BigPdata)
{
	std::vector<std::vector<float>> F_BigPdata(BigPdata);
#pragma omp parallel for
	for (int az = 0; az < _aznum; ++az)
		for (int bin = 0; bin < _binnum; ++bin)
			if (BigPdata[az][bin] < 30)
				F_BigPdata[az][bin] = NanValue;

	return F_BigPdata;
}

std::vector<std::vector<float>> BadThreeWave::FiltePdataunNandata(std::vector<std::vector<float>> & BigunNandata)
{
	int unNaN_thr = 15;
	// 筛选数据
	std::vector<std::vector<float>> F_unNandata(BigunNandata);
#pragma omp parallel for
	for (int az = 0; az < _aznum; ++az)
		for (int bin = 0; bin < _binnum; ++bin)
			if (BigunNandata[az][bin] < unNaN_thr)
				F_unNandata[az][bin] = NanValue;
	return F_unNandata;
}

std::vector<std::vector<float>> BadThreeWave::GetFBigFunNanUnite(std::vector<std::vector<float>> & FBigP, std::vector<std::vector<float>> & FunNan)
{
	std::vector<std::vector<float>> UniteArea(_aznum, std::vector<float>(_binnum, NanValue));
#pragma omp parallel for
	for (int az = 0; az < _aznum; ++az)
		for (int bin = 0; bin < _binnum; ++bin)
			if (FBigP[az][bin] != NanValue and FunNan[az][bin] != NanValue)
				UniteArea[az][bin] = 60;
	return UniteArea;
}

std::vector<std::vector<std::vector<float>>> BadThreeWave::RemoveThreeWave(std::vector<std::vector<std::vector<float>>>& inDbz,
	std::vector<std::vector<std::vector<float>>>& CcMeanPPI,
	std::vector<std::vector<float>>& UniteArea,
	std::vector<std::vector<std::vector<float>>>& CCRHIMean,
	std::vector<std::vector<std::vector<short>>>& PointHeight)
{
	auto flagdata(inDbz);
#if 1
	//根据交集计各仰角算交集区域内的有效点数 / 仰角总点数之比，然后滤除
	/*先统计各个仰角的有效点个数*/
	std::vector<int> AllConutNum(_elnum, 0);
	for (int el = 0; el < _elnum; el++)
		for (int az = 0; az < _aznum; ++az)
			for (int bin = 400; bin < _binnum; ++bin)
				if (inDbz[el][az][bin] != NanValue)
					AllConutNum[el]++;

	/*再统计各个仰角在交集区域内地的有效点个数*/
	std::vector<int> UniteConutNum(_elnum, 0);
	for (int el = 0; el < _elnum; el++)
		for (int az = 0; az < _aznum; ++az)
			for (int bin = 400; bin < _binnum; ++bin)
				if (inDbz[el][az][bin] != NanValue && UniteArea[az][bin] == 60)
					UniteConutNum[el]++;

	// 计算比率并获取起始仰角
	int beginel = -999;
	std::vector<float> ValueRatio(_elnum, 0.0f);

	for (int el = 0; el < _elnum; el++)
	{
		if (AllConutNum[el] > 0 and UniteConutNum[el] > 0)
		{
			if (UniteConutNum[el] * 1.0 / AllConutNum[el] * 1.0 > 0.7 && el >= 20)
			{
				beginel = el;
				break;
			}
		}

	}

	if (beginel != -999)
	{
		//cout << "el == " << beginel << endl;
		/*滤除三波位*/
		for (int el = beginel; el < _elnum; el++)
			for (int az = 0; az < _aznum; ++az)
				for (int bin = 400; bin < _binnum; ++bin)
					if (UniteArea[az][bin] == 60 and CcMeanPPI[el][az][bin] < _MapCcYz[PointHeight[el][az][bin]] and CCRHIMean[el][az][bin] <= _MapCcYz[PointHeight[el][az][bin]])
						flagdata[el][az][bin] = NanValue;
	}
	else
	{
		cout << "不判断存在三波位现象" << endl;
	}
#endif
	return flagdata;
}

std::vector<std::vector<std::vector<short>>> BadThreeWave::CountPointHeight()
{
	std::vector<std::vector<std::vector<short>>> PointHeight(_elnum, std::vector<std::vector<short>>(_aznum, std::vector<short>(_binnum, 0)));
#pragma omp parallel for
	for (int el = 10; el < _elnum; el++)
	{
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 1; bin < _binnum; bin++)
			{
				// 相当于仅处理零度层以下的数据
				float height = sin(_elVList[el] / 180.0 * PI) * (bin + 1) * 30.0;

				if (height > begin_height and height < end_height)
				{
					PointHeight[el][az][bin] = 1;
				}
				else if (height > end_height)
				{
					PointHeight[el][az][bin] = 2;
				}
			}
		}
	}
	return PointHeight;
}

std::vector<std::vector<std::vector<float>>> BadThreeWave::CountUniteMean(std::vector<std::vector<float>>& UniteArea, 
							const std::vector<std::vector<std::vector<float>>>& InputData,
							int azwins, int binwins)
{
	std::vector<std::vector<std::vector<float>>> MeanData(_elnum, std::vector<std::vector<float>>(_aznum, std::vector<float>(_binnum, NanValue)));
#pragma omp parallel for
	for (int el = 10; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			int minaz = az - azwins < 0 ? 0 : az - azwins;
			int maxaz = az + azwins > _aznum - 1 ? _aznum - 1 : az + azwins;
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (InputData[el][az][bin] != NanValue && UniteArea[az][bin] == 60)
				{
					/*确定边界范围*/
					int mini = bin - binwins < 0 ? 0 : bin - binwins;
					int maxi = bin + binwins > _binnum - 1 ? _binnum - 1 : bin + binwins;

					float ave_sum = 0;
					int ave_count = 0;

					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							if (InputData[el][az_index][bin_index] != NanValue)
							{
								ave_sum += InputData[el][az_index][bin_index];
								ave_count++;
							}
						}
					}
					if (ave_count > 0)
						MeanData[el][az][bin] = ave_sum / ave_count;
				}
			}
		}
	}
	return MeanData;
}


std::vector<std::vector<std::vector<float>>> BadThreeWave::CountRHIUniteMean(const std::vector<std::vector<std::vector<float>>>& InputData, 
										int elwins, int binwins)
{
	std::vector<std::vector<std::vector<float>>> MeanData(_elnum, std::vector<std::vector<float>>(_aznum, std::vector<float>(_binnum, NanValue)));
#pragma omp parallel for
	for (int az = 0; az < _aznum; ++az)
	{
		for (int el = 10; el < _elnum; ++el)
		{
			int minel = el - elwins - 1 < 0 ? 0 : el - elwins - 1;
			int maxel = el + elwins > _elnum - 1 ? _elnum - 1 : el + elwins;
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (InputData[el][az][bin] != NanValue)
				{
					/*确定边界范围*/
					int mini = bin - binwins < 0 ? 0 : bin - binwins;
					int maxi = bin + binwins > _binnum - 1 ? _binnum - 1 : bin + binwins;

					float ave_sum = 0;
					int ave_count = 0;


					for (int el_index = minel; el_index <= maxel; ++el_index)
					{
						for (int bin_index = mini; bin_index <= maxi; ++bin_index)
						{
							if (InputData[el_index][az][bin_index] != NanValue)
							{
								ave_sum += InputData[el_index][az][bin_index];
								ave_count++;
							}
						}
					}

					if (ave_count > 0)
						MeanData[el][az][bin] = ave_sum / ave_count;
				}
			}
		}
	}
	return MeanData;
}
//

std::vector<std::vector<std::vector<float>>> BadThreeWave::CountUniteMean(const std::vector<std::vector<std::vector<float>>>& InputData, int azwins, int binwins)
{
	std::vector<std::vector<std::vector<float>>> MeanData(_elnum, std::vector<std::vector<float>>(_aznum, std::vector<float>(_binnum, NanValue)));
#pragma omp parallel for
	for (int el = 10; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			int minaz = az - azwins < 0 ? 0 : az - azwins;
			int maxaz = az + azwins > _aznum - 1 ? _aznum - 1 : az + azwins;
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (InputData[el][az][bin] != NanValue)
				{
					/*确定边界范围*/
					int mini = bin - binwins < 0 ? 0 : bin - binwins;
					int maxi = bin + binwins > _binnum - 1 ? _binnum - 1 : bin + binwins;

					float ave_sum = 0;
					int ave_count = 0;


					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							if (InputData[el][az_index][bin_index] != NanValue)
							{
								ave_sum += InputData[el][az_index][bin_index];
								ave_count++;
							}
						}
					}

					if (ave_count > 0)
						MeanData[el][az][bin] = ave_sum / ave_count;
				}
			}
		}
	}
	return MeanData;
}

float BadThreeWave::CountUniteMean(const std::vector<std::vector<std::vector<float>>>& InputData, std::vector<std::vector<float>>& UniteArea, int elindex)
{
	int meanvalue = -999;
	// 统计交集区域的均值
	int countnum = 0;
	float sum = 0;
	for (int az = 0; az < _aznum; ++az)
	{
		for (int bin = 0; bin < _binnum; ++bin)
		{
			if (InputData[elindex][az][bin] != NanValue and UniteArea[az][bin] == 60)
			{
				countnum++;
				sum += InputData[elindex][az][bin];
			}
		}
	}
	if (countnum > 0)
		meanvalue = sum / countnum;
	return meanvalue;
}
//

std::vector<std::vector<std::vector<float>>> BadThreeWave::RemoveThreeWaveLTY(const std::vector<std::vector<std::vector<float>>>& InputData,
	std::vector<std::vector<std::vector<float>>>& CcMean,
	std::vector<std::vector<std::vector<float>>>& DbzMean,
	std::vector<std::vector<std::vector<short>>>& PointHeight, std::vector<std::vector<std::vector<float>>>& LTY)
{
	auto TempData(InputData);
	// 从第10层仰角开始操作
#pragma omp parallel for
	for (int el = 10; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 2; bin < _binnum - 2; ++bin)
			{
				if (CcMean[el][az][bin] != NanValue and DbzMean[el][az][bin] != NanValue)
				{
					if ((CcMean[el][az][bin] <= _MapCcYz[PointHeight[el][az][bin]] and DbzMean[el][az][bin] <= _DbzYz and LTY[el][az][bin] < 25))
					{

						/*	int minel = el - 1 < 0 ? 0 : el - 1;
							int maxel = el + 1 > _elnum - 1 ? _elnum - 1 : el + 1;*/

						int minbini = bin - 2 < 0 ? 0 : bin - 2;
						int maxbini = bin + 2 > _binnum - 1 ? _binnum - 1 : bin + 2;
						/*		for (int elindex = minel; elindex <= maxel; elindex++)*/
						for (int bini = minbini; bini <= maxbini; bini++)
							TempData[el][az][bini] = NanValue;
					}
				}
			}
		}
	}
	return TempData;
}


std::vector<std::vector<std::vector<float>>> BadThreeWave::BossRemoveThreeWave(const std::vector<std::vector<std::vector<float>>> & InputData,
	std::vector<std::vector<std::vector<float>>> & CcMean,
	std::vector<std::vector<std::vector<float>>> & DbzMean,
	std::vector<std::vector<std::vector<short>>> & PointHeight)
{
	auto TempData(InputData);
	// 从第10层仰角开始操作
#pragma omp parallel for
	for (int el = 10; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			int minaz = az - 1 < 0 ? 0 : az - 1;
			int maxaz = az + 1 > _aznum - 1 ? _aznum - 1 : az + 1;
			for (int bin = 0; bin < _binnum; ++bin)
			{
				/*确定边界范围*/
				int mini = bin - 1 < 0 ? 0 : bin - 1;
				int maxi = bin + 1 > _binnum - 1 ? _binnum - 1 : bin + 1;

				// 三维区域寻找dbz最大值
				int maxdbz = -999;
				for (int elindex = 0; elindex < el; elindex++)
				{
					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							if (InputData[elindex][az_index][bin_index] != NanValue)
							{
								maxdbz = InputData[elindex][az_index][bin_index] > maxdbz ? InputData[elindex][az_index][bin_index] : maxdbz;
							}
						}
					}
				}


				if (CcMean[el][az][bin] != NanValue and DbzMean[el][az][bin] != NanValue && maxdbz != -999)
				{
					if (InputData[el][az][bin] <= _DbzYz and CcMean[el][az][bin] <= _MapCcYz[PointHeight[el][az][bin]] and DbzMean[el][az][bin] <= _DbzYz and maxdbz > 40)
					{
						int minel = el - 1 < 0 ? 0 : el - 1;
						int maxel = el + 1 > _elnum - 1 ? _elnum - 1 : el + 1;

						int minbini = bin - 2 < 0 ? 0 : bin - 2;
						int maxbini = bin + 2 > _binnum - 1 ? _binnum - 1 : bin + 2;
						for (int elindex = minel; elindex <= maxel; elindex++)
							for (int bini = minbini; bini <= maxbini; bini++)
								TempData[elindex][az][bini] = NanValue;
					}
				}
			}
		}
	}
	return TempData;
}

std::vector<std::vector<std::vector<float>>> BadThreeWave::RHIRemoveBadData(std::vector<std::vector<std::vector<float>>>& InputData)
{
	auto TempData(InputData);
	// 从第10层仰角开始操作
#pragma omp parallel for
	for (int el = 15; el < _elnum; ++el)
	{
		int minel = el - 1 < 0 ? 0 : el - 1;
		int maxel = el + 1 > _elnum - 1 ? _elnum - 1 : el + 1;
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				/*确定边界范围*/
				int mini = bin - 11 < 0 ? 0 : bin - 11;
				int maxi = bin + 11 > _binnum - 1 ? _binnum - 11 : bin + 11;
				int countNum = 0;
				int countNumAll = 0;
				float sum = 0;
				for (int elindex = 0; elindex < el; ++elindex)
				{
					for (int bin_index = mini; bin_index <= maxi; ++bin_index)
					{
						countNumAll++;
						if (InputData[elindex][az][bin_index] != NanValue)
						{
							countNum++;
							sum += InputData[elindex][az][bin_index];
						}
					}
				}
				if (countNum > 0 and countNumAll > 0)
				{
					if (countNum * 1.0 / countNumAll * 1.0 < 0.5 and sum / countNum * 1.0 < 30)
					{
						TempData[el][az][bin] = NanValue;
					}
				}
			}
		}
	}
	return TempData;
}

int BadThreeWave::RemoveTUniteMean(
	const std::vector<std::vector<std::vector<float>>>& InputData,
	const std::vector<std::vector<std::vector<float>>>& InputData1,
	std::vector<std::vector<float>>& UniteArea, std::vector<std::vector<std::vector<float>>>& FlagData)
{
	auto TempData(InputData);
	// 从第10层仰角开始操作
#pragma omp parallel for
	for (int el = 10; el < _elnum; el++)
	{
		short DbzMean = CountUniteMean(InputData, UniteArea, el);
		short CcMean = CountUniteMean(InputData1, UniteArea, el);
		if (DbzMean != -999 && CcMean != -999)
		{
			if (CcMean <= 0.92 and DbzMean < 25)
			{
				for (int az = 0; az < _aznum; az++)
				{
					for (int bin = 0; bin < _binnum; bin++)
					{
						// 统计交集区域的cc均值
						if (UniteArea[az][bin] == 60)
						{
							FlagData[el][az][bin] = 1;
						}
					}
				}
			}
		}

	}
	return 0;
}
//
//TODO：存在问题，手搓一个函数试试
std::vector<std::vector<std::vector<float>>> BadThreeWave::PointsFlag(std::vector<std::vector<std::vector<float>>>& inData, int discrtArea)
{
	auto FlagPointvector(inData);
//#pragma omp parallel for 
	for (int i = 0; i < _aznum; ++i)
	{
		cv::Mat src(_elnum, _binnum, CV_8UC1);
		unsigned char* ptmp = NULL;
		for (int j = 10; j < _elnum; j++)
		{
			ptmp = src.ptr<uchar>(j);
			for (int k = 0; k < _binnum; k++)
			{
				if (inData[j][i][k] != NanValue) { ptmp[k] = 255; }
				else { ptmp[k] = 0; }
			}
		}
		cv::threshold(src, src, 128, 255, CV_THRESH_BINARY_INV);
		SmallRegionPoints(src, src, discrtArea, 0, 1);
		ptmp = NULL;
		for (int j = 10; j < _elnum; j++)
		{
			ptmp = src.ptr<uchar>(j);
			for (int k = 0; k < _binnum; k++)
			{
				if (ptmp[k] == 255) { FlagPointvector[j][i][k] = NanValue; }
			}
		}
	}
	return FlagPointvector;
}
std::vector<std::vector<std::vector<float>>> BadThreeWave::PointsFlag(std::vector<std::vector<std::vector<float>>>& inData)
{
	auto TempData(inData);
	for (int az = 0; az < _aznum; ++az)
	{
		for (int el = 15; el < _elnum; ++el)
		{
			int minel = el - 2 < 0 ? 0 : el - 2;
			int maxel = el + 2 > _elnum - 1 ? _elnum - 1 : el + 2;
		
			for (int bin = 0; bin < _binnum; ++bin)
			{
				/*确定边界范围*/
				int mini = bin - 11 < 0 ? 0 : bin - 11;
				int maxi = bin + 11 > _binnum - 1 ? _binnum - 11 : bin + 11;
				int countNum = 0;
				int countNumAll = 0;
				for (int elindex = 0; elindex < el; ++elindex)
				{
					for (int bin_index = mini; bin_index <= maxi; ++bin_index)
					{
						countNumAll++;
						if (inData[elindex][az][bin_index] != NanValue)
						{
							countNum++;
						}
					}
				}
				if (countNum > 0 and countNumAll > 0)
				{
					if (countNum * 1.0 / countNumAll * 1.0 < 0.5)
					{
						TempData[el][az][bin] = NanValue;
					}
				}
			}
		}
	}
	return TempData;
}



//// 对该层仰角进行离散点标记300点
//
//
//
void BadThreeWave::SmallRegionPoints(cv::Mat& Src, cv::Mat& Dst, int AreaLimit, int CheckMode, int NeihborMode)
{
	int RemoveCount = 0;
	//新建一幅标签图像初始化为0像素点，为了记录每个像素点检验状态的标签，0代表未检查，1代表正在检查,2代表检查不合格（需要反转颜色），3代表检查合格或不需检查   
	//初始化的图像全部为0，未检查  
	cv::Mat PointLabel = cv::Mat::zeros(Src.size(), CV_8UC1);
	if (CheckMode == 1)//去除小连通区域的白色点  
	{
		//cout << "去除小连通域.";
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
		//cout << "去除孔洞";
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


	std::vector<cv::Point2i>NeihborPos;//将邻域压进容器  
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
	else int a = 0;//cout << "Neighbor mode: 4邻域." << endl;

	int NeihborCount = 4 + 4 * NeihborMode;
	int CurrX = 0, CurrY = 0;
	//开始检测  
	for (int i = 0; i < Src.rows; i++)
	{
		for (int j = 0; j < Src.cols; j++)
		{
			if (PointLabel.at<uchar>(i, j) == 0)//标签图像像素点为0，表示还未检查的不合格点  
			{   //开始检查  
				std::vector<cv::Point2i>GrowBuffer;//记录检查像素点的个数  
				GrowBuffer.push_back(cv::Point2i(j, i));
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
								GrowBuffer.push_back(cv::Point2i(CurrX, CurrY));  //邻域点加入buffer    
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
	CheckMode = 255 * (1 - CheckMode);

	//开始反转面积过小的区域    
	for (int i = 0; i < Src.rows; ++i)
	{
		for (int j = 0; j < Src.cols; ++j)
		{
			if (PointLabel.at<uchar>(i, j) == 2)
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



