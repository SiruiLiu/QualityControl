#include "ReadRadar.h"


/// <summary>
/// .bin 文件解析
/// </summary>
/// <param name="polar"></param>
/// <param name="fileName">bin文件路径</param>
/// 返回：空
void ReadRadarData::Impl_ReadRadarData_ReadBin(string fileName, int polar)
{
	int DualRadarDataNum(9), SingleRadarDataNum(3);
	FILE* TempFileRead = fopen(fileName.c_str(), "rb+");
	if (TempFileRead == nullptr)
	{
		cout << "open file error, file name:" << fileName.c_str() << endl;
		exit(-1);
	}
	int TempBeamPosNum(GlobalParam::beamPosNum), TempBeamNum(GlobalParam::beamNum), TempPolarization(GlobalParam::Polarization), TempInOutIndex(GlobalParam::in_out_index);
	float TempAzOffset(GlobalParam::azOffset);

	int TempRadarDataNum = 0;
	bool TempDoubleFlag = false;
	if (EPT_None >= TempPolarization || EPT_Max <= TempPolarization)
	{
		// 模式异常,给出错误日志spdlog并推出程序【暂时cout输出报错信息】
		cout << "TempPolarization check error!!, TempPolarization = " << TempPolarization << endl;
		exit(-1);
	}
	//按波位读取到的数据，最外层为方位角数，内层是波位数，元素是一个波位的数据（二维数组指针，最外维是数据种类）
	vector<vector<short**>> TempAllDataFinal;
	vector<vector<float>> Temp_El_AzData;		/*存储不同仰角 不同方位角*/

		//方位角数组
	vector<float>azFinalData; // TODO：临时解决方案
	int TempBlindConst = 0, TempRadialNum = 0, narrowNum = 0; // 盲区距离库数、径向距离库数
	if (EPT_HoriAndVert == TempPolarization || EPT_HoriOrVert == TempPolarization)
	{
		TempRadarDataNum = DualRadarDataNum;
		TempDoubleFlag = true;
		bool TempReadHead(false), TempFindStart(false);
		DualDataHeader TempDualData;
		vector<short**>	TempAllBeamData, TempAllDataLast;
		vector<float> TempAzData;		//方位角数组暂存数组
		vector<int> TempElVData;		//波位序号数据存放

		vector<int>& BeamPos_Length = RadarData::get_cite_beamPos_Length();
		BeamPos_Length.resize(TempBeamNum * TempBeamPosNum);
		vector<int>& data_beamNumList = RadarData::get_cite_beamNumList();
		data_beamNumList.resize(TempBeamPosNum);
		map<int, int> TempElBinNum;		/*存放每个仰角对应的距离库数*/
		BinHeader TempBinHeader;
		vector<unsigned int>& data_secList = RadarData::get_cite_millSecList();
		fread(&TempBinHeader, sizeof(TempBinHeader), 1, TempFileRead);
		if (TempBinHeader.header != Bin_Head_Flag)
		{
			rewind(TempFileRead);
		}
		else
		{
			rewind(TempFileRead);
			TempReadHead = true;
		}
		while (true)
		{
			if (TempReadHead)
			{
				fread(&TempBinHeader, sizeof(TempBinHeader), 1, TempFileRead);
			}
			size_t TempReadRet = fread(&TempDualData, sizeof(TempDualData), 1, TempFileRead);
			/*文件数据读取出错*/
			if (TempReadRet != 1)
			{
				long ban = ftell(TempFileRead);
				if (ban < 10)
					cout << "read head Data Error within " << ban << " bytes" << endl;
				break;
			}

			short TempElVLabel = TempDualData.elVLabel;
			int TempCurRadialNum = TempDualData.dataLength; // 当前波位距离库数
			narrowNum = TempDualData.narrowSum;
			TempBlindConst = TempDualData.blind;
			if (0 == TempElVLabel)
			{
				TempRadialNum = TempCurRadialNum;
			}
			/*获取当前波位的波束个数，文件中的波束个数 > 外部传入的波束个数(默认个数为12)则 使用外部传入*/
			data_beamNumList[TempElVLabel] = TempDualData.beamNum > TempBeamNum ? TempBeamNum : TempDualData.beamNum;
			/*文件属性中的波位长度数组，记录各个波位数据的距离库数*/
			BeamPos_Length[TempElVLabel] = TempCurRadialNum;
			/*获取每个波位的探测点数*/
			TempElBinNum[TempElVLabel] = TempCurRadialNum;

			int TempNum = data_beamNumList[TempElVLabel] * TempRadarDataNum;

			//cout << "TempDualData.elVLabel == " << TempDualData.elVLabel << "	 TempDualData.beamNum == " << TempDualData.beamNum << endl;

			/*处理信处Bin文件数据波位未从0波位开始的情况，读出此部分数据，舍弃不用*/
			if (!TempFindStart)
			{
				if (0 == TempElVLabel)
				{
					TempFindStart = true;
				}
				else
				{
					short** TempData = new short* [TempNum];
					for (int i = 0; i < TempDualData.beamNum * TempRadarDataNum; i++)
					{
						if (i < TempNum)
						{
							TempData[i] = new short[TempCurRadialNum];
							TempReadRet = fread(TempData[i], TempCurRadialNum * 2, 1, TempFileRead);
						}
						else
						{
							short* Temp = new short[TempCurRadialNum];
							TempReadRet = fread(Temp, TempCurRadialNum * 2, 1, TempFileRead);
						}
					}
					for (int j = 0; j < TempNum; ++j)
					{
						delete TempData[j];
					}
					delete[] TempData;
					continue;
				}
			}
			/*单个波位数据读取*/
			short** TempBeamData = new short* [TempNum];
			for (int i = 0; i < TempDualData.beamNum * TempRadarDataNum; i++)
			{
				if (i < TempNum)
				{
					TempBeamData[i] = new short[TempCurRadialNum];
					TempReadRet = fread(TempBeamData[i], TempCurRadialNum * 2, 1, TempFileRead);
				}
				else
				{
					short* Temp = new short[TempCurRadialNum];
					TempReadRet = fread(Temp, TempCurRadialNum * 2, 1, TempFileRead);
				}
			}
			if (TempReadRet != 1)
			{
				cout << "ReadBin: read file error" << endl;
				break;
			}

			/*数据暂存*/
			TempAllBeamData.emplace_back(TempBeamData);
			TempAzData.emplace_back(TempDualData.azV / 100.0);
			TempElVData.emplace_back(TempDualData.elVLabel);

			/*满波位数据读取，如4波位数据，则elvlabel为：0，1，2，3*/

			if (TempElVLabel == TempBeamPosNum - 1)
			{
				vector<int>& data_velLable = RadarData::get_cite_velLabel();
				data_velLable.emplace_back(TempDualData.velLabel);
				data_secList.emplace_back(TempDualData.millSecDt);
				for (int i = 0; i < TempBeamPosNum; ++i)
				{
					bool TempFind = false;
					for (size_t j = 0; j < TempElVData.size(); ++j)
					{
						if (i == TempElVData[j] && j < TempAllBeamData.size())
						{
							TempAllDataLast.emplace_back(TempAllBeamData[j]);
							TempFind = true;
							break;
						}
					}
					if (!TempFind)
					{
						//，使用无效值填补
						int TempNums = data_beamNumList[i] * TempRadarDataNum;
						short** TempData = new short* [TempNums];
						for (int j = 0; j < TempNums; j++)
						{
							TempData[j] = new short[TempElBinNum[i]];
							memset(TempData[j], NanValue, TempElBinNum[i]);
						}
						TempAllDataLast.push_back(TempData);		//所有波位的数据全部存储到Last缓存数组中
					}
				}

#if 0
				//将几个波位方位角的平均数放到方位角数组中，涉及到边界问题将进行处理
				sort(TempAzData.begin(), TempAzData.end());
				std::transform(TempAzData.begin(), TempAzData.end(), TempAzData.begin(),
					[TempAzOffset](float value) {
						value += TempAzOffset;
						if (value >= 360) {
							value -= 360;
						}
						else if (value < 0) {
							value += 360;
						}
						return value;
					});

				azMean = accumulate(TempAzData.begin(), TempAzData.end(), 0.0) / int(TempAzData.size());
				if (azMean < 0) { azMean += 360; }
#endif /*TODO::待优化*/

				sort(TempAzData.begin(), TempAzData.end());
				float azMean = accumulate(TempAzData.begin(), TempAzData.end(), 0.0) / int(TempAzData.size());
				if (abs(TempAzData[TempAzData.size() - 1] - TempAzData[0]) > 20)
				{
					for (int i = 0; i < TempAzData.size(); i++)
					{
						if (TempAzData[i] > 350)
						{
							TempAzData[i] -= 360;
						}
					}
					azMean = accumulate(TempAzData.begin(), TempAzData.end(), 0.0) / int(TempAzData.size());
					if (azMean < 0) { azMean += 360; }
				}

				azFinalData.push_back(azMean);
				//Temp_El_AzData.emplace_back(TempAzData);
				TempAllDataFinal.emplace_back(TempAllDataLast);
				TempAzData.clear();
				TempAllBeamData.clear();
				TempAllDataLast.clear();
				TempElVData.clear();
			}
		}
		/*获取每层仰角对应的距离库*/
		vector<int>& data_el_rangeList = get_cite_el_rangeList();
		for (auto iter = TempElBinNum.begin(); iter != TempElBinNum.end(); iter++)
		{
			for (int i = 0; i < data_beamNumList[iter->first]; i++)
			{
				data_el_rangeList.emplace_back(iter->second);
			}
		}
		//获取到文件的维度值：方位和仰角
		RadarData::set_iAz(TempAllDataFinal.size()); //方位数
		RadarData::set_iEl(accumulate(data_beamNumList.begin(), data_beamNumList.end(), 0));

		int data_Az(RadarData::get_iAz()), data_El(RadarData::get_iEl());
		//获取到文件的仰角数据，初始角度加仰角分辨率*仰角索引
		vector<float>& data_ElList = RadarData::get_cite_elList();
		data_ElList.resize(data_El, 0);
		int tempIndex = 0;
		for (int i = 0; i < data_beamNumList.size(); ++i)
		{
			float deltaEl = GlobalParam::AngularResolutionList[i];
			for (int j = 0; j < data_beamNumList[i]; j++)
			{
				data_ElList[tempIndex] = GlobalParam::firstElvList[i] + deltaEl * j;
				tempIndex++;
			}
		}

		//获取到文件的维度值：径向距离库数
		RadarData::set_iRange(TempRadialNum);	//最大径向距离库数--默认第一个波束为最大
		int& data_Range = RadarData::get_cite_iRange();

		vector<vector<float>> Temp_All_El_AzData(data_El, vector<float>(data_Az, 0));//存储每层仰角的方位
		/*共有多少个RHI*/

		for (int i = 0; i < data_El; i++)
		{
			for (int j = 0; j < azFinalData.size(); j++)
			{
				Temp_All_El_AzData[i][j] = azFinalData[j] + TempAzOffset;
				if (Temp_All_El_AzData[i][j] >= 360)
				{
					Temp_All_El_AzData[i][j] = Temp_All_El_AzData[i][j] - 360;
				}
				if (Temp_All_El_AzData[i][j] < 0)
				{
					Temp_All_El_AzData[i][j] = Temp_All_El_AzData[i][j] + 360;
				}
			}
		}
#if 0
		for (int i = 0; i < Temp_El_AzData.size(); i++)
		{
			int TempIndex = 0;
			/*每个RHI上共有多少个方位，或者说一个方位对应几个波位*/
			for (int j = 0; j < Temp_El_AzData[i].size(); j++)
			{
				/*接下来对应的波位的个数*/
				for (int w = 0; w < data_beamNumList[j]; w++)
				{
					Temp_All_El_AzData[w + TempIndex][i] = Temp_El_AzData[i][j];
				}
				TempIndex += data_beamNumList[j];
			}
		}
#endif /*TODO::待优化*/
		RadarData::set_el_azList(Temp_All_El_AzData);

		/*数据的定义与其初始化*/
		int TempAllLength = data_El * data_Az * data_Range;
		short* DBZ = new short[TempAllLength];
		short* DBZV = new short[TempAllLength];
		short* VEL = new short[TempAllLength];
		short* VELV = new short[TempAllLength];
		short* WID = new short[TempAllLength];
		short* WIDV = new short[TempAllLength];
		short* CC = new short[TempAllLength];
		short* ZDR = new short[TempAllLength];
		short* DP = new short[TempAllLength];
		short* LDR = new short[TempAllLength];
		for (int i = 0; i < TempAllLength; i++)
		{
			DBZ[i] = DBZV[i] = VEL[i] = VELV[i] = WID[i] = WIDV[i] = CC[i] = ZDR[i] = DP[i] = LDR[i] = NanValue;
		}

		size_t index = 0;
		for (int i = 0; i < data_Az; i++)
		{
			if (TempAllDataFinal[i].size() != TempBeamPosNum)
			{
				cout << "The num of data error";
				break;
			}
			//分波位存储的数据改为按照方位角-仰角-径向存储的一维数据，并根据文件属性中的TempPolarization确定使用垂直还是水平极化反射率
			for (int j = 0; j < TempBeamPosNum; j++)
			{
				for (int k = 0; k < TempRadarDataNum * data_beamNumList[j]; k += TempRadarDataNum)
				{
					int k_temp = 0;
					for (int m = 0; m < data_Range; m++)
					{
						//波位不等长时，高仰角空缺数据用无效值填补
						if (m >= BeamPos_Length[j])
						{
							*(DBZ + index) = *(VEL + index) = *(WID + index) = *(CC + index) = *(ZDR + index) = *(DP + index) = *(LDR + index) = NanValue;
						}
						else
						{
							*(DBZ + index) = TempAllDataFinal[i][j][k][m];
							*(VEL + index) = TempAllDataFinal[i][j][k + 1][m];
							*(WID + index) = TempAllDataFinal[i][j][k + 2][m];
							*(DBZV + index) = TempAllDataFinal[i][j][k + 3][m];
							*(VELV + index) = TempAllDataFinal[i][j][k + 4][m];
							*(WIDV + index) = TempAllDataFinal[i][j][k + 5][m];
							*(CC + index) = TempAllDataFinal[i][j][k + 6][m];
							*(ZDR + index) = TempAllDataFinal[i][j][k + 7][m];
							*(DP + index) = TempAllDataFinal[i][j][k + 8][m];
						}
						index++;
					}
					delete[] TempAllDataFinal[i][j][k];
					TempAllDataFinal[i][j][k] = nullptr;
				}
				delete[] TempAllDataFinal[i][j];
				TempAllDataFinal[i][j] = nullptr;
			}
		}
		//TempAzFinalData.clear();
		TempAllDataFinal.clear();

		//径向距离库数加上盲区参数
		data_Range += TempBlindConst;

		for (int i = 0; i < data_el_rangeList.size(); i++)
		{
			data_el_rangeList[i] += TempBlindConst;
		}
		TempAllLength = data_El * data_Az * data_Range;
		vector<short> indbz(TempAllLength, 0), indbzV(TempAllLength, 0), invel(TempAllLength, 0), invelV(TempAllLength, 0), inwid(TempAllLength, 0), inwidV(TempAllLength, 0), incc(TempAllLength, 0), indp(TempAllLength, 0), inzdr(TempAllLength, 0), inldr(TempAllLength, 0);
		//方位角-仰角-径向  转成  仰角-方位角-径向
		int TempDelta = data_Range - TempBlindConst;
#pragma omp parallel for num_threads(10)
		for (int i = 0; i < data_Az; i++)
		{
			for (int m = 0; m < data_El; m++)
			{
				for (int j = 0; j < TempBlindConst; j++)
				{
					int index = m * data_Az * data_Range + i * data_Range + j;
					indbz[index] = indbzV[index] = invel[index] = invelV[index] = inwid[index] = inwidV[index] = incc[index] = indp[index] = inzdr[index] = inldr[index] = NanValue;
				}
				for (int j = TempBlindConst; j < data_Range; j++)
				{
					int count = i * data_El * TempDelta + m * TempDelta + j - TempBlindConst;
					int index = m * data_Az * data_Range + i * data_Range + j;
					indbz[index] = DBZ[count];
					indbzV[index] = DBZV[count];
					invel[index] = VEL[count];
					invelV[index] = VELV[count];
					inwid[index] = WID[count];
					inwidV[index] = WIDV[count];
					incc[index] = CC[count];
					indp[index] = DP[count];
					inzdr[index] = ZDR[count];
					inldr[index] = LDR[count];
				}
			}
		}
		delete[] DBZ;  DBZ = nullptr;
		delete[] DBZV; DBZV = nullptr;
		delete[] VEL;  VEL = nullptr;
		delete[] VELV; VELV = nullptr;
		delete[] WID;  WID = nullptr;
		delete[] WIDV; WIDV = nullptr;
		delete[] CC;   CC = nullptr;
		delete[] ZDR;  ZDR = nullptr;
		delete[] DP;   DP = nullptr;
		delete[] LDR;  LDR = nullptr;
		/* 读取bin文件完成*/
		//径向距离库数减去窄脉冲长度
		data_Range -= narrowNum;

		for (int i = 0; i < data_el_rangeList.size(); i++)
		{
			data_el_rangeList[i] -= narrowNum;
		}
		//总数据初始化，包括dbz、vel、wid、cc、zdr、dp、kdp、snr、dbt、ldr、velV
		SVariableData& outData = RadarData::get_cite_data();
		InitializeVec3<float>(outData.arrDbz, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrDbzV, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrVel, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrVelV, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrWid, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrWidV, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrCc, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrZdr, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrDp, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrKdp, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrSnr, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrDbt, data_El, data_Az, data_Range);

		//宽窄脉冲界限加上盲区参数
		int TempIndex = TempInOutIndex + TempBlindConst;
		//一维数据转三维------------------------------------------------------------------------------------------
#pragma omp parallel for num_threads(10)
		for (int i = 0; i < data_El; i++)
		{
			for (int j = 0; j < data_Az; j++)
			{
				for (int k = 0; k < data_Range; k++)
				{
					int index = i * data_Az * (data_Range + narrowNum) + j * (data_Range + narrowNum) + k;
					if (k < TempIndex)
					{
						outData.arrDbz[i][j][k] = indbz[index] / BinScale["dbz"];
						outData.arrDbzV[i][j][k] = indbzV[index] / BinScale["zc"];
						outData.arrVel[i][j][k] = invel[index] / BinScale["v"];
						outData.arrVelV[i][j][k] = invelV[index] / BinScale["vc"];
						outData.arrWid[i][j][k] = inwid[index] / BinScale["w"];
						outData.arrWidV[i][j][k] = inwidV[index] / BinScale["wc"];
						outData.arrCc[i][j][k] = incc[index] / BinScale["cc"];
						outData.arrDp[i][j][k] = indp[index] / BinScale["dp"];
						outData.arrZdr[i][j][k] = inzdr[index] / BinScale["zdr"];
						outData.arrDbt[i][j][k] = indbz[index] / BinScale["dbt"];
						outData.arrSnr[i][j][k] = indbz[index] / BinScale["snrh"];
					}
					else
					{
						outData.arrDbz[i][j][k] = indbz[index + narrowNum] / BinScale["dbz"];
						outData.arrDbzV[i][j][k] = indbzV[index + narrowNum] / BinScale["zc"];
						outData.arrVel[i][j][k] = invel[index + narrowNum] / BinScale["v"];
						outData.arrVelV[i][j][k] = invelV[index + narrowNum] / BinScale["vc"];
						outData.arrWid[i][j][k] = inwid[index + narrowNum] / BinScale["w"];
						outData.arrWidV[i][j][k] = inwidV[index + narrowNum] / BinScale["wc"];
						outData.arrCc[i][j][k] = incc[index + narrowNum] / BinScale["cc"];
						outData.arrDp[i][j][k] = indp[index + narrowNum] / BinScale["dp"];
						outData.arrZdr[i][j][k] = inzdr[index + narrowNum] / BinScale["zdr"];
						outData.arrDbt[i][j][k] = indbz[index + narrowNum] / BinScale["dbt"];
						outData.arrSnr[i][j][k] = indbz[index + narrowNum] / BinScale["snrh"];
					}
				}
			}
		}

		// 调整数据的维度
		//RadarData::ChangeDataDimension();
		if (TempFileRead != nullptr)
		{
			fclose(TempFileRead);
			TempFileRead = nullptr;
		}
	}
	else
	{
		TempRadarDataNum = SingleRadarDataNum;
		bool TempReadHead(false), TempFindStart(false);
		SingleDataHeader TempSingleData;
		vector<short**>	TempAllBeamData, TempAllDataLast;
		vector<float> TempAzData;		//方位角数组暂存数组
		vector<int> TempElVData;		//波位序号数据存放
		vector<int>& BeamPos_Length = RadarData::get_cite_beamPos_Length();
		BeamPos_Length.resize(TempBeamNum * TempBeamPosNum);
		vector<int>& data_beamNumList = get_cite_beamNumList();
		data_beamNumList.resize(TempBeamPosNum);
		map<int, int> TempElBinNum;		/*存放每个仰角对应的距离库数*/
		BinHeader TempBinHeader;

		fread(&TempBinHeader, sizeof(TempBinHeader), 1, TempFileRead);
		if (TempBinHeader.header != Bin_Head_Flag)
		{
			rewind(TempFileRead);
		}
		else
		{
			rewind(TempFileRead);
			TempReadHead = true;
		}
		while (true)
		{
			if (TempReadHead)
			{
				fread(&TempBinHeader, sizeof(TempBinHeader), 1, TempFileRead);
			}
			size_t TempReadRet = fread(&TempSingleData, sizeof(TempSingleData), 1, TempFileRead);
			/*文件数据读取出错*/
			if (TempReadRet != 1)
			{
				long ban = ftell(TempFileRead);
				if (ban < 10)
					cout << "read head Data Error within " << ban << " bytes" << endl;
				break;
			}

			short TempElVLabel = TempSingleData.elVLabel;
			int TempCurRadialNum = TempSingleData.dataLength; // 当前波位距离库数
			//窄脉冲数据长度数据存储到文件属性中
			TempBlindConst = TempSingleData.blind;
			narrowNum = TempSingleData.narrowSum;
			if (0 == TempElVLabel)
			{
				TempRadialNum = TempCurRadialNum;
			}
			/*获取当前波位的波束个数，文件中的波束个数 > 外部传入的波束个数(默认个数为12)则 使用外部传入*/
			data_beamNumList[TempElVLabel] = TempSingleData.beamNum > TempBeamNum ? TempBeamNum : TempSingleData.beamNum;
			/*文件属性中的波位长度数组，记录各个波位数据的距离库数*/
			BeamPos_Length[TempElVLabel] = TempCurRadialNum;
			/*获取每个波位的探测点数*/
			TempElBinNum[TempElVLabel] = TempCurRadialNum;

			int TempNum = TempBeamNum * TempRadarDataNum;
			/*处理信处Bin文件数据波位未从0波位开始的情况，读出此部分数据，舍弃不用*/
			if (!TempFindStart)
			{
				if (0 == TempElVLabel)
				{
					TempFindStart = true;
				}
				else
				{
					short** TempData = new short* [TempNum];
					for (int i = 0; i < TempSingleData.beamNum * TempRadarDataNum; i++)
					{
						if (i < TempNum)
						{
							TempData[i] = new short[TempCurRadialNum];
							TempReadRet = fread(TempData[i], TempCurRadialNum * 2, 1, TempFileRead);
						}
						else
						{
							short* Temp = new short[TempCurRadialNum];
							TempReadRet = fread(Temp, TempCurRadialNum * 2, 1, TempFileRead);
						}
					}
					for (int j = 0; j < TempNum; ++j)
					{
						delete TempData[j];
					}
					delete[] TempData;
					continue;
				}
			}
			/*单个波位数据读取*/
			short** TempBeamData = new short* [TempNum];
			for (int i = 0; i < TempSingleData.beamNum * TempRadarDataNum; i++)
			{
				if (i < TempNum)
				{
					TempBeamData[i] = new short[TempCurRadialNum];
					TempReadRet = fread(TempBeamData[i], TempCurRadialNum * 2, 1, TempFileRead);
				}
				else
				{
					short* Temp = new short[TempCurRadialNum];
					TempReadRet = fread(Temp, TempCurRadialNum * 2, 1, TempFileRead);
				}
			}
			if (TempReadRet != 1)
			{
				cout << "ReadBin: read file error" << endl;
				break;
			}

			/*数据暂存*/
			TempAllBeamData.emplace_back(TempBeamData);
			TempAzData.emplace_back(TempSingleData.azV * AzvRate);
			TempElVData.emplace_back(TempSingleData.elVLabel);

			/*满波位数据读取，如4波位数据，则elvlabel为：0，1，2，3*/
			if (TempElVLabel == TempBeamPosNum - 1)
			{
				vector<int>& data_velLable = RadarData::get_cite_velLabel();
				data_velLable.emplace_back(TempSingleData.velLabel);
				for (int i = 0; i < TempBeamPosNum; ++i)
				{
					bool TempFind = false;
					for (size_t j = 0; j < TempElVData.size(); ++j)
					{
						if (i == TempElVData[j] && j < TempAllBeamData.size())
						{
							TempAllDataLast.emplace_back(TempAllBeamData[j]);
							TempFind = true;
							break;
						}
					}
					if (TempFind)
					{
						//，使用无效值填补
						int TempNums = TempBeamNum * TempRadarDataNum;
						short** TempData = new short* [TempNums];
						for (int j = 0; j < TempNums; j++)
						{
							TempData[j] = new short[TempElBinNum[i]];
							memset(TempData[j], NanValue, TempElBinNum[i]);
						}
						TempAllDataLast.push_back(TempData);		//所有波位的数据全部存储到Last缓存数组中
					}
				}
				//将几个波位方位角的平均数放到方位角数组中，涉及到边界问题将进行处理
				sort(TempAzData.begin(), TempAzData.end());
				std::transform(TempAzData.begin(), TempAzData.end(), TempAzData.begin(),
					[TempAzOffset](float value) {
						value += TempAzOffset;
						if (value >= 360) {
							value -= 360;
						}
						else if (value < 0) {
							value += 360;
						}
						return value;
					});
				TempAllDataFinal.emplace_back(TempAllDataLast);
				TempAzData.clear();
				TempAllBeamData.clear();
				TempAllDataLast.clear();
				TempElVData.clear();
			}
		}
		/*获取每层仰角对应的探测点数*/
		vector<int>& data_el_rangeList = RadarData::get_cite_el_rangeList();
		for (auto iter = TempElBinNum.begin(); iter != TempElBinNum.end(); iter++)
		{
			for (int i = 0; i < data_beamNumList[iter->first]; i++)
			{
				data_el_rangeList.emplace_back(iter->second);
			}
		}
		RadarData::set_iAz(TempAllDataFinal.size()); //方位数
		RadarData::set_iEl(accumulate(data_beamNumList.begin(), data_beamNumList.end(), 0));
		int data_Az(RadarData::get_iAz()), data_El(RadarData::get_iEl());
		//获取到文件的仰角数据，初始角度加仰角分辨率*仰角索引
		vector<float>& ElList = RadarData::get_cite_elList();
		ElList.resize(data_El, 0);

		for (int i = 0; i < data_El; i++)
		{
			int beamIndex = FindIndex(GlobalParam::beamNumList, i + 1);
			float TempAngularResolution = GlobalParam::AngularResolutionList[beamIndex];
			float TempFirstElv = GlobalParam::firstElvList[beamIndex];
			ElList[i] = TempAngularResolution * i + TempFirstElv;
		}
		//获取到文件的维度值：径向距离库数
		RadarData::set_iRange(TempRadialNum);	//最大径向距离库数--默认第一个波束为最大
		int data_Range = RadarData::get_cite_iRange();

		/*数据的定义与其初始化*/
		int TempAllLength = data_El * data_Az * data_Range;
		short* DBZ = new short[TempAllLength];
		short* VEL = new short[TempAllLength];
		short* WID = new short[TempAllLength];
		short* CC = new short[TempAllLength];
		short* ZDR = new short[TempAllLength];
		short* DP = new short[TempAllLength];
		short* LDR = new short[TempAllLength];
		for (int i = 0; i < TempAllLength; i++)
		{
			DBZ[i] = VEL[i] = WID[i] = CC[i] = ZDR[i] = DP[i] = LDR[i] = NanValue;
		}

		vector<vector<float>> Temp_All_El_AzData(data_El, vector<float>(data_Az, 0));//存储每层仰角的方位
		/*共有多少个RHI*/
		for (int i = 0; i < Temp_El_AzData.size(); i++)
		{
			int TempIndex = 0;
			/*每个RHI上共有多少个方位，或者说一个方位对应几个波位*/
			for (int j = 0; j < Temp_El_AzData[i].size(); j++)
			{
				/*接下来对应的波位的个数*/
				for (int w = 0; w < data_beamNumList[j]; w++)
				{
					Temp_All_El_AzData[w + TempIndex][i] = Temp_El_AzData[i][j];
				}
				TempIndex += data_beamNumList[j];
			}
		}
		RadarData::set_el_azList(Temp_All_El_AzData);
		size_t index = 0;
		for (int i = 0; i < data_Az; i++)
		{
			if (TempAllDataFinal[i].size() != TempBeamPosNum)
			{
				cout << "The num of data error";
				break;
			}
			//分波位存储的数据改为按照方位角-仰角-径向存储的一维数据，并根据文件属性中的polar确定使用垂直还是水平极化反射率
			for (int j = 0; j < TempBeamPosNum; j++)
			{
				for (int k = 0; k < TempRadarDataNum * data_beamNumList[j]; k += TempRadarDataNum)
				{
					int k_temp = 0;
					for (int m = 0; m < data_Range; m++)
					{
						//波位不等长时，高仰角空缺数据用无效值填补
						if (m >= BeamPos_Length[j])
						{
							*(DBZ + index) = *(VEL + index) = *(WID + index) = *(CC + index) = *(ZDR + index) = *(DP + index) = *(LDR + index) = NanValue;
						}
						else
						{
							*(DBZ + index) = TempAllDataFinal[i][j][k][m];
							*(VEL + index) = TempAllDataFinal[i][j][k + 1][m];
							*(WID + index) = TempAllDataFinal[i][j][k + 2][m];
							*(CC + index) = TempAllDataFinal[i][j][k + 6][m];
							*(ZDR + index) = TempAllDataFinal[i][j][k + 7][m];

							*(DP + index) = TempAllDataFinal[i][j][k + 8][m];

						}
						index++;
					}
					delete[] TempAllDataFinal[i][j][k];
					TempAllDataFinal[i][j][k] = nullptr;
				}
				delete[] TempAllDataFinal[i][j];
				TempAllDataFinal[i][j] = nullptr;
			}
		}
		TempAllDataFinal.clear();

		//径向距离库数加上盲区参数
		data_Range += TempBlindConst;

		for (int i = 0; i < data_el_rangeList.size(); i++)
		{
			data_el_rangeList[i] += TempBlindConst;
		}
		TempAllLength = data_El * data_Az * data_Range;
		vector<short> indbz(TempAllLength, 0), indbzV(TempAllLength, 0), invel(TempAllLength, 0), inwid(TempAllLength, 0), inwidV(TempAllLength, 0), incc(TempAllLength, 0), indp(TempAllLength, 0), inzdr(TempAllLength, 0);// inldr(TempAllLength, 0);

		//方位角-仰角-径向  转成  仰角-方位角-径向
		int TempDelta = data_Range - TempBlindConst;
#pragma omp parallel for num_threads(10) 
		for (int i = 0; i < data_Az; i++)
		{
			for (int m = 0; m < data_El; m++)
			{
				for (int j = 0; j < TempBlindConst; j++)
				{
					indbz[index] = indbzV[index] = invel[index] = inwid[index] = inwidV[index] = incc[index] = indp[index] = inzdr[index] = NanValue; //inldr[index]
				}
				for (int j = TempBlindConst; j < data_Range; j++)
				{
					int count = i * data_El * TempDelta + m * TempDelta + j - TempBlindConst;
					int index = m * data_Az * data_Range + i * data_Range + j;
					indbz[index] = DBZ[count];
					invel[index] = VEL[count];
					inwid[index] = WID[count];
					incc[index] = CC[count];
					indp[index] = DP[count];
					inzdr[index] = ZDR[count];
					//inldr[index] = LDR[count];
				}
			}
		}
		/* 读取bin文件完成*/
		//径向距离库数减去窄脉冲长度
		data_Range -= narrowNum;

		for (int i = 0; i < data_el_rangeList.size(); i++)
		{
			data_el_rangeList[i] -= narrowNum;
		}
		//总数据初始化，包括dbz、vel、wid、cc、zdr、dp、kdp、snr、dbt、ldr、velV
		SVariableData& outData = RadarData::get_cite_data();
		InitializeVec3<float>(outData.arrDbz, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrDbzV, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrVel, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrVelV, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrWid, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrWidV, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrCc, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrZdr, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrDp, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrKdp, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrSnr, data_El, data_Az, data_Range);
		InitializeVec3<float>(outData.arrDbt, data_El, data_Az, data_Range);
		//宽窄脉冲界限加上盲区参数
		int TempIndex = TempInOutIndex + TempBlindConst;
		//一维数据转三维------------------------------------------------------------------------------------------
#pragma omp parallel for num_threads(10)
		for (int i = 0; i < data_El; i++)
		{
			for (int j = 0; j < data_Az; j++)
			{
				for (int k = 0; k < data_Range; k++)
				{
					int index = i * data_Az * (data_Range + narrowNum) + j * (data_Range + narrowNum) + k;
					if (k < TempIndex)
					{
						outData.arrDbz[i][j][k] = indbz[index] / BinScale["dbz"];
						outData.arrVel[i][j][k] = invel[index] / BinScale["v"];
						outData.arrWid[i][j][k] = inwid[index] / BinScale["w"];
						outData.arrCc[i][j][k] = incc[index] / BinScale["cc"];
						outData.arrDp[i][j][k] = indp[index] / BinScale["dp"];
						outData.arrZdr[i][j][k] = inzdr[index] / BinScale["zdr"];
					}
					else
					{
						outData.arrDbz[i][j][k] = indbz[index + narrowNum] / BinScale["dbz"];
						outData.arrVel[i][j][k] = invel[index + narrowNum] / BinScale["v"];
						outData.arrWid[i][j][k] = inwid[index + narrowNum] / BinScale["w"];
						outData.arrCc[i][j][k] = incc[index + narrowNum] / BinScale["cc"];
						outData.arrDp[i][j][k] = indp[index + narrowNum] / BinScale["dp"];
						outData.arrZdr[i][j][k] = inzdr[index + narrowNum] / BinScale["zdr"];
					}
				}
			}
		}
		//RadarData::ChangeDataDimension();

		if (TempFileRead != nullptr)
		{
			fclose(TempFileRead);
			TempFileRead = nullptr;
		}
	}
}


void ReadRadarData::Impl_ReadRadarData_ReadBin(const string fileName)
{
	int DualRadarDataNum = 9, SingleRadarDataNum = 3;
	if (EPT_HoriAndVert == GlobalParam::Polarization || EPT_HoriOrVert == GlobalParam::Polarization)
	{
		/*调用质控*/
		Readbin Rbin(fileName, DualRadarDataNum, GlobalParam::azOffset, GlobalParam::beamPosNum, GlobalParam::in_out_index);
		/*调用解析*/
		Rbin.ImplReadBinAnalysis();
		/*数据初始化*/
		RadarData::set_iEl(Rbin._Elnum);
		RadarData::set_iAz(Rbin._Aznum);
		RadarData::set_iRange(Rbin._MaxBinum);
		RadarData::set_el_azList(Rbin._azlist2f);
		RadarData::set_velLabel(Rbin._PrfFlag1d);		// size = 方位个数
		RadarData::set_beamNumList(Rbin._beamNumList);	// size = 波位个数
		RadarData::set_el_rangeList(Rbin._Binnum1d);	// size = 仰角个数

		//获取到文件的仰角数据，初始角度加仰角分辨率*仰角索引
		vector<float>& data_ElList = RadarData::get_cite_elList();
		data_ElList.resize(Rbin._Elnum, 0);
		int tempIndex = 0;
		for (int i = 0; i < Rbin._beamNumList.size(); ++i)
		{
			float deltaEl = GlobalParam::AngularResolutionList[i];
			for (int j = 0; j < Rbin._beamNumList[i]; j++)
			{
				data_ElList[tempIndex] = GlobalParam::firstElvList[i] + deltaEl * j;
				tempIndex++;
			}
		}
		SVariableData& outData = RadarData::get_cite_data();
		outData.arrDbz = Rbin._arrdbzh;
		outData.arrDbzV = Rbin._arrdbzv;
		outData.arrVel = Rbin._arrvelh;
		outData.arrVelV = Rbin._arrvelv;
		outData.arrWid = Rbin._arrspwh;
		outData.arrWidV = Rbin._arrspwv;
		outData.arrCc = Rbin._arrcc;
		outData.arrZdr = Rbin._arrzdr;
		outData.arrDp = Rbin._arrphidp;
		InitializeVec3<float>(outData.arrKdp, Rbin._Elnum, Rbin._Aznum, Rbin._MaxBinum);
		InitializeVec3<float>(outData.arrSnr, Rbin._Elnum, Rbin._Aznum, Rbin._MaxBinum);
		InitializeVec3<float>(outData.arrDbt, Rbin._Elnum, Rbin._Aznum, Rbin._MaxBinum);
		InitializeVec3<float>(outData.arrZdrV, Rbin._Elnum, Rbin._Aznum, Rbin._MaxBinum);
	}
}

/// <summary>
///  旧标准格式数据解析
/// </summary>
/// <param name="fileName">文件路径</param>
/// 返回：空
void ReadRadarData::Impl_ReadRadarData_ReadStandard(string fileName)
{
	FILE* TempFileRead = fopen(fileName.c_str(), "rb");
	if (TempFileRead == nullptr)
	{
		cout << "open file error, file name:" << fileName.c_str() << endl;
		exit(-1);
	}
	GenericHeader TempGenericHeader;
	SiteConfig TempSiteConfig;
	TaskConfig TempTaskConfig;

	fread(&TempGenericHeader, sizeof(GenericHeader), 1, TempFileRead);
	fread(&TempSiteConfig, sizeof(SiteConfig), 1, TempFileRead);
	fread(&TempTaskConfig, sizeof(TaskConfig), 1, TempFileRead);


	RadarData::set_iEl(TempTaskConfig.CutNumber);
	int data_El = RadarData::get_iEl();


	vector<CutConfig> TempCutConfigsVec;
	vector<float>& data_ElList = RadarData::get_cite_elList();
	vector<int>& data_el_rangeList = RadarData::get_cite_el_rangeList();
	data_el_rangeList.resize(data_El);
	vector<vector<float>>& data_el_azList = RadarData::get_cite_el_azList();/*存储方位*/
	data_el_azList.resize(data_El);
	for (int i = 0; i < data_El; ++i)
	{
		CutConfig TempCutConfig;
		fread(&TempCutConfig, sizeof(CutConfig), 1, TempFileRead);
		TempCutConfigsVec.push_back(TempCutConfig);
		data_ElList.push_back(TempCutConfig.Elevation);
	}
	int& data_Az(RadarData::get_cite_iAz());
	int& data_Range = RadarData::get_cite_iRange();
	vector<unsigned char*> inDbz, inVel_char, inVelV, inWid, inWidV, inZdr, inCc, inSnr, indbt, inDbzc;
	vector<short*> inDp, inKdp, inLdr;
	bool snr_Dbz(false), dbt_Dbz(false), velv_flag(false);
	int TempMomentHeadDataType(0), TempMomentHeadLength(0);
	map<int, int> TempScaleMap, TempOffsetMap;

	map<int, int > TempexitData;
	for (int i = 0; i < 64; i++)
	{
		TempexitData[i] = 0;
	}

	while (1)
	{
		RadialHeader radialHeader;
		fread(&radialHeader, sizeof(RadialHeader), 1, TempFileRead);
		data_el_azList[radialHeader.ElevationNumber - 1].emplace_back(radialHeader.Azimuth);
		//第一个仰角统计方位角和方位个数
		if (radialHeader.ElevationNumber == 1)
		{
			data_Az++;
			vector<int>& data_velLable = RadarData::get_cite_velLabel();
			data_velLable.emplace_back(radialHeader.Reserve);
		}

		for (int l = 0; l < radialHeader.MomentNumber; l++)
		{
			MomentHeader momentHeader;
			fread(&momentHeader, sizeof(MomentHeader), 1, TempFileRead);
			TempMomentHeadDataType = momentHeader.DataType;
			TempMomentHeadLength = momentHeader.Length;
			TempScaleMap[TempMomentHeadDataType] = momentHeader.Scale;
			TempOffsetMap[TempMomentHeadDataType] = momentHeader.Offset;
			data_Range = TempMomentHeadLength / momentHeader.BinLength;
			data_el_rangeList[radialHeader.ElevationNumber - 1] = data_Range;

			TempexitData[momentHeader.DataType] = 1;
			if (TempMomentHeadDataType == EMDT_dBZ)//强度的径向数据
			{
				unsigned char* rDbz = new unsigned char[data_Range];
				fread(rDbz, TempMomentHeadLength, 1, TempFileRead);
				inDbz.push_back(rDbz);
			}
			else if (TempMomentHeadDataType == EMDT_Zc)
			{
				unsigned char* rZc = new  unsigned char[data_Range];
				fread(rZc, TempMomentHeadLength, 1, TempFileRead);
				inDbzc.push_back(rZc);
			}
			else if (TempMomentHeadDataType == EMDT_V)//写入速度的径向数据
			{
				unsigned char* rVel = new  unsigned char[data_Range];
				fread(rVel, TempMomentHeadLength, 1, TempFileRead);
				inVel_char.push_back(rVel);
			}
			else if (TempMomentHeadDataType == EMDT_Vc)//写入速度的径向数据
			{
				velv_flag = true;
				unsigned char* rVel = new  unsigned char[data_Range];
				fread(rVel, TempMomentHeadLength, 1, TempFileRead);
				inVelV.push_back(rVel);
			}
			else if (TempMomentHeadDataType == EMDT_W)//写入谱宽的径向数据
			{
				unsigned char* rWid = new unsigned char[data_Range];
				fread(rWid, TempMomentHeadLength, 1, TempFileRead);
				inWid.push_back(rWid);
			}
			else if (TempMomentHeadDataType == EMDT_Wc)
			{
				unsigned char* rWidc = new unsigned char[data_Range];
				fread(rWidc, TempMomentHeadLength, 1, TempFileRead);
				inWidV.push_back(rWidc);
			}
			else if (TempMomentHeadDataType == EMDT_ZDR)//写入差分反射率的径向数据
			{
				unsigned char* rZdr = new unsigned char[data_Range];
				fread(rZdr, TempMomentHeadLength, 1, TempFileRead);
				inZdr.push_back(rZdr);
			}
			else if (TempMomentHeadDataType == EMDT_CC)//写入相关系数的径向数据
			{
				unsigned char* rCc = new unsigned char[data_Range];
				fread(rCc, TempMomentHeadLength, 1, TempFileRead);
				inCc.push_back(rCc);
			}
			else if (TempMomentHeadDataType == EMDT_DP)//写入差分相移的径向数据
			{
				short* rDp = new short[data_Range];
				fread(rDp, TempMomentHeadLength, 1, TempFileRead);
				inDp.push_back(rDp);
			}
			else if (TempMomentHeadDataType == EMDT_KDP)
			{
				short* rKdp = new short[data_Range];
				fread(rKdp, TempMomentHeadLength, 1, TempFileRead);
				inKdp.push_back(rKdp);
			}
			else if (TempMomentHeadDataType == EMDT_LDR)
			{
				short* rLdr = new short[data_Range];
				fread(rLdr, TempMomentHeadLength, 1, TempFileRead);
				inLdr.push_back(rLdr);
			}
			else if (TempMomentHeadDataType == EMDT_SNRH)
			{
				snr_Dbz = true;
				unsigned char* rinSnr = new unsigned char[data_Range];
				fread(rinSnr, TempMomentHeadLength, 1, TempFileRead);
				inSnr.push_back(rinSnr);
			}
			else if (TempMomentHeadDataType == EMDT_dBT)
			{
				dbt_Dbz = true;
				unsigned char* rindbt = new unsigned char[data_Range];
				fread(rindbt, TempMomentHeadLength, 1, TempFileRead);
				indbt.push_back(rindbt);
			}
			else if (TempMomentHeadDataType == 0)
			{
				unsigned char* rinTemp = new unsigned char[data_Range];
				fread(rinTemp, TempMomentHeadLength, 1, TempFileRead);
			}
		}
		if (radialHeader.RadialState == ERST_Max || radialHeader.RadialState == ERST_ScanEnd)
		{
			break;
		}
	}

	// 方位角度修正
	float azOffset = GlobalParam::azOffsetRaw;
	for (auto& azList : data_el_azList)
	{
		std::transform(azList.begin(), azList.end(), azList.begin(),
			[azOffset](float value)
			{
				value += azOffset;
				if (value >= 360)
				{
					value -= 360;
				}
				else if (value < 0)
				{
					value += 360;
				}
				return value;
			});
	}
	data_Range = data_el_rangeList[0];
	data_Az = data_el_azList[0].size();
	SVariableData& outData = RadarData::get_cite_data();



	InitializeVec3<float>(outData.arrDbz, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrDbzV, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrVel, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrVelV, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrWid, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrWidV, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrCc, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrZdr, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrDp, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrKdp, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrSnr, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrDbt, data_El, data_Az, data_Range);

#pragma omp parallel for num_threads(10)
	for (int i = 0; i < data_El; i++)
	{
		for (int j = 0; j < data_Az; j++)
		{
			size_t index = i * data_Az + j;
			for (int k = 0; k < data_el_rangeList[i]; k++)
			{
				if (TempexitData[EMDT_dBZ] == 1 and inDbz[index][k] >= InvalidCode)
				{
					outData.arrDbz[i][j][k] = (inDbz[index][k] - TempOffsetMap[EMDT_dBZ]) * 1.0 / TempScaleMap[EMDT_dBZ];
				}
				if (TempexitData[EMDT_V] == 1 and inVel_char[index][k] >= InvalidCode)
				{
					outData.arrVel[i][j][k] = (inVel_char[index][k] - TempOffsetMap[EMDT_V]) * 1.0 / TempScaleMap[EMDT_V];
				}
				if (TempexitData[EMDT_W] == 1 and inWid[index][k] >= InvalidCode)
				{
					outData.arrWid[i][j][k] = (inWid[index][k] - TempOffsetMap[EMDT_W]) * 1.0 / TempScaleMap[EMDT_W];
				}
				if (TempexitData[EMDT_SNRH] == 1 and inSnr[index][k] >= InvalidCode)
				{
					outData.arrSnr[i][j][k] = (inSnr[index][k] - TempOffsetMap[EMDT_SNRH]) * 1.0 / TempScaleMap[EMDT_SNRH];
				}
				if (TempexitData[EMDT_dBT] == 1 and indbt[index][k] >= InvalidCode)
				{
					outData.arrDbt[i][j][k] = (indbt[index][k] - TempOffsetMap[EMDT_dBT]) * 1.0 / TempScaleMap[EMDT_dBT];
				}
				if (TempexitData[EMDT_CC] == 1 and inCc[index][k] >= InvalidCode)
				{
					outData.arrCc[i][j][k] = (inCc[index][k] - TempOffsetMap[EMDT_CC]) * 1.0 / TempScaleMap[EMDT_CC];
				}
				if (TempexitData[EMDT_ZDR] == 1 and inZdr[index][k] >= InvalidCode)
				{
					outData.arrZdr[i][j][k] = (inZdr[index][k] - TempOffsetMap[EMDT_ZDR]) * 1.0 / TempScaleMap[EMDT_ZDR];
				}
				if (TempexitData[EMDT_DP] == 1 and inDp[index][k] >= InvalidCode)
				{
					outData.arrDp[i][j][k] = (inDp[index][k] - TempOffsetMap[EMDT_DP]) * 1.0 / TempScaleMap[EMDT_DP];
				}
				if (TempexitData[EMDT_KDP] == 1 and inKdp[index][k] >= InvalidCode)
				{
					outData.arrKdp[i][j][k] = (inKdp[index][k] - TempOffsetMap[EMDT_KDP]) * 1.0 / TempScaleMap[EMDT_KDP];
				}
				if (TempexitData[EMDT_Vc] == 1 and inVelV[index][k] >= InvalidCode)
				{
					outData.arrVelV[i][j][k] = (inVelV[index][k] - TempOffsetMap[EMDT_Vc]) * 1.0 / TempScaleMap[EMDT_Vc];
				}
			}
		}
	}

	if (TempFileRead != nullptr)
	{
		fclose(TempFileRead);
		TempFileRead = nullptr;
	}

}


/// <summary>
///  新标准格式数据解析
/// </summary>
/// <param name="fileName">文件路径</param>
/// 返回：空
void ReadRadarData::Impl_ReadRadarData_ReadNewStandard(string fileName)
{
	NewGenericHeader TempGenericheader;
	NewSiteConfig TempSiteConfig;
	NewTaskConfig TempTaskConfig;
	NewBeamConfig TempBeamConfig;
	NewSubPulseConfig TempSubpulseConfig;
	FILE* TempFileRead = fopen(fileName.c_str(), "rb");
	if (TempFileRead == nullptr)
	{
		cout << "open file error, file name:" << fileName.c_str() << endl;
		exit(-1);
	}
	fread(&TempGenericheader, sizeof(NewGenericHeader), 1, TempFileRead);

	//if (TempGenericheader.flag != NewMagicFlag)
	//{
	//	cout << "open file error, file name:" << fileName.c_str() << endl;
	//	fclose(TempFileRead);
	//	TempFileRead = nullptr;
	//	exit(-1);
	//}
	fread(&TempSiteConfig, sizeof(NewSiteConfig), 1, TempFileRead);
	fread(&TempTaskConfig, sizeof(NewTaskConfig), 1, TempFileRead);

	int32_t tmpRayOrder = TempTaskConfig.RayOrder;

	//获取仰角层数
	RadarData::set_iEl(TempTaskConfig.CutNumber);
	int data_El = RadarData::get_iEl();
	//获取波位数
	int TempBeamPosNum = TempTaskConfig.ScanBeamNumber;
	//获取偏振类型
	int TempPolarization = TempTaskConfig.Polarization;
	//空过扫描配置块
	for (int i = 0; i < TempBeamPosNum; i++)
	{
		fread(&TempBeamConfig, sizeof(NewBeamConfig), 1, TempFileRead);
		//cout << "BeamIndex == " << TempBeamConfig.BeamIndex <<"	TempBeamConfig.TxBeamDirect == "<< TempBeamConfig.TxBeamDirect << endl;
		for (int j = 0; j < SubPulseNum; j++)
		{
			fread(&TempSubpulseConfig, sizeof(NewSubPulseConfig), 1, TempFileRead);
		}
	}
	//获取仰角数据，以及探测点数
	vector<float>& data_ElList = RadarData::get_cite_elList();
	for (int i = 0; i < data_El; i++)
	{
		NewCutConfig TempCutConfig;
		fread(&TempCutConfig, sizeof(NewCutConfig), 1, TempFileRead);
		data_ElList.emplace_back(TempCutConfig.RxBeamElv);
		GlobalParam::RadarMode = TempCutConfig.RadarMode;
		//cout << TempCutConfig.InitPhidp << endl;
	}
	vector<int>& data_el_rangeList = RadarData::get_cite_el_rangeList();
	data_el_rangeList.resize(data_El);
	int& data_Az(RadarData::get_cite_iAz());
	int& data_Range(RadarData::get_cite_iRange());
	vector<vector<float>>& data_el_azList = RadarData::get_cite_el_azList();
	data_el_azList.resize(data_El);
	vector<unsigned char*> inDbz, inDbzc, inVel_char, inVelV, inWid, inWidV, inZdr, inCc, inSnr, indbt;
	vector<short*> inDp, inLdr;
	vector<char*> inKdp;

	bool TempSnrOrDbz(false), TempDbtOrDbz(false), TempVelVFlag(false);
	int TempMomentHeadDataType(0), TempMomentHeadLength(0);
	map<int, int> TempNewScaleMap, TempNewOffsetMap;

	map<int, int > TempexitData;
	for (int i = 0; i < 64; i++)
	{
		TempexitData[i] = 0;
	}
	std::map <int, vector<float> > tempRadarData;//存储char类型雷达数据
	while (1)
	{
		NewRadialHeader radialHeader;
		fread(&radialHeader, sizeof(NewRadialHeader), 1, TempFileRead);
		// 方位角
		data_el_azList[radialHeader.ElevationNumber - 1].emplace_back(radialHeader.Azimuth);
		//第一个仰角统计方位角和方位个数
		if (radialHeader.ElevationNumber == 1)
		{
			data_Az++;
			/*解析重频标志 -- */
			int prf = 1;
			if (radialHeader.PRFFlag == PRF_FLAG_Value1)
				prf = 1;
			else if (radialHeader.PRFFlag == PRF_FLAG_Value2)
				prf = 2;
			vector<int>& data_velLable = RadarData::get_cite_velLabel();
			data_velLable.emplace_back(prf);
		}
		for (int l = 0; l < radialHeader.MomentNumber; l++)
		{
			NewMomentHeader momentHeader;
			fread(&momentHeader, sizeof(NewMomentHeader), 1, TempFileRead);
			TempMomentHeadDataType = momentHeader.DataType;
			TempMomentHeadLength = momentHeader.Length;
			TempNewScaleMap[TempMomentHeadDataType] = momentHeader.Scale;
			TempNewOffsetMap[TempMomentHeadDataType] = momentHeader.Offset;
			data_Range = TempMomentHeadLength / momentHeader.BinLength;
			data_el_rangeList[radialHeader.ElevationNumber - 1] = data_Range;

			TempexitData[momentHeader.DataType] = 1;
			std::vector<float> ret(data_Range);
			if (momentHeader.BinLength == 1)
			{
				std::vector<unsigned char> chardata(data_Range);
				fread(chardata.data(), TempMomentHeadLength, 1, TempFileRead);
				std::transform(chardata.begin(), chardata.end(), ret.begin(),
					[momentHeader](unsigned char value) {
						return value >= InvalidCode ? static_cast<float>((value - momentHeader.Offset) * 1.0 / momentHeader.Scale) : NanValue;
					});
			}
			else
			{
				std::vector<unsigned short> shortdata(data_Range);
				fread(shortdata.data(), TempMomentHeadLength, 1, TempFileRead);
				std::transform(shortdata.begin(), shortdata.end(), ret.begin(),
					[momentHeader](unsigned short value) {
						return value >= InvalidCode ? static_cast<float>((value - momentHeader.Offset) * 1.0 / momentHeader.Scale) : NanValue;
					});
			}
			tempRadarData[TempMomentHeadDataType].insert(tempRadarData[TempMomentHeadDataType].end(), ret.begin(), ret.end());
		}
		if (radialHeader.RadialState == ERST_Max || radialHeader.RadialState == ERST_ScanEnd)
		{
			break;
		}
	}
	// 方位角度修正
	float azOffset = GlobalParam::azOffsetRaw;
	for (auto& azList : data_el_azList)
	{
		std::transform(azList.begin(), azList.end(), azList.begin(),
			[azOffset](float value)
			{
				value += azOffset;
				if (value >= 360)
				{
					value -= 360;
				}
				else if (value < 0)
				{
					value += 360;
				}
				return value;
			});
	}

	RadarData::set_iAz(data_el_azList[0].size());
	RadarData::set_iRange(data_el_rangeList[0]);

	int tmpAzNum = get_cite_iAz();


	std::unordered_map<int, std::vector<std::vector<std::vector<float>>>> tmpDataMap(tempRadarData.size());

	for (const auto& entry : tempRadarData)
	{
		auto& vec3 = tmpDataMap[entry.first];
		vec3.resize(data_El);
		for (int32_t i = 0; i < data_El; ++i)
		{
			auto& vec2 = vec3[i];
			vec2.resize(tmpAzNum);
			for (int32_t j = 0; j < tmpAzNum; ++j)
			{
				vec2[j].resize(data_el_rangeList[i]);
			}
		}
	}

	int gapnum = 0;
	if (tmpRayOrder == 0)
	{
		// 先径向后方位
		int sum = std::accumulate(data_el_rangeList.begin(), data_el_rangeList.end(), 0);
#pragma omp parallel for
		for (int i = 0; i < tmpAzNum; i++)
		{
			int32_t tmpRange = 0;
			for (int j = 0; j < data_El; j++)
			{
				size_t index = gapnum + tmpRange;
				for (auto iter = tempRadarData.begin(); iter != tempRadarData.end(); iter++)
				{
					std::copy(tempRadarData[iter->first].begin() + index, tempRadarData[iter->first].begin() + index + data_el_rangeList[j], tmpDataMap[iter->first][j][i].begin());
				}
				tmpRange += data_el_rangeList[j];
			}
			gapnum += sum;
		}
	}
	else
	{
		// 先方位角后径向
		for (int i = 0; i < data_El; i++)
		{
			for (int j = 0; j < tmpAzNum; j++)
			{
				size_t index = gapnum + j * data_el_rangeList[i];
				for (auto iter = tempRadarData.begin(); iter != tempRadarData.end(); iter++)
				{
					std::copy(tempRadarData[iter->first].begin() + index, tempRadarData[iter->first].begin() + index + data_el_rangeList[i], tmpDataMap[iter->first][i][j].begin());
				}
			}
			gapnum += tmpAzNum * data_el_rangeList[i];
		}
	}

	SVariableData& outData = RadarData::get_cite_data();
	InitializeVec3<float>(outData.arrDbz, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrDbzV, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrVel, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrVelV, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrWid, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrWidV, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrCc, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrZdr, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrZdrV, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrDp, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrKdp, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrSnr, data_El, data_Az, data_Range);
	InitializeVec3<float>(outData.arrDbt, data_El, data_Az, data_Range);

	for (const auto& entry : tmpDataMap)
	{
		auto& vec3 = tmpDataMap[entry.first];
		for (int32_t i = 0; i < data_El; ++i)
		{
			auto& vec2 = vec3[i];
			for (int32_t j = 0; j < tmpAzNum; ++j)
			{
				vec2[j].resize(data_el_rangeList[0], NanValue);
			}
		}
	}

	if (TempexitData[EMDT_dBT] == 1) outData.arrDbt = tmpDataMap[EMDT_dBT];
	if (TempexitData[EMDT_dBZ] == 1) outData.arrDbz = tmpDataMap[EMDT_dBZ];
	if (TempexitData[EMDT_V] == 1) outData.arrVel = tmpDataMap[EMDT_V];
	if (TempexitData[EMDT_W] == 1) outData.arrWid = tmpDataMap[EMDT_W];
	if (TempexitData[EMDT_ZDR] == 1) outData.arrZdr = tmpDataMap[EMDT_ZDR];
	if (TempexitData[EMDT_CC] == 1) outData.arrCc = tmpDataMap[EMDT_CC];
	if (TempexitData[EMDT_DP] == 1) outData.arrDp = tmpDataMap[EMDT_DP];
	if (TempexitData[EMDT_KDP] == 1) outData.arrKdp = tmpDataMap[EMDT_KDP];
	if (TempexitData[EMDT_SNRH] == 1) outData.arrSnr = tmpDataMap[EMDT_SNRH];
	if (TempexitData[EMDT_Zc] == 1)outData.arrDbzV = tmpDataMap[EMDT_Zc];
	if (TempexitData[EMDT_Vc] == 1)outData.arrVelV = tmpDataMap[EMDT_Vc];
	if (TempexitData[EMDT_Wc] == 1)outData.arrWidV = tmpDataMap[EMDT_Wc];
	if (TempexitData[EMDT_ZDRc] == 1)outData.arrZdrV = tmpDataMap[EMDT_ZDRc];
	if (TempFileRead != nullptr)
	{
		fclose(TempFileRead);
		TempFileRead = nullptr;
	}
}