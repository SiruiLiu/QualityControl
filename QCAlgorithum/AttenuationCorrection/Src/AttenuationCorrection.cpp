#include "AttenuationCorrection.h"
#include "../Config/AttenuationCorrectionConfig.h"

std::vector<std::vector<std::vector<float>>> AttenuationCorrection::CalculatePIA(
	const std::vector<std::vector<std::vector<float>>>& inDbz)
{

	//三维PIA数据和二维PIA累加数据
	/*PIA: Propagation Index Accuracy传播指数精度。*/
	std::vector<std::vector<std::vector<float>>> PiaList(_elnum, std::vector<std::vector<float>>(_aznum, std::vector<float>(_binnum, 0)));
	std::vector<std::vector<float>> accumulatePIA(_elnum, std::vector<float>(_aznum, 0));

#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				float PIA{};
				float Zi{};

				if (bin == 0)
				{
					accumulatePIA[el][az] = 0;
				}
				if (inDbz[el][az][bin] != NanValue)
				{
					Zi = std::pow(10, (inDbz[el][az][bin] + accumulatePIA[el][az])/ 10.0);//降DBZ还原成Z
					PIA = _attC * 2 * 0.03 * std::pow(Zi, _attD);//计算当前点的衰减量
					accumulatePIA[el][az] += PIA;
					if (accumulatePIA[el][az] > _PiaLimit)
					{
						accumulatePIA[el][az] = _PiaLimit;
					}
					PiaList[el][az][bin] = accumulatePIA[el][az];
				}
			}
		}
	}

	return PiaList;
}


void AttenuationCorrection::PIASmoothProcess(const std::vector<std::vector<std::vector<float>>>& inDbz,
	std::vector<std::vector<std::vector<float>>>& piaList)
{
	std::vector<std::vector<std::vector<float>>> piaCopy(piaList);
	//PIA的三维平滑
#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (inDbz[el][az][bin] != NanValue)
				{
					//平滑开窗
					int oUP;
					int oDW;
					//动态窗口，距离雷达越远径向开窗越大，最小为5
					if (bin * 0.0255 > 5)
					{
						oUP = std::min(_binnum, int(bin * 1.0255));
						oDW = std::max(0, int(bin * 0.9875));
					}
					else
					{
						oUP = std::min(_binnum, bin + 5);
						oDW = std::max(0, bin - 5);
					}
					/*仰角开窗1，方位角开窗2*/
					int mUP = std::min(_elnum, el + 1);
					int mDW = std::max(0, el - 1);


					int eff_point_dbz = 0;//有效点数量
					float sum_pia = 0;//pia之和
					for (int m = mDW; m < mUP; m++)
					{
						for (int n = az - 2; n < az + 2; n++)
						{
							int nTemp = (n + _aznum) % _aznum;
							for (int o = oDW; o < oUP; o++)
							{
								if (inDbz[m][nTemp][o] != NanValue)
								{
									sum_pia += piaCopy[m][nTemp][o];
									eff_point_dbz++;
								}
							}
						}
					}
					if (eff_point_dbz > 0)
					{
						piaList[el][az][bin] = sum_pia / eff_point_dbz;
					}
				}
			}
		}
	}
}

void AttenuationCorrection::AddAttenuationToDbz(std::vector<std::vector<std::vector<float>>>& inDbz,
	std::vector<std::vector<std::vector<float>>>& piaList)
{
#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				auto & currentDbz = inDbz[el][az][bin];
				if (currentDbz != NanValue && currentDbz < _DbzLimit)
				{
					//short limit = _DbzLimit;
					float & piaValue = piaList[el][az][bin];
					currentDbz = (currentDbz + piaValue > _DbzLimit) ? _DbzLimit : currentDbz + piaValue;
				}
			}
		}
	}

}

void AttenuationCorrection::Impl_AttCorrectionByKdp(json QcJson,std::vector<std::vector<std::vector<float>>>& inDbz,
	std::vector<std::vector<std::vector<float>>>& inZdr,
	std::vector<std::vector<std::vector<float>>>& inKdp)
{
	//维度统计
	_elnum = inDbz.size();
	_aznum = inDbz[0].size();
	_binnum = inDbz[0][0].size();
	//dbz、kdp的分级表格 按要求衰减系数 * 2.0/3.0

	//TODO：提出在外部参数
	/*vector<vector<float>>  aList =
	{
		{ 0.3,0.286,0.27,0.223,0.191 },
		{ 0.3,  0.305,0.26,0.231, 0.226 },
		{ 0.3,0.29,0.251,0.235,0.225 },
		{ 0.311,0.258,0.246,0.231,0.22 }
	};*/


	vector<vector<float>> aList = QcJson["AttParam"].get<vector<vector<float>>>();


	float DbzPiaLimit = QcJson["DbzAttParam"]["DbzPiaLimit"];
	float DbzLimt = QcJson["DbzAttParam"]["DbzLimt"];

	float ZdrPiaLimit = QcJson["ZdrAttParam"]["ZdrPiaLimit"];
	float ZdrAttR = QcJson["ZdrAttParam"]["ZdrAttR"];
	float ZdrAttD = QcJson["ZdrAttParam"]["ZdrAttD"];

	float** Ahr = new float* [_elnum];
	float** Adpr = new float* [_elnum];
	for (int el = 0; el < _elnum; el++)
	{
		Ahr[el] = new float[_aznum];
		Adpr[el] = new float[_aznum];
		for (int az = 0; az < _aznum; az++)
		{
			Ahr[el][az] = 0;
			Adpr[el][az] = 0;
		}
	}
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (inDbz[el][az][bin] != NanValue && inKdp[el][az][bin] != NanValue)
				{
					if (inKdp[el][az][bin] != NanValue)
					{
						//根据dbz和kdp的大小确定衰减率并参与当前点ahr的计算
						int dbzRank = inDbz[el][az][bin] / 15.0;
						if (dbzRank > 3)
						{
							dbzRank = 3;
						}
						else if (dbzRank < 0)
						{
							dbzRank = 0;
						}
						int kdpRank = inKdp[el][az][bin] / 1.5;
						if (kdpRank > 4)
						{
							kdpRank = 4;
						}
						else if (kdpRank < 0)
						{
							kdpRank = 0;
						}
						//对Ahr进行累加
						if (aList[dbzRank][kdpRank] * inKdp[el][az][bin]  > 0)
						{
							Ahr[el][az] += aList[dbzRank][kdpRank] * inKdp[el][az][bin];
							Adpr[el][az] += ZdrAttR * pow(aList[dbzRank][kdpRank] * inKdp[el][az][bin], ZdrAttD);
						}
					}
					//将衰减量加到dbz和zdr上
					if (2 * 0.03 * Ahr[el][az] >= DbzPiaLimit)
					{
						inDbz[el][az][bin] += DbzPiaLimit;//TODO: 提取19
					}
					else if (2 * 0.03 * Ahr[el][az] < DbzPiaLimit)
					{
						inDbz[el][az][bin] += 2.0 * 0.03 * Ahr[el][az];
					}
					if (inDbz[el][az][bin] > DbzLimt)
						inDbz[el][az][bin] = DbzLimt;

					if (inZdr[el][az][bin] != NanValue)
					{
						//float Adp = ZdrAttR * pow(Ahr[el][az], ZdrAttD);
						float Adp = Adpr[el][az];
						if (2 * 0.03 * Adp >= ZdrPiaLimit)//TODO: 提取1.2
						{
							inZdr[el][az][bin] += ZdrPiaLimit;
						}
						else
						{
							inZdr[el][az][bin] += 2 * 0.03 * Adp;
					/*		cout << 2 * 0.03 * Adp << endl;*/
						}
					}
				}

			}
		}

	}
	for (int el = 0; el < _elnum; el++)
	{
		delete[] Ahr[el];
	}
	delete[] Ahr;
}




void AttenuationCorrection::Impl_DbzAttCorrection(std::vector<std::vector<std::vector<float>>>& inDbz)
{
	//维度计算
	_elnum = inDbz.size();
	_aznum = inDbz[0].size();
	_binnum = inDbz[0][0].size();

	/*Step1: 计算PIA衰减量*/
	std::vector<std::vector<std::vector<float>>> piaList = CalculatePIA(inDbz);
	PIASmoothProcess(inDbz, piaList);
	/*Step3: 将平滑后的每个点的衰减量加到反射率上*/
	AddAttenuationToDbz(inDbz, piaList);
}