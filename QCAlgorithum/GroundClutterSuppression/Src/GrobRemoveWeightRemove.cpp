#include "GrobRemoveWeightRemove.h"
GrobRemove::GrobRemove()
{
	cout << "开始进行地物滤除" << endl;
}

#if 0
/////////////////////////////////////////////////////////////////
/////////////权重滤除////////////////////////////////////////////
/////////////////////////////////////////////////////////////////

/*新版命名格式处理*/
vector<vector<vector<float>>> GrobRemove::WeightRemove(vector<vector<vector<float>>>& inDbz, vector<vector<vector<float>>>& inVel,const vector<float> &Azlist)
{
	//数据的三个维度
	int iEl = inDbz.size();
	int iAz = inDbz[0].size();
	int iRange = inDbz[0][0].size();
	vector<vector<vector<short>>> quanzhong(iEl, vector<vector<short>>(iAz, vector<short>(iRange, 0)));//权重三维数组
	//模板文件读取//////////////////////////////////////////////////////
	FILE* sampleIn = fopen(WeightRmove.samplePath.c_str(), "rb");
	unsigned char* sampleDbz = new unsigned char[iEl * 360 * iRange];//模板强度（一维数组指针）
	fread(sampleDbz, iEl * 360 * iRange * sizeof(unsigned char), 1, sampleIn);
	fclose(sampleIn);
	sampleIn = nullptr;
	//一维转三维数组
	vector<vector<vector<short>>> sample_dbzV(iEl, vector<vector<short>>(360, vector<short>(iRange, 255)));
	for (int i = 0; i < iEl; i++)
	{
		for (int j = 0; j < 360; j++)
		{
			for (int k = 0; k < iRange; k++)
			{
				size_t index = i * 360 * iRange + j * iRange + k;
				sample_dbzV[i][j][k] = *(sampleDbz + index);
			}
		}
	}
	cout << "模板文件读取完成	" << endl;
	cout << "=======================================" << endl;

#pragma omp parallel for
	for (int j = 0; j < iAz; j++)
	{
		for (int i = 0; i < iEl; i++)
		{
			for (int k = 0; k < iRange; k++)
			{
				//地物模板
				if (inDbz[i][j][k] != 255)
				{
					//确定模板窗口大小（二维）
					int sampleRange = 5;
					int oUP = k + sampleRange > iRange ? iRange : k + sampleRange;
					int oDW = k - sampleRange < 0 ? 0 : k - sampleRange;
					sampleRange = 1;
					int mUP = i + sampleRange > iEl ? iEl : i + sampleRange;
					int mDW = i - sampleRange < 0 ? 0 : i - sampleRange;
					vector<int> dbz_ratio;
					int arr_count = 0;
					int sample_count = 0;
					int arrBoth = 0;
					int sampleBoth = 0;
					for (int n = j - 1; n < j + 1; n++)
					{
						int nTemp = n;
						if (n >= iAz)
						{
							nTemp = n - iAz;
						}
						if (n < 0)
						{
							nTemp = n + iAz;
						}
						int azTemp = Azlist[nTemp] + 0.5;

						if (azTemp >= 360)
						{
							azTemp -= 360;
						}
						for (int o = oDW; o < oUP; o++)
						{
							//统计当前数据强度与模板中对应位置强度的差值
							if (inDbz[i][nTemp][o] != 255)
							{
								arr_count++;
								if (sample_dbzV[i][azTemp][o] != 0)
								{
									dbz_ratio.push_back(abs(inDbz[i][nTemp][o] - sample_dbzV[i][azTemp][o]));
								}
								else if (sample_dbzV[i][azTemp][o] == 0)
								{
									dbz_ratio.push_back(inDbz[i][nTemp][o]);
								}
							}
							if (sample_dbzV[i][azTemp][o] != 0)
							{
								sample_count++;
							}
							arrBoth++;
							sampleBoth++;
						}
					}
					if (int(dbz_ratio.size()) > 0)
					{
						//对于前三层仰角或强度大于70的数据不进行处理
						if (inDbz[i][j][k] < 70 && i > 2)
						{
							sort(dbz_ratio.begin(), dbz_ratio.end());//对模板差值数据进行排序
							//////////////////////////////////////////////////////////////////////////////////////////
							//权重第一部分：模板强度差
							//将差值数组的中值与给定阈值进行判断，确定权重值
							/////////////////////////////////////////////////////////////////////////////////////////////
							if (dbz_ratio[int(dbz_ratio.size()) / 2] < WeightRmove.sampleDifferMedianThreshold1)
							{

								quanzhong[i][j][k] += WeightRmove.sampleDifferMedianWeight1;
							}
							else if (dbz_ratio[int(dbz_ratio.size() / 2)] < WeightRmove.sampleDifferMedianThreshold2)
							{

								quanzhong[i][j][k] += WeightRmove.sampleDifferMedianWeight2;
							}
						}
					}
					//计算当前数据与地物模板中对应位置窗口内的有效点比例
					float arr_ratio = arr_count * 1.0 / arrBoth;
					float nar_ratio = sample_count * 1.0 / sampleBoth;
					if (arr_ratio > 0)
					{
						if (inDbz[i][j][k] < 70 && i > 2)
						{
							//////////////////////////////////////////////////////////////////////////////////////////
							//权重第二部分：模板有效点比例差
							//计算当前数据与模板对应窗口的有效点比例差，与给定阈值进行判断，确定权重值
							///////////////////////////////////////////////////////////////////////////////////////////
							if (abs(arr_ratio - nar_ratio) < WeightRmove.sampleRatioDifferThreshold1)
							{
								quanzhong[i][j][k] += WeightRmove.sampleRatioDifferWeight1;
							}
							else if (abs(arr_ratio - nar_ratio) < WeightRmove.sampleRatioDifferThreshold2)
							{
								quanzhong[i][j][k] += WeightRmove.sampleRatioDifferWeight2;
							}
						}
					}
					dbz_ratio.clear();
				}
			}
		}
	}


	cout << "模板权重计算完成	" << endl;
	cout << "=======================================" << endl;

	float* sumVein = new float[iEl * 360 * iRange];//反射率纹理之和
	short* sumVel = new short[iEl * 360 * iRange];//速度之和
	unsigned char* sumNum = new unsigned char[iEl * 360 * iRange];//点数和
	for (int i = 0; i < iEl * 360 * iRange; i++)
	{
		sumVein[i] = 0;
		sumVel[i] = 0;
		sumNum[i] = 0;
	}
	float* nowVein = new float[iEl * iAz * iRange];//当前数据的反射率纹理
	signed char* nowVel = new signed char[iEl * iAz * iRange];//当前数据的速度
	for (int i = 0; i < iEl * iAz * iRange; i++)
	{
		nowVein[i] = 0;
		nowVel[i] = 0;
	}
	fstream _veinFile;//打开缓存反射率纹理数据
	_veinFile.open(WeightRmove.veinPath, ios::in);
	//没有temp创建初始数组
	if (!_veinFile)
	{
		cout << "没有找到缓存的平均数据，开始积累" << endl;
		cout << "=======================================" << endl;
	}
	//找到temp判断时间后读入
	else
	{
		//读取缓存文件
		FILE* narMean = fopen(WeightRmove.veinPath.c_str(), "rb");
		char* tempTime = new char[16];
		fread(tempTime, 16, 1, narMean);
		string temp_time = tempTime;
		delete[] tempTime;
		tempTime = nullptr;
		/*	vector<string> timeStamp;
			SplitString(dataProperty.inPath, timeStamp, "\\");*/
			//判断当前时刻与缓存文件的时间之差是否与给定的时间间隔阈值相等
		if (calc_date(dataProperty.timestamp, -dataProperty.veinInterval) == temp_time.substr(0, 16))
		{
			cout << "缓存文件时间匹配成功" << endl;
			cout << "=======================================" << endl;
			fread(sumVein, iEl * 360 * iRange * sizeof(float), 1, narMean);
			fread(sumVel, iEl * 360 * iRange * sizeof(short), 1, narMean);
			fread(sumNum, iEl * 360 * iRange * sizeof(unsigned char), 1, narMean);
		}
		else
		{
			cout << "缓存文件已超时，重新开始平均纹理的积累" << endl;
			cout << "=======================================" << endl;
		}
		fclose(narMean);
		narMean = nullptr;
	}


	cout << "缓存文件读取完成	" << endl;
	cout << "=======================================" << endl;


	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//计算当前时刻的反射率纹理并将其加入平均数据中////////////////////////////////////////////////////////////////////////++++++++++++++++++++++++++++++++++++++++++++++
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#pragma omp parallel for 
	for (int j = 0; j < iAz; j++)
	{
		int azTemp = Azlist[j];
		for (int i = 0; i < iEl; i++)
		{
			for (int k = 0; k < iRange; k++)
			{
				size_t index = i * iAz * iRange + j * iRange + k;
				size_t sumIndex = i * 360 * iRange + azTemp * iRange + k;
				if (inDbz[i][j][k] != 255)
				{
					//确定径向窗口
					int oUP = k + WeightRmove.veinRange > iRange ? iRange : k + WeightRmove.veinRange;
					int oDW = k - WeightRmove.veinRange < 0 ? 0 : k - WeightRmove.veinRange;
					float veinSum = 0;
					vector<int>stdMeanList;
					//开窗统计反射率纹理（1 * 3 * 37内数据的标准差）
					float sum_std = 0;
					float sum_std_2 = 0;
					int count = 0;
					for (int n = j - 1; n < j + 1; n++)
					{
						//方位角开窗，处理边界问题
						int nTemp = n;
						if (n >= iAz)
						{
							nTemp = n - iAz;
						}
						else if (n < 0)
						{
							nTemp = n + iAz;
						}

						for (int o = oDW; o < oUP; o++)
						{
							if (inDbz[i][nTemp][o] != 255)
							{
								//计算反射率总和和反射率平方的总和
								count++;
								sum_std += inDbz[i][nTemp][o];
								sum_std_2 += inDbz[i][nTemp][o] * inDbz[i][nTemp][o];
								//stdMeanList.push_back(inDbz[i][nTemp][o]);
							}
						}
					}
					if (count > 0)
					{

						//计算标准差
						veinSum = sqrt(sum_std_2 * 1.0 / count - pow(sum_std * 1.0 / count, 2));

						if (std::isnan(veinSum)) veinSum = 0;

						sum_std_2 = 0.0;
						sum_std = 0.0;
						count = 0;
						//将当前时刻的反射率纹理和速度加入到缓存文件的总和中
						sumVein[sumIndex] += veinSum;
						sumVel[sumIndex] += inVel[i][j][k];
						sumNum[sumIndex] += 1;
						nowVein[index] = veinSum;
						nowVel[index] = inVel[i][j][k];
						//////////////////////////////////////////////////////////////////////////////////////////
						//权重第三部分：当前时刻的反射率纹理
						//判断当前时刻的反射率纹理与给定的阈值，确定权重值
						///////////////////////////////////////////////////////////////////////////////////////////
						if (veinSum > WeightRmove.veinThreshold3)
						{
							quanzhong[i][j][k] += WeightRmove.veinWeight3;
						}
						else if (veinSum > WeightRmove.veinThreshold2)
						{
							quanzhong[i][j][k] += WeightRmove.veinWeight2;
						}
						else if (veinSum > WeightRmove.veinThreshold1)
						{
							quanzhong[i][j][k] += WeightRmove.veinWeight1;
						}
						stdMeanList.clear();
					}
				}
			}
		}
	}

	cout << "当前反射率纹理权重计算完成		" << endl;
	cout << "=======================================" << endl;



	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//若找到5分钟前的数据，读入并在平均数据中将其删除////////////////////////////////////////////////////////////////////////-------------------------------------------------
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	vector<string> timeStamp;
	SplitString(dataProperty.inPath, timeStamp, "\\");
	string filePrev = calc_date(dataProperty.timestamp, -WeightRmove.veinTime);//根据传入的缓存间隔（5分钟），计算5分钟之前的时间
	string preFile;
	for (int i = 0; i < timeStamp.size() - 1; i++)
	{
		preFile += timeStamp[i];
		preFile += "\\";
	}
	//根据算出的时间，拼凑成之前时刻缓存文件的路径
	preFile = preFile + filePrev + ".temp";
	fstream _prefile;
	_prefile.open(preFile.c_str(), ios::in);
	if (!_prefile)
	{
		cout << "没有之前时刻的缓存数据，暂不进行删除" << endl;
		cout << "=======================================" << endl;
	}
	else
	{
		cout << "获取到之前时刻的缓存数据，将其在平均数据中删除" << endl;
		cout << "=======================================" << endl;
		FILE* preIn = fopen(preFile.c_str(), "rb");//打开之前时刻的缓存数据
		int preAz;
		fread(&preAz, sizeof(int), 1, preIn);
		float* preAzv = new float[preAz];
		fread(preAzv, preAz * sizeof(float), 1, preIn);
		float* pre_vein = new float[iEl * preAz * iRange];
		signed char* pre_vel = new signed char[iEl * preAz * iRange];
		fread(pre_vein, iEl * preAz * iRange * sizeof(float), 1, preIn);
		fread(pre_vel, iEl * preAz * iRange * sizeof(signed char), 1, preIn);
#pragma omp parallel for 
		for (int j = 0; j < preAz; j++)
		{
			for (int i = 0; i < iEl; i++)
			{
				for (int k = 0; k < iRange; k++)
				{
					int azTemp = preAzv[j];
					size_t index = i * preAz * iRange + j * iRange + k;
					size_t sumIndex = i * 360 * iRange + azTemp * iRange + k;
					if (pre_vein[index] != 0)
					{
						//将之前时刻的反射率纹理和速度从缓存文件中的总纹理和总速度中减去
						sumVein[sumIndex] -= pre_vein[index];
						sumVel[sumIndex] -= pre_vel[index];
						sumNum[sumIndex] -= 1;
					}
				}
			}
		}
		delete[]preAzv;
		preAzv = nullptr;
		delete[]pre_vein;
		pre_vein = nullptr;
		delete[]pre_vel;
		pre_vel = nullptr;
		fclose(preIn);
	}
	_prefile.close();
	remove(preFile.c_str());
	///////////////////////////////////////////////////////////////////////////////////////////////////
	//计算平均反射率纹理与平均速度，加入权重//////////////////////////////////
	/////////////////////////////////////////////////////////////////////////////////////////////////

#pragma omp parallel for 
	for (int j = 0; j < iAz; j++)
	{
		int jLeft = Azlist[j] >= 360 ? Azlist[j] - 360 : Azlist[j];
		int jRight = Azlist[j] + 1 >= 360 ? Azlist[j] + 1 - 360 : Azlist[j] + 1;
		for (int i = 0; i < iEl; i++)
		{
			for (int k = 0; k < iRange; k++)
			{
				if (inDbz[i][j][k] != 255)
				{
					//平均反射率纹理
					size_t sumIndex1 = i * 360 * iRange + jLeft * iRange + k;
					size_t sumIndex2 = i * 360 * iRange + jRight * iRange + k;
					float stdMean = (sumVein[sumIndex1] + sumVein[sumIndex2]) / (sumNum[sumIndex1] + sumNum[sumIndex2]);
					//////////////////////////////////////////////////////////////////////////////////////////
					//权重第四部分：平均反射率纹理
					//判断平均反射率纹理与给定的阈值，确定权重值
					///////////////////////////////////////////////////////////////////////////////////////////
					if (stdMean > WeightRmove.veinMeanThreshold4)
					{
						quanzhong[i][j][k] += WeightRmove.veinMeanWeight4;
					}
					else if (stdMean > WeightRmove.veinMeanThreshold3)
					{
						quanzhong[i][j][k] += WeightRmove.veinMeanWeight3;
					}
					else if (stdMean > WeightRmove.veinMeanThreshold2)
					{
						quanzhong[i][j][k] += WeightRmove.veinMeanWeight2;
					}
					else if (stdMean > WeightRmove.veinMeanThreshold1)
					{
						quanzhong[i][j][k] += WeightRmove.veinMeanWeight1;
					}
					//////////////////////////////////////////////////////////////////////////////////////////
					//权重第五部分：平均速度
					//判断平均速度与给定的阈值，确定权重值
					///////////////////////////////////////////////////////////////////////////////////////////
					if (sumNum[sumIndex1] + sumNum[sumIndex2] > 0)
					{
						float velMean = (sumVel[sumIndex1] + sumVel[sumIndex2]) / (sumNum[sumIndex1] + sumNum[sumIndex2]);
						if (abs(velMean) < WeightRmove.velMeanThreshold)
						{
							quanzhong[i][j][k] += WeightRmove.velMeanWeight / 2;
						}
					}
				}
			}
		}
	}
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//生成完善好的temp文件/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	const char* outTime = const_cast<char*>((dataProperty.timestamp + "00").c_str());
	FILE* outTemp;
	outTemp = fopen(WeightRmove.veinPath.c_str(), "wb+");

	//将更新后的总纹理和总速度写出到vein.temp中
	fwrite(outTime, 16, 1, outTemp);
	fwrite(sumVein, sizeof(float), iEl * 360 * iRange, outTemp);
	fwrite(sumVel, sizeof(short), iEl * 360 * iRange, outTemp);
	fwrite(sumNum, sizeof(unsigned char), iEl * 360 * iRange, outTemp);
	fclose(outTemp);
	outTemp = nullptr;
	cout << "vein.temp文件已生成" << endl;
	cout << "=======================================" << endl;
	////////////////////////////
	//写出当前时刻的temp文件
	//////////////////////////
	string nowFile;
	for (int i = 0; i < timeStamp.size() - 1; i++)
	{
		nowFile += timeStamp[i];
		nowFile += "\\";
	}
	//nowFile = nowFile + timeStamp[timeStamp.size() - 1].substr(0, 16) + ".temp";
	nowFile = nowFile + dataProperty.timestamp + "00" + ".temp";
	FILE* nowTemp;
	nowTemp = fopen(nowFile.c_str(), "wb+");
	//将当前时刻的反射率纹理和速度生成一个temp文件，供5分钟以后删除使用
	fwrite(&iAz, sizeof(int), 1, nowTemp);
	float* azOut = new float[iAz];
	for (int j = 0; j < iAz; j++)
	{
		azOut[j] = Azlist[j];

	}
	fwrite(azOut, sizeof(float), iAz, nowTemp);
	fwrite(nowVein, sizeof(float), iEl * iAz * iRange, nowTemp);
	fwrite(nowVel, sizeof(signed char), iEl * iAz * iRange, nowTemp);
	fclose(nowTemp);
	nowTemp = nullptr;
	delete[]nowVein;
	nowVein = nullptr;
	delete[]nowVel;
	nowVel = nullptr;
	/////////////////////////////////////////////////////////////////////////////////////////////////
	//多因子连通域加入权重////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////
#pragma omp parallel for
	for (int j = 0; j < iAz; j++)
	{
		int count1 = 0;//地物滤除连续性参数
		int dbz_max = 999;//强度最大值
		int dbz_maxIndex = 0;//强度最大索引
		for (int k = 0; k < iRange; k++)
		{
			//找出前6个仰角中强度最大值以及所在位置============================
			int temp[6] = { 0,0,0,0,0,0 };
			int dbzMax;
			vector<int> dbz;
			for (int i = 0; i < 6; i++)
			{
				if (i < iEl)
				{
					if (inDbz[i][j][k] < 255) {
						temp[i] = inDbz[i][j][k];
					}
					else {
						temp[i] = 0;
					}
				}
			}
			dbzMax = Max(temp, 6);
			//地物判断
			float grad = WeightRmove.Grob_gradThreshold;
			if (WeightRmove.Grob_gradThreshold < -4) {
				grad = WeightRmove.Grob_gradThreshold * 1.0 / 10;
			}
			//若前六个仰角的最大值位于前三个仰角中，则继续处理
			if (dbzMax < 3)
			{
				int label = 0;
				for (int i = 0; i < iEl; i++)
				{
					if (count1 > WeightRmove.Grob_continThreshold)
					{
						dbz_maxIndex = i;
						label = 1;
						break;
					}
					if (abs(inVel[i][j][k]) <= WeightRmove.Grob_velThreshold && inDbz[i][j][k] > WeightRmove.Grob_dbzThreshold)
					{
						count1 = 0;
					}
					else
					{
						count1++;
					}
				}
				count1 = 0;
				if (label == 0)
				{
					dbz_maxIndex = iEl;
				}
				for (int i = 0; i < dbz_maxIndex; i++)
				{
					//////////////////////////////////////////////////////////////////////////////////////////
					//权重第六部分：连通域
					//找出等距离线上从地面向上的连通域，给予权重值
					///////////////////////////////////////////////////////////////////////////////////////////
					if (i < 3 && abs(inVel[i][j][k]) < WeightRmove.velMeanThreshold)// && meanDiffer >= 3)
					{
						quanzhong[i][j][k] += WeightRmove.dyzWeight;
					}
				}
				dbz_max = 999;
				dbz_maxIndex = 0;
			}
		}
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////
	//当前时刻的强度梯度和速度参与权重计算//////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////////////////////////////////////
#pragma omp parallel for
	for (int j = 0; j < iAz; j++)
	{
		for (int i = 0; i < iEl; i++)
		{
			for (int k = 0; k < iRange; k++)
			{
				//此时刻的强度梯度
				if (inDbz[i][j][k] != 255)
				{
					if (i < 16 && i < iEl - 2)
					{
						int oUP = k + WeightRmove.veinRange > iRange ? iRange : k + WeightRmove.veinRange;
						int oDW = k - WeightRmove.veinRange < 0 ? 0 : k - WeightRmove.veinRange;
						vector<unsigned char>gradDbz1;
						vector<unsigned char>gradDbz2;
						//当前点与上面第二层仰角得等距离点分别进行二维开窗，计算平均强度的差值
						for (int n = j - 1; n < j + 1; n++)
						{
							int nTemp = n;
							if (n >= iAz)
							{
								nTemp = n - iAz;
							}
							else if (n < 0)
							{
								nTemp = n + iAz;
							}
							if (n != nTemp && dataProperty.ScanType == 4)
							{
								continue;
							}
							for (int o = oDW; o < oUP; o++)
							{
								if (inDbz[i][nTemp][o] != 255)
								{
									gradDbz1.push_back(inDbz[i][nTemp][o]);
								}
								if (inDbz[i + 2][nTemp][o] != 255)
								{
									gradDbz2.push_back(inDbz[i + 2][nTemp][o]);
								}
							}
						}
						float dbzMean1 = 0;
						float dbzMean2 = 0;;
						if (int(gradDbz1.size()) > 0 && int(gradDbz2.size()) > 0)
						{
							dbzMean1 = accumulate(gradDbz1.begin(), gradDbz1.end(), 0) / int(gradDbz1.size());
							gradDbz1.clear();
							dbzMean2 = accumulate(gradDbz2.begin(), gradDbz2.end(), 0) / int(gradDbz2.size());
							gradDbz2.clear();
						}
						//平均差值除以仰角差，得到梯度
						float gradient = abs((dbzMean1 - dbzMean2) / (dataProperty.elV[i + 2] - dataProperty.elV[i]));
						//////////////////////////////////////////////////////////////////////////////////////////
						//权重第七部分：梯度值
						//判断当前点的梯度值与给定的阈值，确定权重值
						///////////////////////////////////////////////////////////////////////////////////////////
						if (gradient > WeightRmove.gradThreshold3)
						{
							quanzhong[i][j][k] += WeightRmove.gradWeight3;
						}
						else if (gradient > WeightRmove.gradThreshold2)
						{
							quanzhong[i][j][k] += WeightRmove.gradWeight2;
						}
						else if (gradient > WeightRmove.gradThreshold1)
						{
							quanzhong[i][j][k] += WeightRmove.gradWeight1;
						}
					}
				}
				//////////////////////////////////////////////////////////////////////////////////////////
				//权重第八部分：当前时刻的速度
				//判断当前时刻的速度与给定的阈值，确定权重值
				///////////////////////////////////////////////////////////////////////////////////////////
				if (abs(inVel[i][j][k]) < WeightRmove.velMeanThreshold)
				{
					quanzhong[i][j][k] += WeightRmove.velMeanWeight / 2;
				}
				//////////////////////////////////////////////////////////////////////////////////////////
				//权重滤除部分
				//判断当前点的权重与给定的阈值，判断是否是地物点并进行处理
				///////////////////////////////////////////////////////////////////////////////////////////
				if (quanzhong[i][j][k] >= WeightRmove.weightThreshold)
				{
					inDbz[i][j][k] = 255;
				}
			}
		}
	}
	return inDbz;
}

#endif