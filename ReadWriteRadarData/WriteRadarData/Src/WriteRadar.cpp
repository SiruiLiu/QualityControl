#include "WriteRadar.h"
#include <zip.h>
using namespace::std::chrono;
/// <summary>
///  标准格式数据写出
/// </summary>
/// <param name="writeJsonObj">写出参数构建的JSON对象</param>
/// <param name="isFormNew">源数据是否为新格式</param>
/// <param name="factor">定标值</param>				暂定为形参传入, 参数模块完成后，定义为全局变量, 可改为函数内部直接获取	
/// <param name="noise">底噪</param>					同上	
/// <param name="fileName">外部配置参数获取</param>
/// <param name="fileType">文件类型</param>
/// <param name="VelFlag"></param>
/// 返回：空
void WriteRadarData::Impl_WriteRadarData_WriteCanNewStandard(SVariableData& data_RadarData, json writeJsonObj, bool isFormNew, string fileName, string fileType)
{
	//if (fileType == "can")
	//{
	//	vector<int>& data_el_rangeList = RadarData::get_cite_el_rangeList();
	//	vector<float> date_elList = RadarData::get_elList();
	//	Impl_WriteRadarData_RangeFilter(date_elList, data_el_rangeList, Define_Range_Limit);
	//}
	NewGenericHeader TempGenericheader;
	NewSiteConfig TempSiteConfig;
	NewTaskConfig TempTaskConfig;
	vector < NewBeamConfig> TempBeamConfig;
	NewSubPulseConfig TempSubpulseConfig;
	vector<NewCutConfig> TempAllnewcutconfig;
	int TempSingleOrDual = GlobalParam::in_out_index != 0 ? (int)EPT_Dual : EPT_Single;

	/*通过json文件获取所有信息，并写入标准数据头*/
	Impl_WriteRadarData_WriteNewDataFormat(TempGenericheader, TempSiteConfig, TempTaskConfig, TempBeamConfig, TempSubpulseConfig, TempAllnewcutconfig, writeJsonObj, fileType);

	vector<int> data_beamNumList = get_beamNumList();
	int TempBeamNumListSize = static_cast<int>(data_beamNumList.size());
	/*获取每一个仰角对应波位情况*/
	map<int, int> ElindexBeamPos;
	int index = 0;
	for (size_t i = 0; i < TempBeamNumListSize; i++)
	{
		for (int j = 0; j < data_beamNumList[i]; j++)
		{
			ElindexBeamPos[index] = i;
			index++;
		}
	}


	vector<PosELBegEnd> PosELBegEndVec(TempBeamNumListSize);
	vector<float> ZdrCalibrateVec(TempBeamNumListSize, 0.0f);
	vector<float> PhidpCalibrateVec(TempBeamNumListSize, 0.0f);

	/*获取每一个波位对应开始、结束仰角下标，< */
	PosELBegEndVec[0].Begindex = 0;
	PosELBegEndVec[0].Endindex = data_beamNumList[0];
	for (int i = 1; i < TempBeamNumListSize; i++)
	{
		PosELBegEndVec[i].Begindex = PosELBegEndVec[i - 1].Endindex;
		PosELBegEndVec[i].Endindex = PosELBegEndVec[i - 1].Endindex + data_beamNumList[i];
	}


	int data_iEl(RadarData::get_iEl()), data_iAz(RadarData::get_iAz()), data_iRange(RadarData::get_iRange());

	for (int i = 0; i < ZdrCalibrateVec.size(); i++)
	{
		int num = PosELBegEndVec[i].Endindex - PosELBegEndVec[i].Begindex;
		if (PosELBegEndVec[i].Endindex < GlobalParam::ZdrCalibrationList.size() && PosELBegEndVec[i].Endindex < GlobalParam::PhidpInitList.size())
		{
			ZdrCalibrateVec[i] = static_cast<float>(accumulate(GlobalParam::ZdrCalibrationList.begin() + PosELBegEndVec[i].Begindex, GlobalParam::ZdrCalibrationList.begin() + PosELBegEndVec[i].Endindex, 0.0) / num * 1.0);
			PhidpCalibrateVec[i] = static_cast<float>(accumulate(GlobalParam::PhidpInitList.begin() + PosELBegEndVec[i].Begindex, GlobalParam::PhidpInitList.begin() + PosELBegEndVec[i].Endindex, 0.0) / num * 1.0);
		}
	}

	/*计算波位内Zdr、Phidp的均值*/

	int az_num = 0, az_index_max = 0, rhiMode = writeJsonObj["MODE"]["RhiFlag"];
	if (rhiMode == 0)
	{
		az_num = 1;
		az_index_max = data_iAz;
	}
	else if (rhiMode == 1)
	{
		az_num = data_iAz;
		az_index_max = 1;
	}

	for (int rhi_index = 0; rhi_index < az_num; rhi_index++)
	{
		//打开输出文件
		FILE* file_out = file_out = fopen(fileName.c_str(), "wb+");;
		//写出通用头块
		if (fwrite(&TempGenericheader, sizeof(NewGenericHeader), 1, file_out) != 1)
		{
			cout << "The out data error (通用头)!!" << endl;
			exit(-1);
		}
		//写出站点配置块
		if (fwrite(&TempSiteConfig, sizeof(NewSiteConfig), 1, file_out) != 1)
		{
			cout << "The out data error (站点配置)!!" << endl;
			exit(-1);
		}
		//写出任务配置块
		if (fwrite(&TempTaskConfig, sizeof(NewTaskConfig), 1, file_out) != 1)
		{
			cout << "The out data error (任务配置)!!" << endl;
			exit(-1);
		}

		vector<int>& data_el_rangeList = RadarData::get_cite_el_rangeList();

		if (fileType == "can")
		{
			for (int i = 0; i < data_el_rangeList.size(); i++)
			{
				data_el_rangeList[i] = data_el_rangeList[0];
			}
		}

		//写出扫描波束模块
		int TempWidth = TempSubpulseConfig.SubPulseWidth;
		for (int i = 0; i < TempTaskConfig.ScanBeamNumber; i++)
		{
			if (fwrite(&TempBeamConfig[i], sizeof(NewBeamConfig), 1, file_out) != 1)
			{
				cout << "The out data error (扫描配置)!!" << endl;
				exit(-1);
			}
			if (TempSingleOrDual == EPT_Single)
			{
				for (int son = 0; son < 4; son++)
				{
					TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
					TempSubpulseConfig.HorNoise = GlobalParam::BasicNoise;
					TempSubpulseConfig.VerNoise = GlobalParam::BasicNoise;
					TempSubpulseConfig.HorCalibration = GlobalParam::BasicFactor;
					TempSubpulseConfig.VerCalibration = GlobalParam::BasicFactor;
					TempSubpulseConfig.ZdrCalibrate = ZdrCalibrateVec[i];
					TempSubpulseConfig.PhidpCalibrate = PhidpCalibrateVec[i];
					TempSubpulseConfig.LdrCalibrate = -25;
					if (fwrite(&TempSubpulseConfig, sizeof(NewSubPulseConfig), 1, file_out) != 1)
					{
						cout << "The out data error (扫描配置)!!" << endl;
						exit(-1);
					}
				}
			}
			else if (TempSingleOrDual == EPT_Dual)
			{
				TempSubpulseConfig.HorNoise = GlobalParam::BasicNoise;
				TempSubpulseConfig.VerNoise = GlobalParam::BasicNoise;
				TempSubpulseConfig.HorCalibration = GlobalParam::BasicFactor;
				TempSubpulseConfig.VerCalibration = GlobalParam::BasicFactor;
				TempSubpulseConfig.ZdrCalibrate = ZdrCalibrateVec[i];
				TempSubpulseConfig.PhidpCalibrate = PhidpCalibrateVec[i];
				TempSubpulseConfig.LdrCalibrate = -25;

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0] - GlobalParam::in_out_index;
				if (fwrite(&TempSubpulseConfig, sizeof(NewSubPulseConfig), 1, file_out) != 1)
				{
					cout << "The out data error (扫描配置)!!" << endl;
					exit(-1);
				}

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthNarrow1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = GlobalParam::in_out_index;
				if (fwrite(&TempSubpulseConfig, sizeof(NewSubPulseConfig), 1, file_out) != 1)
				{
					cout << "The out data error (扫描配置)!!" << endl;
					exit(-1);
				}

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0];
				if (fwrite(&TempSubpulseConfig, sizeof(NewSubPulseConfig), 1, file_out) != 1)
				{
					cout << "The out data error (扫描配置)!!" << endl;
					exit(-1);
				}

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0];
				if (fwrite(&TempSubpulseConfig, sizeof(NewSubPulseConfig), 1, file_out) != 1)
				{
					cout << "The out data error (扫描配置)!!" << endl;
					exit(-1);
				}
			}
		}
		//写出扫描配置块
		for (int i = 0; i < data_iEl; i++)
		{
			TempAllnewcutconfig[i].TxBeamIndex = ElindexBeamPos[i] + 1;
			TempAllnewcutconfig[i].TxBeamGain = TempBeamConfig[ElindexBeamPos[i]].TxBeamGain;
			if (fwrite(&TempAllnewcutconfig[i], sizeof(NewCutConfig), 1, file_out) != 1)
			{
				cout << "The out data error (扫描配置)!!" << endl;
				exit(-1);
			}
		}

		int TempAllLength = data_iEl * data_iAz * data_iRange;
		//写出数据
		unsigned char* out_dbzV = new unsigned char[TempAllLength];
		unsigned char* out_dbzVV = new unsigned char[TempAllLength];
		unsigned char* out_velV = new unsigned char[TempAllLength];
		unsigned char* out_velHV = new unsigned char[TempAllLength];
		unsigned char* out_widV = new unsigned char[TempAllLength];
		unsigned char* out_widVV = new unsigned char[TempAllLength];
		unsigned char* out_ccV = new unsigned char[TempAllLength];
		unsigned char* out_zdrV = new unsigned char[TempAllLength];
		unsigned short* out_dpV = new unsigned short[TempAllLength];
		unsigned char* out_kdpV = new unsigned char[TempAllLength];
		unsigned short* out_ldr = new unsigned short[TempAllLength];
		unsigned char* out_snrH = new unsigned char[TempAllLength];
		unsigned char* out_dbt = new unsigned char[TempAllLength];
		unsigned char* vec_zdrv = new unsigned char[TempAllLength];
		// 速度退模糊标志
		unsigned char* Out_VelFlag = new unsigned char[TempAllLength];
		//SVariableData data_RadarData = RadarData::get_data();//TODO：是否提取为参数输入
#pragma omp parallel for 
		for (int i = 0; i < data_iEl; i++)
		{
			for (int j = 0; j < data_iAz; j++)
			{
				for (int k = 0; k < data_el_rangeList[i]; k++)
				{
					//所有数据按照对应的压缩比例和偏移量进行编码
					size_t index = i * data_iAz * data_iRange + j * data_iRange + k;
					if (data_RadarData.arrDbz[i][j][k] != NanValue)
					{
						if (data_RadarData.arrDbz[i][j][k] > 90)
							data_RadarData.arrDbz[i][j][k] = 90;
						*(out_dbzV + index) = data_RadarData.arrDbz[i][j][k] * NewScale["dbz"] + NewOffset["dbz"];
					}
					else
					{
						*(out_dbzV + index) = EEIV_Single;
					}
					if (data_RadarData.arrDbzV[i][j][k] != NanValue)
					{
						if (data_RadarData.arrDbzV[i][j][k] > 90)
							data_RadarData.arrDbzV[i][j][k] = 90;
						*(out_dbzVV + index) = data_RadarData.arrDbzV[i][j][k] * NewScale["zc"] + NewOffset["zc"];
					}
					else
					{
						*(out_dbzVV + index) = EEIV_Single;
					}
					if (data_RadarData.arrVel[i][j][k] != NanValue)
					{
						if (data_RadarData.arrVel[i][j][k] > 60)
							data_RadarData.arrVel[i][j][k] = 60;
						if (data_RadarData.arrVel[i][j][k] < -60)
							data_RadarData.arrVel[i][j][k] = -60;
						*(out_velV + index) = round(data_RadarData.arrVel[i][j][k] * NewScale["v"] + NewOffset["v"]);
					}
					else
					{
						*(out_velV + index) = EEIV_Single;
					}
					/*写出垂直速度*/
					if (data_RadarData.arrVelV[i][j][k] != NanValue)
					{
						*(out_velHV + index) = data_RadarData.arrVelV[i][j][k] * NewScale["vc"] + NewOffset["vc"];
					}
					else
					{
						*(out_velHV + index) = EEIV_Single;
					}
					if (data_RadarData.arrWid[i][j][k] != NanValue)
					{
						*(out_widV + index) = data_RadarData.arrWid[i][j][k] * NewScale["w"] + NewOffset["w"];
					}
					else
					{
						*(out_widV + index) = EEIV_Single;
					}
					if (data_RadarData.arrWidV[i][j][k] != NanValue)
					{
						*(out_widVV + index) = data_RadarData.arrWidV[i][j][k] * NewScale["wc"] + NewOffset["wc"];
					}
					else
					{
						*(out_widVV + index) = EEIV_Single;
					}
					if (data_RadarData.arrCc[i][j][k] != NanValue)
					{
						if (data_RadarData.arrCc[i][j][k] > 1.2)
							data_RadarData.arrCc[i][j][k] = 1.2;
						*(out_ccV + index) = data_RadarData.arrCc[i][j][k] * NewScale["cc"] + NewOffset["cc"];
					}
					else
					{
						*(out_ccV + index) = EEIV_Single;
					}
					if (data_RadarData.arrZdr[i][j][k] != NanValue)
					{
						if (data_RadarData.arrZdr[i][j][k] > 7.8)
							data_RadarData.arrZdr[i][j][k] = 7.8;
						if (data_RadarData.arrZdr[i][j][k] < -8)
							data_RadarData.arrZdr[i][j][k] = -8;
						*(out_zdrV + index) = data_RadarData.arrZdr[i][j][k] * NewScale["zdr"] + NewOffset["zdr"];
					}
					else
					{
						*(out_zdrV + index) = EEIV_Single;
					}
					if (data_RadarData.arrZdrV[i][j][k] != NanValue)
					{
						if (data_RadarData.arrZdrV[i][j][k] > 7.8)
							data_RadarData.arrZdrV[i][j][k] = 7.8;
						if (data_RadarData.arrZdrV[i][j][k] < -8)
							data_RadarData.arrZdrV[i][j][k] = -8;
						*(vec_zdrv + index) = data_RadarData.arrZdrV[i][j][k] * NewScale["zdrc"] + NewOffset["zdrc"];
					}
					else
					{
						*(vec_zdrv + index) = EEIV_Single;
					}
					if (data_RadarData.arrDp[i][j][k] != NanValue)
					{
						float TempDp = data_RadarData.arrDp[i][j][k];
						/*TempDp = (TempDp + 30.0) < 0 ? 0 : TempDp + 30.0;*/
						*(out_dpV + index) = TempDp * NewScale["dp"] + NewOffset["dp"];
					}
					else
					{
						*(out_dpV + index) = EEIV_Single;
					}
					if (data_RadarData.arrKdp[i][j][k] != NanValue)
					{
						if (data_RadarData.arrKdp[i][j][k] > 20)
							data_RadarData.arrKdp[i][j][k] = 20;
						if (data_RadarData.arrKdp[i][j][k] < -5)
							data_RadarData.arrKdp[i][j][k] = 0;
						*(out_kdpV + index) = data_RadarData.arrKdp[i][j][k] * NewScale["kdp"] + NewOffset["kdp"];
					}
					else
					{
						*(out_kdpV + index) = EEIV_Single;
					}
					/*SnrH*/
					if (data_RadarData.arrSnr[i][j][k] != NanValue)
					{
						*(out_snrH + index) = data_RadarData.arrSnr[i][j][k] * NewScale["snrh"] + NewOffset["snrh"];
					}
					else
					{
						*(out_snrH + index) = EEIV_Single;
					}
					//dbt数据写出
					if (data_RadarData.arrDbt[i][j][k] != NanValue)
					{
						*(out_dbt + index) = data_RadarData.arrDbt[i][j][k] * NewScale["dbt"] + NewOffset["dbt"];
					}
					else
					{
						*(out_dbt + index) = EEIV_Single;
					}
				}
			}
		}

		int dataByte = 0, Data_num = 0;
		vector<string> Comment_Data_Name;
		json TempObj;
		if (GlobalParam::Polarization == EPT_HoriAndVert || GlobalParam::Polarization == EPT_HoriOrVert)
		{
			TempObj = writeJsonObj["METEOROLOGYCHARACTER"]["Dual"];
		}
		else
		{
			TempObj = writeJsonObj["METEOROLOGYCHARACTER"]["Dual"];
		}
		for (int i = 0; i < TempObj[fileType].size(); i++)
		{
			Comment_Data_Name.emplace_back(TempObj[fileType][i]);
		}
		/*字节个数*/
		for (int i = 0; i < Comment_Data_Name.size(); i++)
		{
			dataByte += NewBinLength[Comment_Data_Name[i]];
		}
		Data_num = Comment_Data_Name.size();

		/*根据扫描时间计算波位时间均值*/
		float AzTime = GlobalParam::TimeResolution * 1.0 / az_index_max * 1.0;
		vector<float> PosTime(TempTaskConfig.ScanBeamNumber);
		float AzPosBegtime = AzTime / TempTaskConfig.ScanBeamNumber * 1.0;
		for (int i = 0; i < PosTime.size(); i++)
		{
			PosTime[i] = AzPosBegtime * (i + 1);
		}

		vector<int> data_velLabel = RadarData::get_velLabel();
		vector<float> data_elList = RadarData::get_elList();
		vector<vector<float>> data_el_azList = RadarData::get_el_azList();
		/*数据的写出*/
		for (int i = 0; i < data_iEl; i++)
		{
			for (int j = 0; j < az_index_max; j++)
			{
				if (rhiMode == 1)
				{
					j = rhi_index;
				}
				//初始化数据头
				NewRadialHeader radialHeader;
				/*写入重频标志*/
				if (data_velLabel.size() > j)
					radialHeader.PRFFlag = MapPRFflag[data_velLabel[j]];

				radialHeader.RadialState = ERST_Mid;

				/*体扫的判断*/
				if (i == 0 && j == 0)
				{
					radialHeader.RadialState = ERST_ScanBegin;
				}
				else if (i == data_iEl - 1 && j == data_iAz - 1)
				{
					radialHeader.RadialState = ERST_ScanEnd;
				}
				else if (j == 0)
				{
					radialHeader.RadialState = ERST_azBegin;
				}
				else if (j == data_iAz - 1)
				{
					radialHeader.RadialState = ERST_azEnd;
				}

				/*计算该方位的时间*/
				float correctaztime = PosTime[ElindexBeamPos[i]] + j * AzTime;
				double fraction, integer;
				fraction = modf(correctaztime, &integer);
				DateOperation TempDataOper;
				//radialHeader.Seconds = TempDataOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds + int(integer) - GlobalParam::TimeResolution));
				radialHeader.Seconds = TempDataOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds + int(integer)));
				radialHeader.Microseconds = fraction * SecondsToMicrosecond;
				radialHeader.HorizontalEstimatedNoise = GlobalParam::BasicNoise * Noise_Scale;
				radialHeader.VerticalEstimatedNoise = GlobalParam::BasicNoise * Noise_Scale;

				radialHeader.SequenceNumber = i * data_iAz + j + 1;
				radialHeader.RadialNumber = j + 1;
				radialHeader.ElevationNumber = i + 1;
				radialHeader.Azimuth = data_el_azList[i][j];
				radialHeader.Elevation = data_elList[i];
				//cout << "radialHeader.ElevationNumber == "<< radialHeader.ElevationNumber<< radialHeader.Elevation << endl;
				radialHeader.ScanBeamIndex = ElindexBeamPos[i] + 1;

				radialHeader.LengthData = data_el_rangeList[i] * dataByte + sizeof(NewMomentHeader) * Data_num;
				radialHeader.MomentNumber = Data_num;
				//写出数据头
				if (fwrite(&radialHeader, sizeof(NewRadialHeader), 1, file_out) != 1)
				{
					cout << "The out data error (径向头块)!!" << endl;
					exit(-1);
				}
				//写出所有的数据头和数据
				string strCommentDataNaem;
				for (int l = 0; l < Comment_Data_Name.size(); l++)
				{
					strCommentDataNaem = Comment_Data_Name[l];
					if (!Impl_WriteRadarData_CheckCharacterParam(strCommentDataNaem))
						continue;
					NewMomentHeader momentHeader;
					momentHeader.DataType = MomentDataType[strCommentDataNaem];
					momentHeader.Scale = NewScale[strCommentDataNaem];
					momentHeader.Offset = NewOffset[strCommentDataNaem];
					momentHeader.BinLength = NewBinLength[strCommentDataNaem];
					momentHeader.Length = data_el_rangeList[i] * momentHeader.BinLength;
					if (fwrite(&momentHeader, sizeof(NewMomentHeader), 1, file_out) != 1)
					{
						cout << "The out data error (径向数据头)!!" << endl;
						exit(-1);
					}
					if (momentHeader.DataType == 0)
					{
						fwrite((Out_VelFlag + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					if (momentHeader.DataType == EMDT_dBT)
					{
						fwrite((out_dbt + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_dBZ)//写入强度的径向数据
					{
						fwrite((out_dbzV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_Zc)//写入强度的径向数据
					{
						fwrite((out_dbzVV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_V)//写入速度的径向数据
					{
						fwrite((out_velV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_W)//写入谱宽的径向数据
					{
						fwrite((out_widV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_Wc)//写入谱宽的径向数据
					{
						fwrite((out_widVV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_ZDR)//写入差分反射率的径向数据
					{
						fwrite((out_zdrV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_ZDRc)//写入差分反射率的径向数据
					{
						fwrite((vec_zdrv + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_CC)//写入相关系数的径向数据
					{
						fwrite((out_ccV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_DP)//写入差分相移的径向数据
					{
						fwrite((out_dpV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned short), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_KDP)
					{
						fwrite((out_kdpV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_SNRH)
					{
						fwrite((out_snrH + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_Vc)
					{
						fwrite((out_velHV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
				}
			}
		}
		fclose(file_out);
		file_out = nullptr;
	}
}


void WriteRadarData::Impl_WriteRadarData_WriteRawNewStandard(SVariableData& data_RadarData, json writeJsonObj, string fileName, string fileType)
{
	NewGenericHeader TempGenericheader;
	NewSiteConfig TempSiteConfig;
	NewTaskConfig TempTaskConfig;
	vector < NewBeamConfig> TempBeamConfig;
	NewSubPulseConfig TempSubpulseConfig;
	vector<NewCutConfig> TempAllnewcutconfig;
	int TempSingleOrDual = GlobalParam::in_out_index != 0 ? (int)EPT_Dual : EPT_Single;

	/*通过json文件获取所有信息，并写入标准数据头*/
	Impl_WriteRadarData_WriteNewDataFormat(TempGenericheader, TempSiteConfig, TempTaskConfig, TempBeamConfig, TempSubpulseConfig, TempAllnewcutconfig, writeJsonObj, fileType);
	TempGenericheader.NewOldFlag = 1;
	vector<int> data_beamNumList = get_beamNumList();
	int TempBeamNumListSize = data_beamNumList.size();
	/*获取每一个仰角对应波位情况*/
	map<int, int> ElindexBeamPos;
	int index = 0;
	for (int i = 0; i < TempBeamNumListSize; i++)
	{
		for (int j = 0; j < data_beamNumList[i]; j++)
		{
			ElindexBeamPos[index] = i;
			index++;
		}
	}

	vector<PosELBegEnd> PosELBegEndVec(TempBeamNumListSize);
	vector<float> ZdrCalibrateVec(TempBeamNumListSize);
	vector<float> PhidpCalibrateVec(TempBeamNumListSize);

	/*获取每一个波位对应开始、结束仰角下标，< */
	PosELBegEndVec[0].Begindex = 0;
	PosELBegEndVec[0].Endindex = data_beamNumList[0];
	for (int i = 1; i < TempBeamNumListSize; i++)
	{
		PosELBegEndVec[i].Begindex = PosELBegEndVec[i - 1].Endindex;
		PosELBegEndVec[i].Endindex = PosELBegEndVec[i - 1].Endindex + data_beamNumList[i];
	}

	int data_iEl(RadarData::get_iEl()), data_iAz(RadarData::get_iAz()), data_iRange(RadarData::get_iRange());

	for (int i = 0; i < ZdrCalibrateVec.size(); i++)
	{
		int num = PosELBegEndVec[i].Endindex - PosELBegEndVec[i].Begindex;
		ZdrCalibrateVec[i] = accumulate(GlobalParam::ZdrCalibrationList.begin() + PosELBegEndVec[i].Begindex, GlobalParam::ZdrCalibrationList.begin() + PosELBegEndVec[i].Endindex, 0.0) / num * 1.0;
		PhidpCalibrateVec[i] = accumulate(GlobalParam::PhidpInitList.begin() + PosELBegEndVec[i].Begindex, GlobalParam::PhidpInitList.begin() + PosELBegEndVec[i].Endindex, 0.0) / num * 1.0;
	}

	/*计算波位内Zdr、Phidp的均值*/

	int az_num = 0, az_index_max = 0, rhiMode = writeJsonObj["MODE"]["RhiFlag"];
	if (rhiMode == 0)
	{
		az_num = 1;
		az_index_max = data_iAz;
	}
	else if (rhiMode == 1)
	{
		az_num = data_iAz;
		az_index_max = 1;
	}

	for (int rhi_index = 0; rhi_index < az_num; rhi_index++)
	{
		//打开输出文件
		FILE* file_out = file_out = fopen(fileName.c_str(), "wb+");
		//写出通用头块
		if (fwrite(&TempGenericheader, sizeof(NewGenericHeader), 1, file_out) != 1)
		{
			cout << "The out data error (通用头)!!" << endl;
			exit(-1);
		}
		//写出站点配置块
		if (fwrite(&TempSiteConfig, sizeof(NewSiteConfig), 1, file_out) != 1)
		{
			cout << "The out data error (站点配置)!!" << endl;
			exit(-1);
		}
		//写出任务配置块
		if (fwrite(&TempTaskConfig, sizeof(NewTaskConfig), 1, file_out) != 1)
		{
			cout << "The out data error (任务配置)!!" << endl;
			exit(-1);
		}

		vector<int>& data_el_rangeList = RadarData::get_cite_el_rangeList();


		if (fileType == "can")
		{
			for (int i = 0; i < data_el_rangeList.size(); i++)
			{
				data_el_rangeList[i] = data_el_rangeList[0];
			}
		}


		//写出扫描波束模块
		int TempWidth = TempSubpulseConfig.SubPulseWidth;
		for (int i = 0; i < TempTaskConfig.ScanBeamNumber; i++)
		{
			if (fwrite(&TempBeamConfig[i], sizeof(NewBeamConfig), 1, file_out) != 1)
			{
				cout << "The out data error (扫描配置)!!" << endl;
				exit(-1);
			}
			if (TempSingleOrDual == EPT_Single)
			{
				for (int son = 0; son < 4; son++)
				{
					TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
					TempSubpulseConfig.HorNoise = GlobalParam::BasicNoise;
					TempSubpulseConfig.VerNoise = GlobalParam::BasicNoise;
					TempSubpulseConfig.HorCalibration = GlobalParam::BasicFactor;
					TempSubpulseConfig.VerCalibration = GlobalParam::BasicFactor;
					TempSubpulseConfig.ZdrCalibrate = ZdrCalibrateVec[i];
					TempSubpulseConfig.PhidpCalibrate = PhidpCalibrateVec[i];
					TempSubpulseConfig.LdrCalibrate = -25;
					if (fwrite(&TempSubpulseConfig, sizeof(NewSubPulseConfig), 1, file_out) != 1)
					{
						cout << "The out data error (扫描配置)!!" << endl;
						exit(-1);
					}
				}
			}
			else if (TempSingleOrDual == EPT_Dual)
			{
				TempSubpulseConfig.HorNoise = GlobalParam::BasicNoise;
				TempSubpulseConfig.VerNoise = GlobalParam::BasicNoise;
				TempSubpulseConfig.HorCalibration = GlobalParam::BasicFactor;
				TempSubpulseConfig.VerCalibration = GlobalParam::BasicFactor;
				TempSubpulseConfig.ZdrCalibrate = ZdrCalibrateVec[i];
				TempSubpulseConfig.PhidpCalibrate = PhidpCalibrateVec[i];
				TempSubpulseConfig.LdrCalibrate = -25;

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0] - GlobalParam::in_out_index;
				if (fwrite(&TempSubpulseConfig, sizeof(NewSubPulseConfig), 1, file_out) != 1)
				{
					cout << "The out data error (扫描配置)!!" << endl;
					exit(-1);
				}

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthNarrow1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = GlobalParam::in_out_index;
				if (fwrite(&TempSubpulseConfig, sizeof(NewSubPulseConfig), 1, file_out) != 1)
				{
					cout << "The out data error (扫描配置)!!" << endl;
					exit(-1);
				}

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0];
				if (fwrite(&TempSubpulseConfig, sizeof(NewSubPulseConfig), 1, file_out) != 1)
				{
					cout << "The out data error (扫描配置)!!" << endl;
					exit(-1);
				}

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0];
				if (fwrite(&TempSubpulseConfig, sizeof(NewSubPulseConfig), 1, file_out) != 1)
				{
					cout << "The out data error (扫描配置)!!" << endl;
					exit(-1);
				}
			}
		}
		//写出扫描配置块
		for (int i = 0; i < data_iEl; i++)
		{
			//TempAllnewcutconfig[i].DP_Mask = dataProperty.InitPhidp[i];
			TempAllnewcutconfig[i].TxBeamIndex = ElindexBeamPos[i] + 1;
			TempAllnewcutconfig[i].TxBeamGain = TempBeamConfig[ElindexBeamPos[i]].TxBeamGain;
			if (fwrite(&TempAllnewcutconfig[i], sizeof(NewCutConfig), 1, file_out) != 1)
			{
				cout << "The out data error (扫描配置)!!" << endl;
				exit(-1);
			}
		}

		int TempAllLength = data_iEl * data_iAz * data_iRange;
		//写出数据
		unsigned char* out_dbzV = new unsigned char[TempAllLength];
		unsigned char* out_dbzVV = new unsigned char[TempAllLength];
		unsigned char* out_velV = new unsigned char[TempAllLength];
		unsigned char* out_velHV = new unsigned char[TempAllLength];
		unsigned char* out_widV = new unsigned char[TempAllLength];
		unsigned char* out_widVV = new unsigned char[TempAllLength];
		unsigned char* out_ccV = new unsigned char[TempAllLength];
		unsigned char* out_zdrV = new unsigned char[TempAllLength];
		unsigned short* out_dpV = new unsigned short[TempAllLength];
		unsigned char* out_kdpV = new unsigned char[TempAllLength];
		unsigned short* out_ldr = new unsigned short[TempAllLength];
		//新增SnrH
		unsigned char* out_snrH = new unsigned char[TempAllLength];
		unsigned char* out_dbt = new unsigned char[TempAllLength];
#pragma omp parallel for 
		for (int i = 0; i < data_iEl; i++)
		{
			for (int j = 0; j < data_iAz; j++)
			{
				for (int k = 0; k < data_el_rangeList[i]; k++)
				{
					//所有数据按照对应的压缩比例和偏移量进行编码
					size_t index = i * data_iAz * data_iRange + j * data_iRange + k;
					if (data_RadarData.arrDbz[i][j][k] != NanValue)
					{
						*(out_dbzV + index) = data_RadarData.arrDbz[i][j][k] * Scale["dbz"] + Offset["dbz"];
					}
					else
					{
						*(out_dbzV + index) = EEIV_Single;
					}
					if (data_RadarData.arrDbzV[i][j][k] != NanValue)
					{
						*(out_dbzVV + index) = data_RadarData.arrDbzV[i][j][k] * Scale["zc"] + Offset["zc"];
					}
					else
					{
						*(out_dbzVV + index) = EEIV_Single;
					}
					if (data_RadarData.arrVel[i][j][k] != NanValue and data_RadarData.arrVel[i][j][k] < 125) //TODO:15临时方法
					{
						*(out_velV + index) = data_RadarData.arrVel[i][j][k] * NewScale["v"] + NewOffset["v"];
					}
					else
					{
						*(out_velV + index) = EEIV_Single;
					}
					if (data_RadarData.arrWid[i][j][k] != NanValue)
					{
						*(out_widV + index) = data_RadarData.arrWid[i][j][k] * NewScale["w"] + NewOffset["w"];
					}
					else
					{
						*(out_widV + index) = EEIV_Single;
					}
					if (data_RadarData.arrWidV[i][j][k] != NanValue)
					{
						*(out_widVV + index) = data_RadarData.arrWidV[i][j][k] * NewScale["wc"] + NewOffset["wc"];
					}
					else
					{
						*(out_widVV + index) = EEIV_Single;
					}
					if (data_RadarData.arrCc[i][j][k] != NanValue and data_RadarData.arrCc[i][j][k] < 100)
					{
						if (data_RadarData.arrCc[i][j][k] > 1.2)
							data_RadarData.arrCc[i][j][k] = 1.2;
						*(out_ccV + index) = data_RadarData.arrCc[i][j][k] * NewScale["cc"] + NewOffset["cc"];;
					}
					else
					{
						*(out_ccV + index) = EEIV_Single;
					}
					/*写出垂直速度*/
					if (data_RadarData.arrVelV[i][j][k] != NanValue and data_RadarData.arrVelV[i][j][k] < 125) //TODO:15临时方法
					{
						*(out_velHV + index) = data_RadarData.arrVelV[i][j][k] * NewScale["vc"] + NewOffset["vc"];
					}
					else
					{
						*(out_velHV + index) = EEIV_Single;
					}
					if (data_RadarData.arrZdr[i][j][k] != NanValue and data_RadarData.arrZdr[i][j][k] < 100)
					{
						if (data_RadarData.arrZdr[i][j][k] > 7.8)
							data_RadarData.arrZdr[i][j][k] = 7.8;
						if (data_RadarData.arrZdr[i][j][k] < -8)
							data_RadarData.arrZdr[i][j][k] = -8;
						*(out_zdrV + index) = data_RadarData.arrZdr[i][j][k] * NewScale["zdr"] + NewOffset["zdr"];
					}
					else
					{
						*(out_zdrV + index) = EEIV_Single;
					}
					if (data_RadarData.arrDp[i][j][k] != NanValue)
					{

						*(out_dpV + index) = data_RadarData.arrDp[i][j][k] * Scale["dp"] + Offset["dp"];
					}
					else
					{
						*(out_dpV + index) = EEIV_Single;
					}
					if (data_RadarData.arrKdp[i][j][k] != NanValue)
					{
						*(out_kdpV + index) = data_RadarData.arrKdp[i][j][k] * NewScale["kdp"] + NewOffset["kdp"];
					}
					else
					{
						*(out_kdpV + index) = EEIV_Single;
					}
					/*SnrH*/
					if (data_RadarData.arrSnr[i][j][k] != NanValue)
					{
						*(out_snrH + index) = data_RadarData.arrSnr[i][j][k] * NewScale["snrh"] + NewOffset["snrh"];
					}
					else
					{
						*(out_snrH + index) = EEIV_Single;
					}
					//dbt数据写出
					if (data_RadarData.arrDbt[i][j][k] != NanValue)
					{
						*(out_dbt + index) = data_RadarData.arrDbt[i][j][k] * Scale["dbz"] + Offset["dbz"];
					}
					else
					{
						*(out_dbt + index) = EEIV_Single;
					}
				}
			}
		}

		bool Dual_flag = false;
		vector<string> Comment_Data_Name;
		json TempObj;
		if (GlobalParam::Polarization == EPT_HoriAndVert || GlobalParam::Polarization == EPT_HoriOrVert)
		{
			TempObj = writeJsonObj["METEOROLOGYCHARACTER"]["Dual"];
		}
		else
		{
			TempObj = writeJsonObj["METEOROLOGYCHARACTER"]["Single"];
		}
		for (int i = 0; i < TempObj[fileType].size(); i++)
		{
			Comment_Data_Name.emplace_back(TempObj[fileType][i]);
		}
		int dataByte = 0, Data_num = 0;
		/*字节个数*/
		for (int i = 0; i < Comment_Data_Name.size(); i++)
		{
			dataByte += BinLength[Comment_Data_Name[i]];
		}
		Data_num = Comment_Data_Name.size();

		/*根据扫描时间计算波位时间均值*/
		float AzTime = GlobalParam::TimeResolution * 1.0 / az_index_max * 1.0;
		vector<float> PosTime(TempTaskConfig.ScanBeamNumber);
		float AzPosBegtime = AzTime / TempTaskConfig.ScanBeamNumber * 1.0;
		for (int i = 0; i < PosTime.size(); i++)
		{
			PosTime[i] = AzPosBegtime * (i + 1);
		}

		vector<int> data_velLabel = RadarData::get_velLabel();
		vector<float> data_elList = RadarData::get_elList();
		vector<vector<float>> data_el_azList = RadarData::get_el_azList();
		/*数据的写出*/
		for (int i = 0; i < data_iEl; i++)
		{
			for (int j = 0; j < az_index_max; j++)
			{
				if (rhiMode == 1)
				{
					j = rhi_index;
				}
				//初始化数据头
				NewRadialHeader radialHeader;
				/*写入重频标志*/
				if (data_velLabel.size() > j)
					radialHeader.PRFFlag = MapPRFflag[data_velLabel[j]];

				radialHeader.RadialState = ERST_Mid;

				/*体扫的判断*/
				if (i == 0 && j == 0)
				{
					radialHeader.RadialState = ERST_ScanBegin;
				}
				else if (i == data_iEl - 1 && j == data_iAz - 1)
				{
					radialHeader.RadialState = ERST_ScanEnd;
				}
				else if (j == 0)
				{
					radialHeader.RadialState = ERST_azBegin;
				}
				else if (j == data_iAz - 1)
				{
					radialHeader.RadialState = ERST_azEnd;
				}

				/*计算该方位的时间*/
				float correctaztime = PosTime[ElindexBeamPos[i]] + j * AzTime;
				double fraction, integer;
				fraction = modf(correctaztime, &integer);
				DateOperation TempDataOper;
				//radialHeader.Seconds = TempDataOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds + int(integer) - GlobalParam::TimeResolution));
				radialHeader.Seconds = TempDataOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds + int(integer)));
				radialHeader.Microseconds = fraction * SecondsToMicrosecond;
				radialHeader.HorizontalEstimatedNoise = GlobalParam::BasicNoise * Noise_Scale;
				radialHeader.VerticalEstimatedNoise = GlobalParam::BasicNoise * Noise_Scale;
				radialHeader.SequenceNumber = i * data_iAz + j + 1;
				radialHeader.RadialNumber = j + 1;
				radialHeader.ElevationNumber = i + 1;
				radialHeader.Azimuth = data_el_azList[i][j];
				radialHeader.Elevation = data_elList[i];

				radialHeader.ScanBeamIndex = ElindexBeamPos[i] + 1;

				radialHeader.LengthData = data_el_rangeList[i] * dataByte + sizeof(NewMomentHeader) * Data_num;
				radialHeader.MomentNumber = Data_num;
				//写出数据头
				if (fwrite(&radialHeader, sizeof(NewRadialHeader), 1, file_out) != 1)
				{
					cout << "The out data error (径向头块)!!" << endl;
					exit(-1);
				}
				//写出所有的数据头和数据
				string strCommentDataNaem;
				for (int l = 0; l < Comment_Data_Name.size(); l++)
				{
					strCommentDataNaem = Comment_Data_Name[l];
					if (!Impl_WriteRadarData_CheckCharacterParam(strCommentDataNaem))
						continue;
					NewMomentHeader momentHeader;
					momentHeader.DataType = MomentDataType[strCommentDataNaem];
					momentHeader.Scale = Scale[strCommentDataNaem];
					momentHeader.Offset = Offset[strCommentDataNaem];
					momentHeader.BinLength = BinLength[strCommentDataNaem];
					momentHeader.Length = data_el_rangeList[i] * momentHeader.BinLength;
					if (fwrite(&momentHeader, sizeof(NewMomentHeader), 1, file_out) != 1)
					{
						cout << "The out data error (径向数据头)!!" << endl;
						exit(-1);
					}
					if (momentHeader.DataType == EMDT_dBT)
					{
						fwrite((out_dbt + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_dBZ)//写入强度的径向数据
					{
						fwrite((out_dbzV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_Zc)//写入强度的径向数据
					{
						fwrite((out_dbzVV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_V)//写入速度的径向数据
					{
						fwrite((out_velV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_W)//写入谱宽的径向数据
					{
						fwrite((out_widV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_Wc)//写入谱宽的径向数据
					{
						fwrite((out_widVV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_ZDR)//写入差分反射率的径向数据
					{
						fwrite((out_zdrV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_CC)//写入相关系数的径向数据
					{
						fwrite((out_ccV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_DP)//写入差分相移的径向数据
					{
						fwrite((out_dpV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(short), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_KDP)
					{
						fwrite((out_kdpV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_SNRH)
					{
						fwrite((out_snrH + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
					else if (momentHeader.DataType == EMDT_Vc)
					{
						fwrite((out_velHV + i * data_iAz * data_iRange + j * data_iRange), data_el_rangeList[i] * sizeof(unsigned char), 1, file_out);
					}
				}
			}
		}
		fclose(file_out);
		file_out = nullptr;
	}
}

/// <summary>
/// 新标准格式公共数据头信息
/// </summary>
/// <param name="genericheader">通用头块</param>
/// <param name="siteConfig">站点配置</param>
/// <param name="taskConfig">任务配置</param>
/// <param name="beamConfig">波束扫描配置块</param>
/// <param name="subpulseConfig">子脉冲参数</param>
/// <param name="allnewcutconfig">接收仰角配置块</param>
/// <param name="WriteJsonObj">写出参数构建的JSON对象</param>
/// <param name="factor">定标值</param>				暂定为形参传入, 参数模块完成后，定义为全局变量, 可改为函数内部直接获取	
/// <param name="noise">底噪</param>					同上
/// <returns></returns>
bool WriteRadarData::Impl_WriteRadarData_WriteNewDataFormat(NewGenericHeader& genericheader, NewSiteConfig& siteConfig, NewTaskConfig& taskConfig, vector < NewBeamConfig>& beamConfig, NewSubPulseConfig& subpulseConfig, vector<NewCutConfig>& allnewcutconfig,
	json WriteJsonObj, string fileType)
{
	// 后续由QC算法给出float horNoise = 50, float verNoise = 50, float horCalibration = 50, float verCalibration = 50, float zdrCalibrate = 10, float phidpCalibrate = 180,  float ldrCalibrate=-25
	float horNoise = 50, verNoise = 50, horCalibration = 50, verCalibration = 50, zdrCalibrate = 10, phidpCalibrate = 180, ldrCalibrate = -25;
	float c = 3.0 * pow(10, 8);
	genericheader.ProductType = 1;			//产品类型
	genericheader.MagicNumber = 1297371986;//魔术字-固定标志-0x4D545352
	genericheader.MajorVersion = 2;			//主版本号
	genericheader.MinorVersion = 0;			//次版本号
	genericheader.GenericType = 16;			//文件类型-基数据文件--代表相控阵
	genericheader.flag = 0x4D545353;		//新格式标志


	int TempBeamPosNum(GlobalParam::beamPosNum), TempPolarization(GlobalParam::Polarization), TempVeinInterval(GlobalParam::TimeResolution);
	int TempSingleOrDual = GlobalParam::in_out_index != 0 ? EPT_Dual : EPT_Single;
	vector<int> data_beamNumList = get_beamNumList();
	NewCutConfig cutConfig;
	try
	{
		taskConfig.ScanBeamNumber = TempBeamPosNum;
		taskConfig.CutNumber = RadarData::get_iEl();
		/*写出去的时间为世界时 -- 仅bin文件，需要新增文件类型的判断*/
		//taskConfig.ScanStartTime = calc_dates(RadarData::get_timeStamp()p, -(TempVeinInterval + 8 * Hour_Seconds));//扫描时间，根据当前文件名和时间间隔倒推
		DateOperation TempDateOper;
		//taskConfig.ScanStartTime = TempDateOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds - TempVeinInterval));//扫描时间，根据当前文件名和时间间隔倒推
		taskConfig.ScanStartTime = TempDateOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds));//扫描时间，根据当前文件名和时间间隔倒推
		taskConfig.Polarization = TempPolarization;

#pragma region siteConfig
		json TempSiteJsonObj = WriteJsonObj["SITECONFIGURATION"];
		string SiteCode = (string)TempSiteJsonObj["SiteCode"];
		strcpy(siteConfig.SiteCode, SiteCode.c_str());
		string SiteName = (string)TempSiteJsonObj["SiteName"];
		strcpy(siteConfig.SiteName, SiteName.c_str());
		siteConfig.Longitude = TempSiteJsonObj["Longitude"];
		siteConfig.Latitude = TempSiteJsonObj["Latitude"];
		siteConfig.AntennaHeight = TempSiteJsonObj["AntennaHeight"];
		siteConfig.GroundHeight = TempSiteJsonObj["GroundHeight"];
		siteConfig.Frequency = TempSiteJsonObj["Frequency"];
		siteConfig.RadarType = TempSiteJsonObj["RadarType"];
		siteConfig.AntennaType = TempSiteJsonObj["AntennaType"];
		siteConfig.TRNumber = TempSiteJsonObj["TRNumber"];
		siteConfig.RDAVersion = TempSiteJsonObj["RDAVersion"];
#pragma endregion

#pragma region taskConfig
		json TempTaskJsonObj = WriteJsonObj["TASKCONFIGURATION"];
		string TaskName = (string)TempTaskJsonObj["TaskName"];
		strcpy(taskConfig.TaskName, TaskName.c_str());

		taskConfig.ScanType = TempTaskJsonObj["ScanType"];
		taskConfig.RayOrder = TempTaskJsonObj["RayOrder"];
#pragma endregion

#pragma region NewBeamConfig
		json TempBeamJsonObj = WriteJsonObj["BEAMCONFIGURATION"];
		vector<float>TxBeamDirectV(TempBeamPosNum);
		vector<float>TxBeamWidthVV(TempBeamPosNum);
		vector<float>TxBeamGainV(TempBeamPosNum);
		if (TempBeamJsonObj["TxBeamDirect"].size() != TempBeamPosNum)
		{
			cout << "error " << endl;
		}

		// 获取发射波束中心指向
		for (int i = 0; i < TempBeamJsonObj["TxBeamDirect"].size(); i++)
		{
			TxBeamDirectV[i] = TempBeamJsonObj["TxBeamDirect"][i];
		}

		// 获取发射波束垂直宽度
		for (int i = 0; i < TempBeamJsonObj["TxBeamWidthV"].size(); i++)
		{
			TxBeamWidthVV[i] = TempBeamJsonObj["TxBeamWidthV"][i];
		}

		// 获取发射波束增益
		for (int i = 0; i < TempBeamJsonObj["TxBeamGain"].size(); i++)
		{
			TxBeamGainV[i] = TempBeamJsonObj["TxBeamGain"][i];
		}

		for (int i = 0; i < TempBeamPosNum; i++)
		{
			NewBeamConfig BeamConfig;
			// 写出扫描波束编号
			BeamConfig.BeamIndex = i + 1;
			// 写出扫描波束类型
			BeamConfig.BeamType = TempBeamJsonObj["BeamType"];
			if (data_beamNumList[i] == 1) BeamConfig.BeamType = 2;
			// 写出子脉冲数量
			BeamConfig.SubPulseNumber = TempBeamJsonObj["SubPulseNumber"];
			//发射波束中心指向
			BeamConfig.TxBeamDirect = TxBeamDirectV[i];
			// 发射波束水平宽度
			BeamConfig.TxBeamWidthH = TempBeamJsonObj["TxBeamWidthH"];
			// 发射波束垂直宽度
			BeamConfig.TxBeamWidthV = TxBeamWidthVV[i];
			// 发射波束增益
			BeamConfig.TxBeamGain = TxBeamGainV[i];
			// 波束个数
			BeamConfig.BeamNum = GlobalParam::beamNumList[i];
			beamConfig.push_back(BeamConfig);
		}
#pragma endregion

#pragma region	NewSubPulseConfig
		json TempSubPulseJsonObj = WriteJsonObj["SUBPULSECONFIGURATION"];
		subpulseConfig.SubPulseStrategy = TempSubPulseJsonObj["SubPulseStrategy"];
		subpulseConfig.SubPulseModulation = TempSubPulseJsonObj["SubPulseModulation"];
		subpulseConfig.SubPulseFrequency = TempSubPulseJsonObj["SubPulseFrequency"];
		subpulseConfig.SubPulseBandWidth = TempSubPulseJsonObj["SubPulseBandWidth"];
		subpulseConfig.SubPulseWidth = TempSubPulseJsonObj["SubPulseWidth"];
		subpulseConfig.HorNoise = horNoise;
		subpulseConfig.VerNoise = verNoise;
		subpulseConfig.HorCalibration = horCalibration;
		subpulseConfig.VerCalibration = verCalibration;
		subpulseConfig.HorNoiseTemperature = TempSubPulseJsonObj["HorNoiseTemperature"];
		subpulseConfig.VerNoiseTemperature = TempSubPulseJsonObj["VerNoiseTemperature"];
		subpulseConfig.ZdrCalibrate = zdrCalibrate;
		subpulseConfig.PhidpCalibrate = phidpCalibrate;
		subpulseConfig.LdrCalibrate = ldrCalibrate;
		subpulseConfig.PulsePoint = TempSubPulseJsonObj["PulsePoint"];
#pragma endregion

#pragma region	NewCutConfig
		json TempCutJsonObj = WriteJsonObj["CUTCONFIGURATION"];
		//cutConfig.TxBeamGain = TempCutJsonObj["TxBeamGain1"];
		cutConfig.RxBeamWidthH = TempCutJsonObj["RxBeamWidthH"];
		cutConfig.RxBeamWidthV = TempCutJsonObj["RxBeamWidthV"];
		cutConfig.RxBeamGain = TempCutJsonObj["RxBeamGain"];
		cutConfig.ProcessMode = TempCutJsonObj["ProcessMode"];
		cutConfig.WaveForm = TempCutJsonObj["WaveForm"];
		cutConfig.DealiasingMode = TempCutJsonObj["DealiasingMode"];
		//cutConfig.Azimuth = TempCutJsonObj["Azimuth"];
		//cutConfig.AngularResolution = TempCutJsonObj["AngularResolution"];
		cutConfig.ScanSpeed = TempCutJsonObj["ScanSpeed"];
		cutConfig.LogResolution = GlobalParam::LogResolution;
		cutConfig.DopplerResolution = GlobalParam::LogResolution;
		cutConfig.Sample1 = TempCutJsonObj["Sample1"];
		cutConfig.Sample2 = TempCutJsonObj["Sample2"];
		cutConfig.StartRange = TempCutJsonObj["StartRange"];
		cutConfig.PhaseMode = TempCutJsonObj["PhaseMode"];
		cutConfig.AtmosphericLoss = TempCutJsonObj["AtmosphericLoss"];
		cutConfig.MiscFilterMask = TempCutJsonObj["MiscFilterMask"];
		cutConfig.SQI_Threshold = TempCutJsonObj["SQI_Threshold"];
		cutConfig.SIG_Threshold = TempCutJsonObj["SIG_Threshold"];
		cutConfig.CSR_Threshold = TempCutJsonObj["CSR_Threshold"];
		cutConfig.LOG_Threshold = TempCutJsonObj["LOG_Threshold"];
		cutConfig.CPA_Threshold = TempCutJsonObj["CPA_Threshold"];
		cutConfig.PMI_Threshold = TempCutJsonObj["PMI_Threshold"];
		cutConfig.DPLOG_Threshold = TempCutJsonObj["DPLOG_Threshold"];
		cutConfig.dBT_Mask = TempCutJsonObj["dBT_Mask"];
		cutConfig.dBZ_Mask = TempCutJsonObj["dBZ_Mask"];
		cutConfig.Velocity_Mask = TempCutJsonObj["Velocity_Mask"];
		cutConfig.SpectrumWidth_Mask = TempCutJsonObj["SpectrumWidth_Mask"];
		cutConfig.DP_Mask = TempCutJsonObj["DP_Mask"];
		cutConfig.Direction = TempCutJsonObj["Direction"];
		cutConfig.GroundClutterClassifierType = TempCutJsonObj["GroundClutterClassifierType"];
		cutConfig.GroundClutterFilterType = TempCutJsonObj["GroundClutterFilterType"];
		cutConfig.GroundClutterFilterNotchWidth = TempCutJsonObj["GroundClutterFilterNotchWidth"];
		cutConfig.GroundClutterFilterWindow = TempCutJsonObj["GroundClutterFilterWindow"];
#pragma endregion
	}
	catch (json::out_of_range& e)
	{
		std::cout << e.what() << '\n';

	}
#pragma region NewCutConfig
	int data_iEl = RadarData::get_iEl();
	vector<float> data_elList(RadarData::get_elList());
	vector<vector<float>> data_el_azList = RadarData::get_el_azList();
	float TempStartAngle(data_el_azList[0][0]), TempEndAngle(data_el_azList[0][data_el_azList[0].size() - 1]);

	json TempObj;
	if (GlobalParam::Polarization == EPT_HoriAndVert || GlobalParam::Polarization == EPT_HoriOrVert)
	{
		TempObj = WriteJsonObj["METEOROLOGYCHARACTER"]["Dual"];
	}
	else
	{
		TempObj = WriteJsonObj["METEOROLOGYCHARACTER"]["Single"];
	}

	std::bitset<64> MomentsMask;
	std::bitset<64> MomentsSizeMask;
	for (int i = 0; i < TempObj[fileType].size(); i++)
	{
		MomentsMask[MomentDataType[TempObj[fileType][i]]] = 1;
		if (fileType == "raw")
			MomentsSizeMask[MomentDataType[TempObj[fileType][i]]] = BinLength[TempObj[fileType][i]] - 1;
		if (fileType == "can")
			MomentsSizeMask[MomentDataType[TempObj[fileType][i]]] = NewBinLength[TempObj[fileType][i]] - 1;
	}

	unsigned long long to_MomentsMask = MomentsMask.to_ullong();
	unsigned long long to_MomentsSizeMask = MomentsSizeMask.to_ullong();


	for (int i = 0; i < data_iEl; i++)
	{
		cutConfig.CutIndex = i + 1;
		cutConfig.RxBeamElv = data_elList[i];
		//cout << cutConfig.RxBeamElv << endl;
		cutConfig.Azimuth = data_elList[i];
		cutConfig.StartAngle = TempStartAngle;	//起始方位角
		cutConfig.EndAngle = TempEndAngle;		//结束方位角


		cutConfig.BasicNoise = GlobalParam::BasicNoise;
		cutConfig.BasicFactor = GlobalParam::BasicFactor;


		cutConfig.BasicNoise = GlobalParam::BasicNoise;
		cutConfig.BasicFactor = GlobalParam::BasicFactor;
		cutConfig.DbzCorrect = GlobalParam::DbzCalibrationList[i];
		cutConfig.ZdrCorrect = GlobalParam::ZdrCalibrationList[i];
		cutConfig.CcCorrect = GlobalParam::CcCalibrationList[i];
		cutConfig.InitPhidp = GlobalParam::PhidpInitList[i];

		cutConfig.RadarMode = GlobalParam::RadarMode;
		int beamIndex = FindIndex(GlobalParam::beamNumList, i + 1);
		float TempAngularResolution = GlobalParam::AngularResolutionList[beamIndex];
		

		//cout << "beamIndex == " << beamIndex << " i == " << i << endl;
		// 积累点数存储
		cutConfig.Sample1 = GlobalParam::PulseNarrow1[beamIndex];
		cutConfig.Sample2 = GlobalParam::PulseWide1[beamIndex];



		cutConfig.AngularResolution = TempAngularResolution;
		cutConfig.N1PRF1 = 1.0 / GlobalParam::PRTnarrow1List[i] * SecondsToMicrosecond;
		cutConfig.N1PRF2 = 1.0 / GlobalParam::PRTnarrow2List[i] * SecondsToMicrosecond;
		cutConfig.N2PRF1 = 1.0 / GlobalParam::PRTwide1List[i] * SecondsToMicrosecond;
		cutConfig.N2PRF2 = 1.0 / GlobalParam::PRTwide2List[i] * SecondsToMicrosecond;

		std::set<int> velLabelSet(RadarData::get_cite_velLabel().begin(), RadarData::get_cite_velLabel().end());
		
		
		if (TempSingleOrDual == EPT_Single)
		{
			cutConfig.N1PRF1 = 0;
			cutConfig.N1PRF2 = 0;
			cutConfig.N2PRF2 = 0;
			cutConfig.NyquistSpeed = GlobalParam::VelMaxAll["PRTwide1"][i];

			if (velLabelSet.size() == 2) // 双重频
			{
				float multiple = 1;
				if (taskConfig.Polarization == EPT_HoriAndVert or taskConfig.Polarization == EPT_HoriOrVert)
				{
					multiple = 0.5;
					cutConfig.NyquistSpeed = multiple * 3 * 1.0 / (4 * GlobalParam::PRTwide2List[i] * MicrosecondToSeconds * 94) * cutConfig.DealiasingMode + 1;
				}
				else if (taskConfig.Polarization == EPT_Horizontal or taskConfig.Polarization == EPT_Vertical)
				{
					cutConfig.NyquistSpeed = multiple * 3 * 1.0 / (4 * GlobalParam::PRTwide2List[i] * MicrosecondToSeconds * 94) * cutConfig.DealiasingMode + 1;
				}
			}
		}
		if (TempSingleOrDual == EPT_Dual)
		{
			cutConfig.N1PRF2 = 0;
			cutConfig.N2PRF2 = 0;
			cutConfig.NyquistSpeed = GlobalParam::VelMaxAll["PRTwide1"][i];

			if (velLabelSet.size() == 2) // 双重频
			{
				float multiple = 1;
				if (taskConfig.Polarization == EPT_HoriAndVert or taskConfig.Polarization == EPT_HoriOrVert)
				{
					multiple = 0.5;
					cutConfig.NyquistSpeed = multiple * 3 * 1.0 / (4 * GlobalParam::PRTwide2List[i] * MicrosecondToSeconds * 94) * cutConfig.DealiasingMode + 1;
				}
				else if (taskConfig.Polarization == EPT_Horizontal or taskConfig.Polarization == EPT_Vertical)
				{
					cutConfig.NyquistSpeed = multiple * 3 * 1.0 / (4 * GlobalParam::PRTwide2List[i] * MicrosecondToSeconds * 94) * cutConfig.DealiasingMode + 1;
				}
			}
		}
		cutConfig.MaximumRange1 = GlobalParam::PRTwide1List[i] * pow(10, -6) * c / 2;
		cutConfig.MaximumRange2 = GlobalParam::PRTwide2List[i] * pow(10, -6) * c / 2;
		cutConfig.MomentsMask = to_MomentsMask;
		cutConfig.MomentsSizeMask = to_MomentsSizeMask;
		allnewcutconfig.push_back(cutConfig);
	}
#pragma endregion
	return true;
}

/// <summary>
/// 检查写出参量类型
/// </summary>
/// <param name="strParam">参量名称</param>
/// <returns>bool 参量是否合法</returns>
bool WriteRadarData::Impl_WriteRadarData_CheckCharacterParam(string& strParam)
{
	if (MomentDataType.empty())
		return false;
	return MomentDataType.find(strParam) != MomentDataType.end();
}

/// <summary>
/// 距离库限制
/// </summary>
/// <param name="rangeData">源数据</param>
/// <param name="iLimit">阈值</param>
void  WriteRadarData::Impl_WriteRadarData_RangeFilter(vector<float>& elData, vector<int>& rangeData, int iLimit)
{
	if (iLimit <= 0)
		return;
	for (int el = 0; el < elData.size(); ++el)
	{
		for (int i = 0; i < rangeData[el]; ++i)
		{
			float temp = sin(el / 180.0 * PI) * i * 0.03;
			if (temp > iLimit)
			{
				rangeData[el] = i + 1;
				break;
			}
		}
	}
}


/// <summary>
///  标准格式数据写出
/// </summary>
/// <param name="writeJsonObj">写出参数构建的JSON对象</param>
/// <param name="isFormNew">源数据是否为新格式</param>
/// <param name="factor">定标值</param>				暂定为形参传入, 参数模块完成后，定义为全局变量, 可改为函数内部直接获取	
/// <param name="noise">底噪</param>					同上	
/// <param name="fileName">外部配置参数获取</param>
/// <param name="fileType">文件类型</param>
/// <param name="VelFlag"></param>
/// 返回：空
void WriteRadarData::Impl_WriteRadarData_WriteCanNewStandard_FromCache(SVariableData& data_RadarData, json writeJsonObj, bool isFormNew, string fileName, string fileType)
{
	//if (fileType == "can")
	//{
	//	vector<int>& data_el_rangeList = RadarData::get_cite_el_rangeList();
	//	vector<float> date_elList = RadarData::get_elList();
	//	Impl_WriteRadarData_RangeFilter(date_elList, data_el_rangeList, Define_Range_Limit);
	//}
	NewGenericHeader TempGenericheader;
	NewSiteConfig TempSiteConfig;
	NewTaskConfig TempTaskConfig;
	vector < NewBeamConfig> TempBeamConfig;
	NewSubPulseConfig TempSubpulseConfig;
	vector<NewCutConfig> TempAllnewcutconfig;
	int TempSingleOrDual = GlobalParam::in_out_index != 0 ? (int)EPT_Dual : EPT_Single;

	/*通过json文件获取所有信息，并写入标准数据头*/
	Impl_WriteRadarData_WriteNewDataFormat(TempGenericheader, TempSiteConfig, TempTaskConfig, TempBeamConfig, TempSubpulseConfig, TempAllnewcutconfig, writeJsonObj, fileType);

	vector<int> data_beamNumList = get_beamNumList();
	int TempBeamNumListSize = static_cast<int>(data_beamNumList.size());
	/*获取每一个仰角对应波位情况*/
	map<int, int> ElindexBeamPos;
	int index = 0;
	for (size_t i = 0; i < TempBeamNumListSize; i++)
	{
		for (int j = 0; j < data_beamNumList[i]; j++)
		{
			ElindexBeamPos[index] = i;
			index++;
		}
	}


	vector<PosELBegEnd> PosELBegEndVec(TempBeamNumListSize);
	vector<float> ZdrCalibrateVec(TempBeamNumListSize, 0.0f);
	vector<float> PhidpCalibrateVec(TempBeamNumListSize, 0.0f);

	/*获取每一个波位对应开始、结束仰角下标，< */
	PosELBegEndVec[0].Begindex = 0;
	PosELBegEndVec[0].Endindex = data_beamNumList[0];
	for (int i = 1; i < TempBeamNumListSize; i++)
	{
		PosELBegEndVec[i].Begindex = PosELBegEndVec[i - 1].Endindex;
		PosELBegEndVec[i].Endindex = PosELBegEndVec[i - 1].Endindex + data_beamNumList[i];
	}


	int data_iEl(RadarData::get_iEl()), data_iAz(RadarData::get_iAz()), data_iRange(RadarData::get_iRange());

	for (int i = 0; i < ZdrCalibrateVec.size(); i++)
	{
		int num = PosELBegEndVec[i].Endindex - PosELBegEndVec[i].Begindex;
		if (PosELBegEndVec[i].Endindex < GlobalParam::ZdrCalibrationList.size() && PosELBegEndVec[i].Endindex < GlobalParam::PhidpInitList.size())
		{
			ZdrCalibrateVec[i] = static_cast<float>(accumulate(GlobalParam::ZdrCalibrationList.begin() + PosELBegEndVec[i].Begindex, GlobalParam::ZdrCalibrationList.begin() + PosELBegEndVec[i].Endindex, 0.0) / num * 1.0);
			PhidpCalibrateVec[i] = static_cast<float>(accumulate(GlobalParam::PhidpInitList.begin() + PosELBegEndVec[i].Begindex, GlobalParam::PhidpInitList.begin() + PosELBegEndVec[i].Endindex, 0.0) / num * 1.0);
		}
	}

	/*计算波位内Zdr、Phidp的均值*/

	int az_num = 0, az_index_max = 0, rhiMode = writeJsonObj["MODE"]["RhiFlag"];
	if (rhiMode == 0)
	{
		az_num = 1;
		az_index_max = data_iAz;
	}
	else if (rhiMode == 1)
	{
		az_num = data_iAz;
		az_index_max = 1;
	}

	for (int rhi_index = 0; rhi_index < az_num; rhi_index++)
	{
		vector<int>& data_el_rangeList = RadarData::get_cite_el_rangeList();

		if (fileType == "can")
		{
			for (int i = 0; i < data_el_rangeList.size(); i++)
			{
				data_el_rangeList[i] = data_el_rangeList[0];
			}
		}


		int dataByte = 0, Data_num = 0;
		vector<string> Comment_Data_Name;
		json TempObj;
		if (GlobalParam::Polarization == EPT_HoriAndVert || GlobalParam::Polarization == EPT_HoriOrVert)
		{
			TempObj = writeJsonObj["METEOROLOGYCHARACTER"]["Dual"];
		}
		else
		{
			TempObj = writeJsonObj["METEOROLOGYCHARACTER"]["Dual"];
		}
		for (int i = 0; i < TempObj[fileType].size(); i++)
		{
			Comment_Data_Name.emplace_back(TempObj[fileType][i]);
		}
		/*字节个数*/
		for (int i = 0; i < Comment_Data_Name.size(); i++)
		{
			dataByte += NewBinLength[Comment_Data_Name[i]];
		}
		Data_num = Comment_Data_Name.size();

		std::vector<byte_t> cacheVec;

		const byte_t* headerBytes = reinterpret_cast<byte_t*>(&TempGenericheader);
		cacheVec.insert(cacheVec.end(), headerBytes, headerBytes + sizeof(NewGenericHeader));
		const byte_t* siteBytes = reinterpret_cast<const byte_t*>(&TempSiteConfig);
		cacheVec.insert(cacheVec.end(), siteBytes, siteBytes + sizeof(NewSiteConfig));
		const byte_t* taskBytes = reinterpret_cast<const byte_t*>(&TempTaskConfig);
		cacheVec.insert(cacheVec.end(), taskBytes, taskBytes + sizeof(NewTaskConfig));


		//写出扫描波束模块
		int TempWidth = TempSubpulseConfig.SubPulseWidth;
		for (int i = 0; i < TempTaskConfig.ScanBeamNumber; i++)
		{
			const byte_t* beamBytes = reinterpret_cast<const byte_t*>(&TempBeamConfig[i]);
			cacheVec.insert(cacheVec.end(), beamBytes, beamBytes + sizeof(NewBeamConfig));
			if (TempSingleOrDual == EPT_Single)
			{
				for (int son = 0; son < 4; son++)
				{
					TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
					TempSubpulseConfig.HorNoise = GlobalParam::BasicNoise;
					TempSubpulseConfig.VerNoise = GlobalParam::BasicNoise;
					TempSubpulseConfig.HorCalibration = GlobalParam::BasicFactor;
					TempSubpulseConfig.VerCalibration = GlobalParam::BasicFactor;
					TempSubpulseConfig.ZdrCalibrate = ZdrCalibrateVec[i];
					TempSubpulseConfig.PhidpCalibrate = PhidpCalibrateVec[i];
					TempSubpulseConfig.LdrCalibrate = -25;
					const byte_t* subPluseBytes = reinterpret_cast<const byte_t*>(&TempSubpulseConfig);
					cacheVec.insert(cacheVec.end(), subPluseBytes, subPluseBytes + sizeof(NewSubPulseConfig));
				}
			}
			else if (TempSingleOrDual == EPT_Dual)
			{
				TempSubpulseConfig.HorNoise = GlobalParam::BasicNoise;
				TempSubpulseConfig.VerNoise = GlobalParam::BasicNoise;
				TempSubpulseConfig.HorCalibration = GlobalParam::BasicFactor;
				TempSubpulseConfig.VerCalibration = GlobalParam::BasicFactor;
				TempSubpulseConfig.ZdrCalibrate = ZdrCalibrateVec[i];
				TempSubpulseConfig.PhidpCalibrate = PhidpCalibrateVec[i];
				TempSubpulseConfig.LdrCalibrate = -25;

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0] - GlobalParam::in_out_index;
				const byte_t* subPluseBytes = reinterpret_cast<const byte_t*>(&TempSubpulseConfig);
				cacheVec.insert(cacheVec.end(), subPluseBytes, subPluseBytes + sizeof(NewSubPulseConfig));

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthNarrow1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = GlobalParam::in_out_index;
				const byte_t* subPluseBytes1 = reinterpret_cast<const byte_t*>(&TempSubpulseConfig);
				cacheVec.insert(cacheVec.end(), subPluseBytes1, subPluseBytes1 + sizeof(NewSubPulseConfig));

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0];
				const byte_t* subPluseBytes2 = reinterpret_cast<const byte_t*>(&TempSubpulseConfig);
				cacheVec.insert(cacheVec.end(), subPluseBytes2, subPluseBytes2 + sizeof(NewSubPulseConfig));

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0];
				const byte_t* subPluseBytes3 = reinterpret_cast<const byte_t*>(&TempSubpulseConfig);
				cacheVec.insert(cacheVec.end(), subPluseBytes3, subPluseBytes3 + sizeof(NewSubPulseConfig));
			}
		}
		//写出扫描配置块
		for (int i = 0; i < data_iEl; i++)
		{
			TempAllnewcutconfig[i].TxBeamIndex = ElindexBeamPos[i] + 1;
			TempAllnewcutconfig[i].TxBeamGain = TempBeamConfig[ElindexBeamPos[i]].TxBeamGain;
			const byte_t* cutBytes = reinterpret_cast<const byte_t*>(&TempAllnewcutconfig[i]);
			cacheVec.insert(cacheVec.end(), cutBytes, cutBytes + sizeof(NewCutConfig));
		}
#pragma omp parallel for 
		for (int i = 0; i < data_iEl; i++)
		{
			//cout << data_el_rangeList[i] << endl;
			for (int j = 0; j < data_iAz; j++)
			{
				auto& vec_dbZ = data_RadarData.arrDbz[i][j];
				auto& vec_dbZV = data_RadarData.arrDbzV[i][j];
				auto& vec_vel = data_RadarData.arrVel[i][j];
				auto& vec_velv = data_RadarData.arrVelV[i][j];
				auto& vec_wid = data_RadarData.arrWid[i][j];
				auto& vec_widv = data_RadarData.arrWidV[i][j];
				auto& vec_cc = data_RadarData.arrCc[i][j];
				auto& vec_zdr = data_RadarData.arrZdr[i][j];
				auto& vec_dp = data_RadarData.arrDp[i][j];
				auto& vec_kdp = data_RadarData.arrKdp[i][j];
				auto& vec_snr = data_RadarData.arrSnr[i][j];
				auto& vec_dbt = data_RadarData.arrDbt[i][j];
				auto& vec_zdrv = data_RadarData.arrZdrV[i][j];
				float scale = NewScale["dbz"], offset = NewOffset["dbz"];
				std::transform(vec_dbZ.begin(), vec_dbZ.end(), vec_dbZ.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						value = (value > 90) ? 90 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});
				scale = NewScale["zdrc"], offset = NewOffset["zdrc"];
				std::transform(vec_zdrv.begin(), vec_zdrv.end(), vec_zdrv.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						value = (value > 7.8) ? 7.8 : value;
						value = (value < -8) ? -8 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});
				scale = NewScale["zc"], offset = NewOffset["zc"];
				std::transform(vec_dbZV.begin(), vec_dbZV.end(), vec_dbZV.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						value = (value > 90) ? 90 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["v"], offset = NewOffset["v"];
				std::transform(vec_vel.begin(), vec_vel.end(), vec_vel.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						value = (value > 60) ? 60 : value;
						value = (value < -60) ? -60 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;

					});

				scale = NewScale["vc"], offset = NewOffset["vc"];
				std::transform(vec_velv.begin(), vec_velv.end(), vec_velv.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});


				scale = NewScale["w"], offset = NewOffset["w"];
				std::transform(vec_wid.begin(), vec_wid.end(), vec_wid.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["wc"], offset = NewOffset["wc"];
				std::transform(vec_widv.begin(), vec_widv.end(), vec_widv.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["cc"], offset = NewOffset["cc"];
				std::transform(vec_cc.begin(), vec_cc.end(), vec_cc.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						value = (value > 1.2) ? 1.2 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});


				scale = NewScale["zdr"], offset = NewOffset["zdr"];
				std::transform(vec_zdr.begin(), vec_zdr.end(), vec_zdr.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						value = (value > 7.8) ? 7.8 : value;
						value = (value < -8) ? -8 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["dp"], offset = NewOffset["dp"];
				std::transform(vec_dp.begin(), vec_dp.end(), vec_dp.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
				/*		value = value + 30;
						value = (value < 0) ? 0 : value;*/
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["kdp"], offset = NewOffset["kdp"];
				std::transform(vec_kdp.begin(), vec_kdp.end(), vec_kdp.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						value = (value > 20) ? 20 : value;
						value = (value < -5) ? 0 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["snrh"], offset = NewOffset["snrh"];
				std::transform(vec_snr.begin(), vec_snr.end(), vec_snr.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["dbt"], offset = NewOffset["dbt"];
				std::transform(vec_dbt.begin(), vec_dbt.end(), vec_dbt.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});
			}
		}


		/*根据扫描时间计算波位时间均值*/
		float AzTime = GlobalParam::TimeResolution * 1.0 / az_index_max * 1.0;
		vector<float> PosTime(TempTaskConfig.ScanBeamNumber);
		float AzPosBegtime = AzTime / TempTaskConfig.ScanBeamNumber * 1.0;
		for (int i = 0; i < PosTime.size(); i++)
		{
			PosTime[i] = AzPosBegtime * (i + 1);
		}

		vector<int> data_velLabel = RadarData::get_velLabel();
		vector<float> data_elList = RadarData::get_elList();
		vector<vector<float>> data_el_azList = RadarData::get_el_azList();

		/*数据的写出*/
		for (int i = 0; i < data_iEl; i++)
		{
			for (int j = 0; j < az_index_max; j++)
			{
				if (rhiMode == 1)
				{
					j = rhi_index;
				}
				//初始化数据头
				NewRadialHeader radialHeader;
				/*写入重频标志*/
				if (data_velLabel.size() > j)
					radialHeader.PRFFlag = MapPRFflag[data_velLabel[j]];

				radialHeader.RadialState = ERST_Mid;

				/*体扫的判断*/
				if (i == 0 && j == 0)
				{
					radialHeader.RadialState = ERST_ScanBegin;
				}
				else if (i == data_iEl - 1 && j == data_iAz - 1)
				{
					radialHeader.RadialState = ERST_ScanEnd;
				}
				else if (j == 0)
				{
					radialHeader.RadialState = ERST_azBegin;
				}
				else if (j == data_iAz - 1)
				{
					radialHeader.RadialState = ERST_azEnd;
				}

				/*计算该方位的时间*/
				float correctaztime = PosTime[ElindexBeamPos[i]] + j * AzTime;
				double fraction, integer;
				fraction = modf(correctaztime, &integer);
				DateOperation TempDataOper;
				//radialHeader.Seconds = TempDataOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds + int(integer) - GlobalParam::TimeResolution));
				radialHeader.Seconds = TempDataOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds + int(integer)));
				radialHeader.Microseconds = fraction * SecondsToMicrosecond;
				radialHeader.HorizontalEstimatedNoise = GlobalParam::BasicNoise * Noise_Scale;
				radialHeader.VerticalEstimatedNoise = GlobalParam::BasicNoise * Noise_Scale;

				radialHeader.SequenceNumber = i * data_iAz + j + 1;
				radialHeader.RadialNumber = j + 1;
				radialHeader.ElevationNumber = i + 1;
				radialHeader.Azimuth = data_el_azList[i][j];
				radialHeader.Elevation = data_elList[i];
				//cout << "radialHeader.ElevationNumber == "<< radialHeader.ElevationNumber<< radialHeader.Elevation << endl;
				radialHeader.ScanBeamIndex = ElindexBeamPos[i] + 1;

				radialHeader.LengthData = data_el_rangeList[i] * dataByte + sizeof(NewMomentHeader) * Data_num;
				radialHeader.MomentNumber = Data_num;
				//写出数据头
				const byte_t* radialBytes = reinterpret_cast<const byte_t*>(&radialHeader);
				cacheVec.insert(cacheVec.end(), radialBytes, radialBytes + sizeof(NewRadialHeader));
				//写出所有的数据头和数据
				string strCommentDataNaem;
				for (int l = 0; l < Comment_Data_Name.size(); l++)
				{
					strCommentDataNaem = Comment_Data_Name[l];
					if (!Impl_WriteRadarData_CheckCharacterParam(strCommentDataNaem))
						continue;
					NewMomentHeader momentHeader;
					momentHeader.DataType = MomentDataType[strCommentDataNaem];
					momentHeader.Scale = NewScale[strCommentDataNaem];
					momentHeader.Offset = NewOffset[strCommentDataNaem];
					momentHeader.BinLength = NewBinLength[strCommentDataNaem];
					momentHeader.Length = data_el_rangeList[i] * momentHeader.BinLength;
					const byte_t* momentBytes = reinterpret_cast<const byte_t*>(&momentHeader);
					cacheVec.insert(cacheVec.end(), momentBytes, momentBytes + sizeof(NewMomentHeader));
					if (momentHeader.DataType == EMDT_dBT)
					{
						std::vector<unsigned char> out_dbt(data_RadarData.arrDbt[i][j].begin(), data_RadarData.arrDbt[i][j].end());
						cacheVec.insert(cacheVec.end(), out_dbt.begin(), out_dbt.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_dBZ)//写入强度的径向数据
					{
						std::vector<unsigned char> out_dbzV(data_RadarData.arrDbz[i][j].begin(), data_RadarData.arrDbz[i][j].end());
						cacheVec.insert(cacheVec.end(), out_dbzV.begin(), out_dbzV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_Zc)//写入强度的径向数据
					{
						std::vector<unsigned char> out_dbzVV(data_RadarData.arrDbzV[i][j].begin(), data_RadarData.arrDbzV[i][j].end());
						cacheVec.insert(cacheVec.end(), out_dbzVV.begin(), out_dbzVV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_V)//写入速度的径向数据
					{
						std::vector<unsigned char> out_velV(data_RadarData.arrVel[i][j].begin(), data_RadarData.arrVel[i][j].end());
						cacheVec.insert(cacheVec.end(), out_velV.begin(), out_velV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_W)//写入谱宽的径向数据
					{
						std::vector<unsigned char> out_widV(data_RadarData.arrWid[i][j].begin(), data_RadarData.arrWid[i][j].end());
						cacheVec.insert(cacheVec.end(), out_widV.begin(), out_widV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_Wc)//写入谱宽的径向数据
					{
						std::vector<unsigned char> out_widVV(data_RadarData.arrWidV[i][j].begin(), data_RadarData.arrWidV[i][j].end());
						cacheVec.insert(cacheVec.end(), out_widVV.begin(), out_widVV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_ZDR)//写入差分反射率的径向数据
					{
						std::vector<unsigned char> out_zdrV(data_RadarData.arrZdr[i][j].begin(), data_RadarData.arrZdr[i][j].end());
						cacheVec.insert(cacheVec.end(), out_zdrV.begin(), out_zdrV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_ZDRc)//写入差分反射率的径向数据
					{
						std::vector<unsigned char> out_zdrVV(data_RadarData.arrZdrV[i][j].begin(), data_RadarData.arrZdrV[i][j].end());
						cacheVec.insert(cacheVec.end(), out_zdrVV.begin(), out_zdrVV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_CC)//写入相关系数的径向数据
					{
						std::vector<unsigned char> out_ccV(data_RadarData.arrCc[i][j].begin(), data_RadarData.arrCc[i][j].end());
						cacheVec.insert(cacheVec.end(), out_ccV.begin(), out_ccV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_DP)//写入差分相移的径向数据
					{
						std::vector<unsigned short> out_dp(data_RadarData.arrDp[i][j].size());
						std::transform(data_RadarData.arrDp[i][j].begin(), data_RadarData.arrDp[i][j].end(), out_dp.begin(), [](float value) {
							return static_cast<unsigned short>(value);
							});
						const byte_t* dp_bytes = reinterpret_cast<const byte_t*>(out_dp.data());
						cacheVec.insert(cacheVec.end(), dp_bytes, dp_bytes + (data_el_rangeList[i] * sizeof(unsigned short)));
					}
					else if (momentHeader.DataType == EMDT_KDP)
					{
						std::vector<unsigned char> out_kdpV(data_RadarData.arrKdp[i][j].begin(), data_RadarData.arrKdp[i][j].end());
						cacheVec.insert(cacheVec.end(), out_kdpV.begin(), out_kdpV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_SNRH)
					{
						std::vector<unsigned char> out_snrH(data_RadarData.arrSnr[i][j].begin(), data_RadarData.arrSnr[i][j].end());
						cacheVec.insert(cacheVec.end(), out_snrH.begin(), out_snrH.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_Vc)
					{
						std::vector<unsigned char> out_velHV(data_RadarData.arrVelV[i][j].begin(), data_RadarData.arrVelV[i][j].end());
						cacheVec.insert(cacheVec.end(), out_velHV.begin(), out_velHV.begin() + data_el_rangeList[i]);
					}
				}
			}
		}

		auto time = std::chrono::steady_clock::now();
		FileCompress compress;
		compress.CompressCache(cacheVec, fileName, writeJsonObj["CompressFlag"]);
		std::string timeStr = RunTime::ELAPSEDTIME(time);
		LOGINFO("[Inside] -- Compree  [{:s}] Finish, Running Time is {:s}s", writeJsonObj["CompressFlag"], timeStr);
	}
}

void WriteRadarData::Impl_WriteRadarData_WriteRawNewStandard_FromCache(SVariableData& data_RadarData, json writeJsonObj, string fileName, string fileType)
{
	NewGenericHeader TempGenericheader;
	NewSiteConfig TempSiteConfig;
	NewTaskConfig TempTaskConfig;
	vector < NewBeamConfig> TempBeamConfig;
	NewSubPulseConfig TempSubpulseConfig;
	vector<NewCutConfig> TempAllnewcutconfig;
	int TempSingleOrDual = GlobalParam::in_out_index != 0 ? (int)EPT_Dual : EPT_Single;

	/*通过json文件获取所有信息，并写入标准数据头*/
	Impl_WriteRadarData_WriteNewDataFormat(TempGenericheader, TempSiteConfig, TempTaskConfig, TempBeamConfig, TempSubpulseConfig, TempAllnewcutconfig, writeJsonObj, fileType);
	TempGenericheader.NewOldFlag = 1;
	vector<int> data_beamNumList = get_beamNumList();
	int TempBeamNumListSize = data_beamNumList.size();
	/*获取每一个仰角对应波位情况*/
	map<int, int> ElindexBeamPos;
	int index = 0;
	for (int i = 0; i < TempBeamNumListSize; i++)
	{
		for (int j = 0; j < data_beamNumList[i]; j++)
		{
			ElindexBeamPos[index] = i;
			index++;
		}
	}

	vector<PosELBegEnd> PosELBegEndVec(TempBeamNumListSize);
	vector<float> ZdrCalibrateVec(TempBeamNumListSize);
	vector<float> PhidpCalibrateVec(TempBeamNumListSize);

	/*获取每一个波位对应开始、结束仰角下标，< */
	PosELBegEndVec[0].Begindex = 0;
	PosELBegEndVec[0].Endindex = data_beamNumList[0];
	for (int i = 1; i < TempBeamNumListSize; i++)
	{
		PosELBegEndVec[i].Begindex = PosELBegEndVec[i - 1].Endindex;
		PosELBegEndVec[i].Endindex = PosELBegEndVec[i - 1].Endindex + data_beamNumList[i];
	}

	int data_iEl(RadarData::get_iEl()), data_iAz(RadarData::get_iAz()), data_iRange(RadarData::get_iRange());

	for (int i = 0; i < ZdrCalibrateVec.size(); i++)
	{
		int num = PosELBegEndVec[i].Endindex - PosELBegEndVec[i].Begindex;
		ZdrCalibrateVec[i] = accumulate(GlobalParam::ZdrCalibrationList.begin() + PosELBegEndVec[i].Begindex, GlobalParam::ZdrCalibrationList.begin() + PosELBegEndVec[i].Endindex, 0.0) / num * 1.0;
		PhidpCalibrateVec[i] = accumulate(GlobalParam::PhidpInitList.begin() + PosELBegEndVec[i].Begindex, GlobalParam::PhidpInitList.begin() + PosELBegEndVec[i].Endindex, 0.0) / num * 1.0;
	}

	/*计算波位内Zdr、Phidp的均值*/

	int az_num = 0, az_index_max = 0, rhiMode = writeJsonObj["MODE"]["RhiFlag"];
	if (rhiMode == 0)
	{
		az_num = 1;
		az_index_max = data_iAz;
	}
	else if (rhiMode == 1)
	{
		az_num = data_iAz;
		az_index_max = 1;
	}

	for (int rhi_index = 0; rhi_index < az_num; rhi_index++)
	{
		vector<int>& data_el_rangeList = RadarData::get_cite_el_rangeList();
		if (fileType == "can")
		{
			for (int i = 0; i < data_el_rangeList.size(); i++)
			{
				data_el_rangeList[i] = data_el_rangeList[0];
			}
		}

		vector<string> Comment_Data_Name;
		json TempObj;
		if (GlobalParam::Polarization == EPT_HoriAndVert || GlobalParam::Polarization == EPT_HoriOrVert)
		{
			TempObj = writeJsonObj["METEOROLOGYCHARACTER"]["Dual"];
		}
		else
		{
			TempObj = writeJsonObj["METEOROLOGYCHARACTER"]["Single"];
		}
		for (int i = 0; i < TempObj[fileType].size(); i++)
		{
			Comment_Data_Name.emplace_back(TempObj[fileType][i]);
		}
		int dataByte = 0, Data_num = 0;
		/*字节个数*/
		for (int i = 0; i < Comment_Data_Name.size(); i++)
		{
			dataByte += BinLength[Comment_Data_Name[i]];
		}
		Data_num = Comment_Data_Name.size();
		std::vector<byte_t> cacheVec;

		const byte_t* headerBytes = reinterpret_cast<byte_t*>(&TempGenericheader);
		cacheVec.insert(cacheVec.end(), headerBytes, headerBytes + sizeof(NewGenericHeader));
		const byte_t* siteBytes = reinterpret_cast<const byte_t*>(&TempSiteConfig);
		cacheVec.insert(cacheVec.end(), siteBytes, siteBytes + sizeof(NewSiteConfig));
		const byte_t* taskBytes = reinterpret_cast<const byte_t*>(&TempTaskConfig);
		cacheVec.insert(cacheVec.end(), taskBytes, taskBytes + sizeof(NewTaskConfig));

		//写出扫描波束模块
		int TempWidth = TempSubpulseConfig.SubPulseWidth;
		for (int i = 0; i < TempTaskConfig.ScanBeamNumber; i++)
		{
			const byte_t* beamBytes = reinterpret_cast<const byte_t*>(&TempBeamConfig[i]);
			cacheVec.insert(cacheVec.end(), beamBytes, beamBytes + sizeof(NewBeamConfig));
			if (TempSingleOrDual == EPT_Single)
			{
				for (int son = 0; son < 4; son++)
				{
					TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
					TempSubpulseConfig.HorNoise = GlobalParam::BasicNoise;
					TempSubpulseConfig.VerNoise = GlobalParam::BasicNoise;
					TempSubpulseConfig.HorCalibration = GlobalParam::BasicFactor;
					TempSubpulseConfig.VerCalibration = GlobalParam::BasicFactor;
					TempSubpulseConfig.ZdrCalibrate = ZdrCalibrateVec[i];
					TempSubpulseConfig.PhidpCalibrate = PhidpCalibrateVec[i];
					TempSubpulseConfig.LdrCalibrate = -25;

					const byte_t* subPluseBytes = reinterpret_cast<const byte_t*>(&TempSubpulseConfig);
					cacheVec.insert(cacheVec.end(), subPluseBytes, subPluseBytes + sizeof(NewSubPulseConfig));
				}
			}
			else if (TempSingleOrDual == EPT_Dual)
			{
				TempSubpulseConfig.HorNoise = GlobalParam::BasicNoise;
				TempSubpulseConfig.VerNoise = GlobalParam::BasicNoise;
				TempSubpulseConfig.HorCalibration = GlobalParam::BasicFactor;
				TempSubpulseConfig.VerCalibration = GlobalParam::BasicFactor;
				TempSubpulseConfig.ZdrCalibrate = ZdrCalibrateVec[i];
				TempSubpulseConfig.PhidpCalibrate = PhidpCalibrateVec[i];
				TempSubpulseConfig.LdrCalibrate = -25;

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0] - GlobalParam::in_out_index;

				const byte_t* subPluseBytes = reinterpret_cast<const byte_t*>(&TempSubpulseConfig);
				cacheVec.insert(cacheVec.end(), subPluseBytes, subPluseBytes + sizeof(NewSubPulseConfig));

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthNarrow1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = GlobalParam::in_out_index;
				const byte_t* subPluseBytes1 = reinterpret_cast<const byte_t*>(&TempSubpulseConfig);
				cacheVec.insert(cacheVec.end(), subPluseBytes1, subPluseBytes1 + sizeof(NewSubPulseConfig));

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0];
				const byte_t* subPluseBytes2 = reinterpret_cast<const byte_t*>(&TempSubpulseConfig);
				cacheVec.insert(cacheVec.end(), subPluseBytes2, subPluseBytes2 + sizeof(NewSubPulseConfig));

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0];
				const byte_t* subPluseBytes3 = reinterpret_cast<const byte_t*>(&TempSubpulseConfig);
				cacheVec.insert(cacheVec.end(), subPluseBytes3, subPluseBytes3 + sizeof(NewSubPulseConfig));
			}
		}
		//写出扫描配置块
		for (int i = 0; i < data_iEl; i++)
		{
			TempAllnewcutconfig[i].TxBeamIndex = ElindexBeamPos[i] + 1;
			TempAllnewcutconfig[i].TxBeamGain = TempBeamConfig[ElindexBeamPos[i]].TxBeamGain;
			const byte_t* cutBytes = reinterpret_cast<const byte_t*>(&TempAllnewcutconfig[i]);
			cacheVec.insert(cacheVec.end(), cutBytes, cutBytes + sizeof(NewCutConfig));
		}

#pragma omp parallel for 
		for (int i = 0; i < data_iEl; i++)
		{
			for (int j = 0; j < data_iAz; j++)
			{
				auto& vec_dbZ = data_RadarData.arrDbz[i][j];
				auto& vec_dbZV = data_RadarData.arrDbzV[i][j];
				auto& vec_vel = data_RadarData.arrVel[i][j];
				auto& vec_velv = data_RadarData.arrVelV[i][j];
				auto& vec_wid = data_RadarData.arrWid[i][j];
				auto& vec_widv = data_RadarData.arrWidV[i][j];
				auto& vec_cc = data_RadarData.arrCc[i][j];
				auto& vec_zdr = data_RadarData.arrZdr[i][j];
				auto& vec_dp = data_RadarData.arrDp[i][j];
				auto& vec_kdp = data_RadarData.arrKdp[i][j];
				auto& vec_snr = data_RadarData.arrSnr[i][j];
				auto& vec_dbt = data_RadarData.arrDbt[i][j];
				float scale = Scale["dbz"], offset = Offset["dbz"];
				std::transform(vec_dbZ.begin(), vec_dbZ.end(), vec_dbZ.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = Scale["zc"], offset = Offset["zc"];
				std::transform(vec_dbZV.begin(), vec_dbZV.end(), vec_dbZV.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["v"], offset = NewOffset["v"];
				std::transform(vec_vel.begin(), vec_vel.end(), vec_vel.begin(), [scale, offset](float value) {
					if (value != NanValue && value < 125) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;

					});

				scale = NewScale["vc"], offset = NewOffset["vc"];
				std::transform(vec_velv.begin(), vec_velv.end(), vec_velv.begin(), [scale, offset](float value) {
					if (value != NanValue && value < 125) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});


				scale = NewScale["w"], offset = NewOffset["w"];
				std::transform(vec_wid.begin(), vec_wid.end(), vec_wid.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["wc"], offset = NewOffset["wc"];
				std::transform(vec_widv.begin(), vec_widv.end(), vec_widv.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["cc"], offset = NewOffset["cc"];
				std::transform(vec_cc.begin(), vec_cc.end(), vec_cc.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						value = (value > 1.2) ? 1.2 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});


				scale = NewScale["zdr"], offset = NewOffset["zdr"];
				std::transform(vec_zdr.begin(), vec_zdr.end(), vec_zdr.begin(), [scale, offset](float value) {
					if (value != NanValue && value < 100) {
						value = (value > 7.8) ? 7.8 : value;
						value = (value < -8) ? -8 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = Scale["dp"], offset = Offset["dp"];
				std::transform(vec_dp.begin(), vec_dp.end(), vec_dp.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["kdp"], offset = NewOffset["kdp"];
				std::transform(vec_kdp.begin(), vec_kdp.end(), vec_kdp.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["snrh"], offset = NewOffset["snrh"];
				std::transform(vec_snr.begin(), vec_snr.end(), vec_snr.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = Scale["dbt"], offset = Offset["dbt"];
				std::transform(vec_dbt.begin(), vec_dbt.end(), vec_dbt.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});
			}
		}

		/*根据扫描时间计算波位时间均值*/
		float AzTime = GlobalParam::TimeResolution * 1.0 / az_index_max * 1.0;
		vector<float> PosTime(TempTaskConfig.ScanBeamNumber);
		float AzPosBegtime = AzTime / TempTaskConfig.ScanBeamNumber * 1.0;
		for (int i = 0; i < PosTime.size(); i++)
		{
			PosTime[i] = AzPosBegtime * (i + 1);
		}

		vector<int> data_velLabel = RadarData::get_velLabel();
		vector<float> data_elList = RadarData::get_elList();
		vector<vector<float>> data_el_azList = RadarData::get_el_azList();

		/*数据的写出*/
		for (int i = 0; i < data_iEl; i++)
		{
			for (int j = 0; j < az_index_max; j++)
			{
				if (rhiMode == 1)
				{
					j = rhi_index;
				}
				//初始化数据头
				NewRadialHeader radialHeader;
				/*写入重频标志*/
				if (data_velLabel.size() > j)
					radialHeader.PRFFlag = MapPRFflag[data_velLabel[j]];

				radialHeader.RadialState = ERST_Mid;

				/*体扫的判断*/
				if (i == 0 && j == 0)
				{
					radialHeader.RadialState = ERST_ScanBegin;
				}
				else if (i == data_iEl - 1 && j == data_iAz - 1)
				{
					radialHeader.RadialState = ERST_ScanEnd;
				}
				else if (j == 0)
				{
					radialHeader.RadialState = ERST_azBegin;
				}
				else if (j == data_iAz - 1)
				{
					radialHeader.RadialState = ERST_azEnd;
				}

				/*计算该方位的时间*/
				float correctaztime = PosTime[ElindexBeamPos[i]] + j * AzTime;
				double fraction, integer;
				fraction = modf(correctaztime, &integer);
				DateOperation TempDataOper;
				//radialHeader.Seconds = TempDataOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds + int(integer) - GlobalParam::TimeResolution));
				radialHeader.Seconds = TempDataOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds + int(integer)));
				radialHeader.Microseconds = fraction * SecondsToMicrosecond;
				radialHeader.HorizontalEstimatedNoise = GlobalParam::BasicNoise * Noise_Scale;
				radialHeader.VerticalEstimatedNoise = GlobalParam::BasicNoise * Noise_Scale;
				radialHeader.SequenceNumber = i * data_iAz + j + 1;
				radialHeader.RadialNumber = j + 1;
				radialHeader.ElevationNumber = i + 1;
				radialHeader.Azimuth = data_el_azList[i][j];
				radialHeader.Elevation = data_elList[i];

				radialHeader.ScanBeamIndex = ElindexBeamPos[i] + 1;

				radialHeader.LengthData = data_el_rangeList[i] * dataByte + sizeof(NewMomentHeader) * Data_num;
				radialHeader.MomentNumber = Data_num;
				//写出数据头
				const byte_t* radialBytes = reinterpret_cast<const byte_t*>(&radialHeader);
				cacheVec.insert(cacheVec.end(), radialBytes, radialBytes + sizeof(NewRadialHeader));
				//写出所有的数据头和数据
				string strCommentDataNaem;
				for (int l = 0; l < Comment_Data_Name.size(); l++)
				{
					strCommentDataNaem = Comment_Data_Name[l];
					if (!Impl_WriteRadarData_CheckCharacterParam(strCommentDataNaem))
						continue;
					NewMomentHeader momentHeader;
					momentHeader.DataType = MomentDataType[strCommentDataNaem];
					momentHeader.Scale = Scale[strCommentDataNaem];
					momentHeader.Offset = Offset[strCommentDataNaem];
					momentHeader.BinLength = BinLength[strCommentDataNaem];
					momentHeader.Length = data_el_rangeList[i] * momentHeader.BinLength;

					const byte_t* momentBytes = reinterpret_cast<const byte_t*>(&momentHeader);
					cacheVec.insert(cacheVec.end(), momentBytes, momentBytes + sizeof(NewMomentHeader));
					if (momentHeader.DataType == EMDT_dBT)
					{
						std::vector<unsigned char> out_dbt(data_RadarData.arrDbt[i][j].begin(), data_RadarData.arrDbt[i][j].end());
						cacheVec.insert(cacheVec.end(), out_dbt.begin(), out_dbt.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_dBZ)//写入强度的径向数据
					{
						std::vector<unsigned char> out_dbzV(data_RadarData.arrDbz[i][j].begin(), data_RadarData.arrDbz[i][j].end());
						cacheVec.insert(cacheVec.end(), out_dbzV.begin(), out_dbzV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_Zc)//写入强度的径向数据
					{
						std::vector<unsigned char> out_dbzVV(data_RadarData.arrDbzV[i][j].begin(), data_RadarData.arrDbzV[i][j].end());
						cacheVec.insert(cacheVec.end(), out_dbzVV.begin(), out_dbzVV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_V)//写入速度的径向数据
					{
						std::vector<unsigned char> out_velV(data_RadarData.arrVel[i][j].begin(), data_RadarData.arrVel[i][j].end());
						cacheVec.insert(cacheVec.end(), out_velV.begin(), out_velV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_W)//写入谱宽的径向数据
					{
						std::vector<unsigned char> out_widV(data_RadarData.arrWid[i][j].begin(), data_RadarData.arrWid[i][j].end());
						cacheVec.insert(cacheVec.end(), out_widV.begin(), out_widV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_Wc)//写入谱宽的径向数据
					{
						std::vector<unsigned char> out_widVV(data_RadarData.arrWidV[i][j].begin(), data_RadarData.arrWidV[i][j].end());
						cacheVec.insert(cacheVec.end(), out_widVV.begin(), out_widVV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_ZDR)//写入差分反射率的径向数据
					{
						std::vector<unsigned char> out_zdrV(data_RadarData.arrZdr[i][j].begin(), data_RadarData.arrZdr[i][j].end());
						cacheVec.insert(cacheVec.end(), out_zdrV.begin(), out_zdrV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_CC)//写入相关系数的径向数据
					{
						std::vector<unsigned char> out_ccV(data_RadarData.arrCc[i][j].begin(), data_RadarData.arrCc[i][j].end());
						cacheVec.insert(cacheVec.end(), out_ccV.begin(), out_ccV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_DP)//写入差分相移的径向数据
					{
						std::vector<unsigned short> out_dp(data_RadarData.arrDp[i][j].size());
						std::transform(data_RadarData.arrDp[i][j].begin(), data_RadarData.arrDp[i][j].end(), out_dp.begin(), [](float value) {
							return static_cast<unsigned short>(value);
							});
						const byte_t* dp_bytes = reinterpret_cast<const byte_t*>(out_dp.data());
						cacheVec.insert(cacheVec.end(), dp_bytes, dp_bytes + (data_el_rangeList[i] * sizeof(unsigned short)));
					}
					else if (momentHeader.DataType == EMDT_KDP)
					{
						std::vector<unsigned char> out_kdpV(data_RadarData.arrKdp[i][j].begin(), data_RadarData.arrKdp[i][j].end());
						cacheVec.insert(cacheVec.end(), out_kdpV.begin(), out_kdpV.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_SNRH)
					{
						std::vector<unsigned char> out_snrH(data_RadarData.arrSnr[i][j].begin(), data_RadarData.arrSnr[i][j].end());
						cacheVec.insert(cacheVec.end(), out_snrH.begin(), out_snrH.begin() + data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_Vc)
					{
						std::vector<unsigned char> out_velHV(data_RadarData.arrVelV[i][j].begin(), data_RadarData.arrVelV[i][j].end());
						cacheVec.insert(cacheVec.end(), out_velHV.begin(), out_velHV.begin() + data_el_rangeList[i]);
					}
				}
			}
		}
		auto time = std::chrono::steady_clock::now();
		FileCompress compress;
		compress.CompressCache(cacheVec, fileName, writeJsonObj["CompressFlag"]);
		std::string timeStr = RunTime::ELAPSEDTIME(time);
		LOGINFO("[Inside] -- Compree  [{:s}] Finish, Running Time is {:s}s", writeJsonObj["CompressFlag"], timeStr);
	}
}

void WriteRadarData::Impl_WriteRadarData_WriteCanNewStandard_zip(SVariableData& data_RadarData, json writeJsonObj, string fileName, string fileType)
{
	NewGenericHeader TempGenericheader;
	NewSiteConfig TempSiteConfig;
	NewTaskConfig TempTaskConfig;
	vector < NewBeamConfig> TempBeamConfig;
	NewSubPulseConfig TempSubpulseConfig;
	vector<NewCutConfig> TempAllnewcutconfig;
	int TempSingleOrDual = GlobalParam::in_out_index != 0 ? (int)EPT_Dual : EPT_Single;

	/*通过json文件获取所有信息，并写入标准数据头*/
	Impl_WriteRadarData_WriteNewDataFormat(TempGenericheader, TempSiteConfig, TempTaskConfig, TempBeamConfig, TempSubpulseConfig, TempAllnewcutconfig, writeJsonObj, fileType);

	vector<int> data_beamNumList = get_beamNumList();
	int TempBeamNumListSize = static_cast<int>(data_beamNumList.size());
	/*获取每一个仰角对应波位情况*/
	map<int, int> ElindexBeamPos;
	int index = 0;
	for (size_t i = 0; i < TempBeamNumListSize; i++)
	{
		for (int j = 0; j < data_beamNumList[i]; j++)
		{
			ElindexBeamPos[index] = i;
			index++;
		}
	}


	vector<PosELBegEnd> PosELBegEndVec(TempBeamNumListSize);
	vector<float> ZdrCalibrateVec(TempBeamNumListSize, 0.0f);
	vector<float> PhidpCalibrateVec(TempBeamNumListSize, 0.0f);

	/*获取每一个波位对应开始、结束仰角下标，< */
	PosELBegEndVec[0].Begindex = 0;
	PosELBegEndVec[0].Endindex = data_beamNumList[0];
	for (int i = 1; i < TempBeamNumListSize; i++)
	{
		PosELBegEndVec[i].Begindex = PosELBegEndVec[i - 1].Endindex;
		PosELBegEndVec[i].Endindex = PosELBegEndVec[i - 1].Endindex + data_beamNumList[i];
	}


	int data_iEl(RadarData::get_iEl()), data_iAz(RadarData::get_iAz()), data_iRange(RadarData::get_iRange());

	for (int i = 0; i < ZdrCalibrateVec.size(); i++)
	{
		int num = PosELBegEndVec[i].Endindex - PosELBegEndVec[i].Begindex;
		if (PosELBegEndVec[i].Endindex < GlobalParam::ZdrCalibrationList.size() && PosELBegEndVec[i].Endindex < GlobalParam::PhidpInitList.size())
		{
			ZdrCalibrateVec[i] = static_cast<float>(accumulate(GlobalParam::ZdrCalibrationList.begin() + PosELBegEndVec[i].Begindex, GlobalParam::ZdrCalibrationList.begin() + PosELBegEndVec[i].Endindex, 0.0) / num * 1.0);
			PhidpCalibrateVec[i] = static_cast<float>(accumulate(GlobalParam::PhidpInitList.begin() + PosELBegEndVec[i].Begindex, GlobalParam::PhidpInitList.begin() + PosELBegEndVec[i].Endindex, 0.0) / num * 1.0);
		}
	}

	/*计算波位内Zdr、Phidp的均值*/

	int az_num = 0, az_index_max = 0, rhiMode = writeJsonObj["MODE"]["RhiFlag"];
	if (rhiMode == 0)
	{
		az_num = 1;
		az_index_max = data_iAz;
	}
	else if (rhiMode == 1)
	{
		az_num = data_iAz;
		az_index_max = 1;
	}

	for (int rhi_index = 0; rhi_index < az_num; rhi_index++)
	{
		auto time = std::chrono::steady_clock::now();
		vector<int>& data_el_rangeList = RadarData::get_cite_el_rangeList();

		if (fileType == "can")
		{
			for (int i = 0; i < data_el_rangeList.size(); i++)
			{
				data_el_rangeList[i] = data_el_rangeList[0];
			}
		}

		int dataByte = 0, Data_num = 0;
		vector<string> Comment_Data_Name;
		json TempObj;
		if (GlobalParam::Polarization == EPT_HoriAndVert || GlobalParam::Polarization == EPT_HoriOrVert)
		{
			TempObj = writeJsonObj["METEOROLOGYCHARACTER"]["Dual"];
		}
		else
		{
			TempObj = writeJsonObj["METEOROLOGYCHARACTER"]["Dual"];
		}
		for (int i = 0; i < TempObj[fileType].size(); i++)
		{
			Comment_Data_Name.emplace_back(TempObj[fileType][i]);
		}
		/*字节个数*/
		for (int i = 0; i < Comment_Data_Name.size(); i++)
		{
			dataByte += NewBinLength[Comment_Data_Name[i]];
		}
		Data_num = Comment_Data_Name.size();

		std::string file(writeJsonObj["CompressFlag"]);
		zipFile newZipFile = zipOpen((fileName + file).c_str(), APPEND_STATUS_CREATE);

		zip_fileinfo   zi = { 0 };
		zi.tmz_date.tm_sec = zi.tmz_date.tm_min = zi.tmz_date.tm_hour =
			zi.tmz_date.tm_mday = zi.tmz_date.tm_mon = zi.tmz_date.tm_year = 0;
		zi.dosDate = 0;
		zi.internal_fa = 0;
		zi.external_fa = 0;

		//在zip文件中创建新文件    
		/*zipOpenNewFileInZip(newZipFile, dataProperty.outEffortPath.c_str(), &zi, NULL, 0, NULL, 0, NULL, Z_DEFLATED, Z_DEFAULT_COMPRESSION);*/

		vector<string> outStamp;
		StringOperation strOperation;
		strOperation.SplitString(fileName, outStamp, "\\");
		zipOpenNewFileInZip(newZipFile, (outStamp[outStamp.size() - 1]).c_str(), &zi, NULL, 0, NULL, 0, NULL, Z_DEFLATED, 7);

		zipWriteInFileInZip(newZipFile, &TempGenericheader, sizeof(TempGenericheader));
		zipWriteInFileInZip(newZipFile, &TempSiteConfig, sizeof(TempSiteConfig));
		zipWriteInFileInZip(newZipFile, &TempTaskConfig, sizeof(TempTaskConfig));


		//写出扫描波束模块
		int TempWidth = TempSubpulseConfig.SubPulseWidth;
		for (int i = 0; i < TempTaskConfig.ScanBeamNumber; i++)
		{
			zipWriteInFileInZip(newZipFile, &TempBeamConfig[i], sizeof(TempBeamConfig[i]));
			if (TempSingleOrDual == EPT_Single)
			{
				for (int son = 0; son < 4; son++)
				{
					TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
					TempSubpulseConfig.HorNoise = GlobalParam::BasicNoise;
					TempSubpulseConfig.VerNoise = GlobalParam::BasicNoise;
					TempSubpulseConfig.HorCalibration = GlobalParam::BasicFactor;
					TempSubpulseConfig.VerCalibration = GlobalParam::BasicFactor;
					TempSubpulseConfig.ZdrCalibrate = ZdrCalibrateVec[i];
					TempSubpulseConfig.PhidpCalibrate = PhidpCalibrateVec[i];
					TempSubpulseConfig.LdrCalibrate = -25;
					zipWriteInFileInZip(newZipFile, &TempSubpulseConfig, sizeof(TempSubpulseConfig));
				}
			}
			else if (TempSingleOrDual == EPT_Dual)
			{
				TempSubpulseConfig.HorNoise = GlobalParam::BasicNoise;
				TempSubpulseConfig.VerNoise = GlobalParam::BasicNoise;
				TempSubpulseConfig.HorCalibration = GlobalParam::BasicFactor;
				TempSubpulseConfig.VerCalibration = GlobalParam::BasicFactor;
				TempSubpulseConfig.ZdrCalibrate = ZdrCalibrateVec[i];
				TempSubpulseConfig.PhidpCalibrate = PhidpCalibrateVec[i];
				TempSubpulseConfig.LdrCalibrate = -25;

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0] - GlobalParam::in_out_index;
				zipWriteInFileInZip(newZipFile, &TempSubpulseConfig, sizeof(TempSubpulseConfig));

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthNarrow1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = GlobalParam::in_out_index;
				zipWriteInFileInZip(newZipFile, &TempSubpulseConfig, sizeof(TempSubpulseConfig));

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0];
				zipWriteInFileInZip(newZipFile, &TempSubpulseConfig, sizeof(TempSubpulseConfig));

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0];
				zipWriteInFileInZip(newZipFile, &TempSubpulseConfig, sizeof(TempSubpulseConfig));
			}
		}
		//写出扫描配置块
		for (int i = 0; i < data_iEl; i++)
		{
			TempAllnewcutconfig[i].TxBeamIndex = ElindexBeamPos[i] + 1;
			TempAllnewcutconfig[i].TxBeamGain = TempBeamConfig[ElindexBeamPos[i]].TxBeamGain;
			zipWriteInFileInZip(newZipFile, &TempAllnewcutconfig[i], sizeof(TempAllnewcutconfig[i]));
		}
#pragma omp parallel for 
		for (int i = 0; i < data_iEl; i++)
		{
			//cout << data_el_rangeList[i] << endl;
			for (int j = 0; j < data_iAz; j++)
			{
				auto& vec_dbZ = data_RadarData.arrDbz[i][j];
				auto& vec_dbZV = data_RadarData.arrDbzV[i][j];
				auto& vec_vel = data_RadarData.arrVel[i][j];
				auto& vec_velv = data_RadarData.arrVelV[i][j];
				auto& vec_wid = data_RadarData.arrWid[i][j];
				auto& vec_widv = data_RadarData.arrWidV[i][j];
				auto& vec_cc = data_RadarData.arrCc[i][j];
				auto& vec_zdr = data_RadarData.arrZdr[i][j];
				auto& vec_dp = data_RadarData.arrDp[i][j];
				auto& vec_kdp = data_RadarData.arrKdp[i][j];
				auto& vec_snr = data_RadarData.arrSnr[i][j];
				auto& vec_dbt = data_RadarData.arrDbt[i][j];
				auto& vec_zdrv = data_RadarData.arrZdrV[i][j];

				float scale = NewScale["dbz"], offset = NewOffset["dbz"];
				std::transform(vec_dbZ.begin(), vec_dbZ.end(), vec_dbZ.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						value = (value > 90) ? 90 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});


				scale = NewScale["zdrc"], offset = NewOffset["zdrc"];
				std::transform(vec_zdrv.begin(), vec_zdrv.end(), vec_zdrv.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						value = (value > 7.8) ? 7.8 : value;
						value = (value < -8) ? -8 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["zc"], offset = NewOffset["zc"];
				std::transform(vec_dbZV.begin(), vec_dbZV.end(), vec_dbZV.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						value = (value > 90) ? 90 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["v"], offset = NewOffset["v"];
				std::transform(vec_vel.begin(), vec_vel.end(), vec_vel.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						value = (value > 60) ? 60 : value;
						value = (value < -60) ? -60 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;

					});

				scale = NewScale["vc"], offset = NewOffset["vc"];
				std::transform(vec_velv.begin(), vec_velv.end(), vec_velv.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});


				scale = NewScale["w"], offset = NewOffset["w"];
				std::transform(vec_wid.begin(), vec_wid.end(), vec_wid.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["wc"], offset = NewOffset["wc"];
				std::transform(vec_widv.begin(), vec_widv.end(), vec_widv.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["cc"], offset = NewOffset["cc"];
				std::transform(vec_cc.begin(), vec_cc.end(), vec_cc.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						value = (value > 1.2) ? 1.2 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});


				scale = NewScale["zdr"], offset = NewOffset["zdr"];
				std::transform(vec_zdr.begin(), vec_zdr.end(), vec_zdr.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						value = (value > 7.8) ? 7.8 : value;
						value = (value < -8) ? -8 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["dp"], offset = NewOffset["dp"];
				std::transform(vec_dp.begin(), vec_dp.end(), vec_dp.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
					/*	value = value + 30;
						value = (value < 0) ? 0 : value;*/
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["kdp"], offset = NewOffset["kdp"];
				std::transform(vec_kdp.begin(), vec_kdp.end(), vec_kdp.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						value = (value > 20) ? 20 : value;
						value = (value < -5) ? 0 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["snrh"], offset = NewOffset["snrh"];
				std::transform(vec_snr.begin(), vec_snr.end(), vec_snr.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["dbt"], offset = NewOffset["dbt"];
				std::transform(vec_dbt.begin(), vec_dbt.end(), vec_dbt.begin(), [scale, offset](float value) {
					if (value != NanValue)
					{
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});
			}
		}


		/*根据扫描时间计算波位时间均值*/
		float AzTime = GlobalParam::TimeResolution * 1.0 / az_index_max * 1.0;
		vector<float> PosTime(TempTaskConfig.ScanBeamNumber);
		float AzPosBegtime = AzTime / TempTaskConfig.ScanBeamNumber * 1.0;
		for (int i = 0; i < PosTime.size(); i++)
		{
			PosTime[i] = AzPosBegtime * (i + 1);
		}

		vector<int> data_velLabel = RadarData::get_velLabel();
		vector<float> data_elList = RadarData::get_elList();
		vector<vector<float>> data_el_azList = RadarData::get_el_azList();

		/*数据的写出*/
		for (int i = 0; i < data_iEl; i++)
		{
			for (int j = 0; j < data_iAz; j++)
			{
				if (rhiMode == 1)
				{
					j = rhi_index;
				}
				//初始化数据头
				NewRadialHeader radialHeader;
				/*写入重频标志*/
				if (data_velLabel.size() > j)
					radialHeader.PRFFlag = MapPRFflag[data_velLabel[j]];

				radialHeader.RadialState = ERST_Mid;

				/*体扫的判断*/
				if (i == 0 && j == 0)
				{
					radialHeader.RadialState = ERST_ScanBegin;
				}
				else if (i == data_iEl - 1 && j == data_iAz - 1)
				{
					radialHeader.RadialState = ERST_ScanEnd;
				}
				else if (j == 0)
				{
					radialHeader.RadialState = ERST_azBegin;
				}
				else if (j == data_iAz - 1)
				{
					radialHeader.RadialState = ERST_azEnd;
				}

				/*计算该方位的时间*/
				float correctaztime = PosTime[ElindexBeamPos[i]] + j * AzTime;
				double fraction, integer;
				fraction = modf(correctaztime, &integer);
				DateOperation TempDataOper;
				//radialHeader.Seconds = TempDataOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds + int(integer) - GlobalParam::TimeResolution));
				radialHeader.Seconds = TempDataOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds + int(integer)));
				radialHeader.Microseconds = fraction * SecondsToMicrosecond;
				radialHeader.HorizontalEstimatedNoise = GlobalParam::BasicNoise * Noise_Scale;
				radialHeader.VerticalEstimatedNoise = GlobalParam::BasicNoise * Noise_Scale;

				radialHeader.SequenceNumber = i * data_iAz + j + 1;
				radialHeader.RadialNumber = j + 1;
				radialHeader.ElevationNumber = i + 1;
				radialHeader.Azimuth = data_el_azList[i][j];
				radialHeader.Elevation = data_elList[i];
				//cout << "radialHeader.ElevationNumber == "<< radialHeader.ElevationNumber<< radialHeader.Elevation << endl;
				radialHeader.ScanBeamIndex = ElindexBeamPos[i] + 1;

				radialHeader.LengthData = data_el_rangeList[i] * dataByte + sizeof(NewMomentHeader) * Data_num;
				radialHeader.MomentNumber = Data_num;
				//写出数据头
				zipWriteInFileInZip(newZipFile, &radialHeader, sizeof(radialHeader));
				//写出所有的数据头和数据
				string strCommentDataNaem;
				for (int l = 0; l < Comment_Data_Name.size(); l++)
				{
					strCommentDataNaem = Comment_Data_Name[l];
					if (!Impl_WriteRadarData_CheckCharacterParam(strCommentDataNaem))
						continue;
					NewMomentHeader momentHeader;
					momentHeader.DataType = MomentDataType[strCommentDataNaem];
					momentHeader.Scale = NewScale[strCommentDataNaem];
					momentHeader.Offset = NewOffset[strCommentDataNaem];
					momentHeader.BinLength = NewBinLength[strCommentDataNaem];
					momentHeader.Length = data_el_rangeList[i] * momentHeader.BinLength;
					zipWriteInFileInZip(newZipFile, &momentHeader, sizeof(momentHeader));
					if (momentHeader.DataType == EMDT_dBT)
					{
						std::vector<unsigned char> out_dbt(data_RadarData.arrDbt[i][j].begin(), data_RadarData.arrDbt[i][j].end());
						zipWriteInFileInZip(newZipFile, out_dbt.data(), data_el_rangeList[i]);

					}
					else if (momentHeader.DataType == EMDT_dBZ)//写入强度的径向数据
					{
						std::vector<unsigned char> out_dbzV(data_RadarData.arrDbz[i][j].begin(), data_RadarData.arrDbz[i][j].end());
						zipWriteInFileInZip(newZipFile, out_dbzV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_Zc)//写入强度的径向数据
					{
						std::vector<unsigned char> out_dbzVV(data_RadarData.arrDbzV[i][j].begin(), data_RadarData.arrDbzV[i][j].end());
						zipWriteInFileInZip(newZipFile, out_dbzVV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_V)//写入速度的径向数据
					{
						std::vector<unsigned char> out_velV(data_RadarData.arrVel[i][j].begin(), data_RadarData.arrVel[i][j].end());
						zipWriteInFileInZip(newZipFile, out_velV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_W)//写入谱宽的径向数据
					{
						std::vector<unsigned char> out_widV(data_RadarData.arrWid[i][j].begin(), data_RadarData.arrWid[i][j].end());
						zipWriteInFileInZip(newZipFile, out_widV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_Wc)//写入谱宽的径向数据
					{
						std::vector<unsigned char> out_widVV(data_RadarData.arrWidV[i][j].begin(), data_RadarData.arrWidV[i][j].end());
						zipWriteInFileInZip(newZipFile, out_widVV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_ZDR)//写入差分反射率的径向数据
					{
						std::vector<unsigned char> out_zdrV(data_RadarData.arrZdr[i][j].begin(), data_RadarData.arrZdr[i][j].end());
						zipWriteInFileInZip(newZipFile, out_zdrV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_ZDRc)//写入差分反射率的径向数据
					{
						std::vector<unsigned char> out_zdrVV(data_RadarData.arrZdrV[i][j].begin(), data_RadarData.arrZdrV[i][j].end());
						zipWriteInFileInZip(newZipFile, out_zdrVV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_CC)//写入相关系数的径向数据
					{
						std::vector<unsigned char> out_ccV(data_RadarData.arrCc[i][j].begin(), data_RadarData.arrCc[i][j].end());
						zipWriteInFileInZip(newZipFile, out_ccV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_DP)//写入差分相移的径向数据
					{
						std::vector<unsigned short> out_dp(data_RadarData.arrDp[i][j].size());
						std::transform(data_RadarData.arrDp[i][j].begin(), data_RadarData.arrDp[i][j].end(), out_dp.begin(), [](float value) {
							return static_cast<unsigned short>(value);
							});
						const byte_t* dp_bytes = reinterpret_cast<const byte_t*>(out_dp.data());
						zipWriteInFileInZip(newZipFile, dp_bytes, data_el_rangeList[i] * sizeof(short));
					}
					else if (momentHeader.DataType == EMDT_KDP)
					{
						std::vector<unsigned char> out_kdpV(data_RadarData.arrKdp[i][j].begin(), data_RadarData.arrKdp[i][j].end());
						zipWriteInFileInZip(newZipFile, out_kdpV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_SNRH)
					{
						std::vector<unsigned char> out_snrH(data_RadarData.arrSnr[i][j].begin(), data_RadarData.arrSnr[i][j].end());
						zipWriteInFileInZip(newZipFile, out_snrH.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_Vc)
					{
						std::vector<unsigned char> out_velHV(data_RadarData.arrVelV[i][j].begin(), data_RadarData.arrVelV[i][j].end());
						zipWriteInFileInZip(newZipFile, out_velHV.data(), data_el_rangeList[i]);
					}
				}
			}
		}
		zipCloseFileInZip(newZipFile);
		zipClose(newZipFile, NULL);
		std::string timeStr = RunTime::ELAPSEDTIME(time);
		LOGINFO("[Inside] -- Compree  [{:s}] Finish, Running Time is {:s}s", writeJsonObj["CompressFlag"], timeStr);
	}
}

void WriteRadarData::Impl_WriteRadarData_WriteRawNewStandard_zip(SVariableData& data_RadarData, json writeJsonObj, string fileName, string fileType)
{
	NewGenericHeader TempGenericheader;
	NewSiteConfig TempSiteConfig;
	NewTaskConfig TempTaskConfig;
	vector < NewBeamConfig> TempBeamConfig;
	NewSubPulseConfig TempSubpulseConfig;
	vector<NewCutConfig> TempAllnewcutconfig;
	int TempSingleOrDual = GlobalParam::in_out_index != 0 ? (int)EPT_Dual : EPT_Single;

	/*通过json文件获取所有信息，并写入标准数据头*/
	Impl_WriteRadarData_WriteNewDataFormat(TempGenericheader, TempSiteConfig, TempTaskConfig, TempBeamConfig, TempSubpulseConfig, TempAllnewcutconfig, writeJsonObj, fileType);
	TempGenericheader.NewOldFlag = 1;
	vector<int> data_beamNumList = get_beamNumList();
	int TempBeamNumListSize = data_beamNumList.size();
	/*获取每一个仰角对应波位情况*/
	map<int, int> ElindexBeamPos;
	int index = 0;
	for (int i = 0; i < TempBeamNumListSize; i++)
	{
		for (int j = 0; j < data_beamNumList[i]; j++)
		{
			ElindexBeamPos[index] = i;
			index++;
		}
	}

	vector<PosELBegEnd> PosELBegEndVec(TempBeamNumListSize);
	vector<float> ZdrCalibrateVec(TempBeamNumListSize);
	vector<float> PhidpCalibrateVec(TempBeamNumListSize);

	/*获取每一个波位对应开始、结束仰角下标，< */
	PosELBegEndVec[0].Begindex = 0;
	PosELBegEndVec[0].Endindex = data_beamNumList[0];
	for (int i = 1; i < TempBeamNumListSize; i++)
	{
		PosELBegEndVec[i].Begindex = PosELBegEndVec[i - 1].Endindex;
		PosELBegEndVec[i].Endindex = PosELBegEndVec[i - 1].Endindex + data_beamNumList[i];
	}

	int data_iEl(RadarData::get_iEl()), data_iAz(RadarData::get_iAz()), data_iRange(RadarData::get_iRange());

	for (int i = 0; i < ZdrCalibrateVec.size(); i++)
	{
		int num = PosELBegEndVec[i].Endindex - PosELBegEndVec[i].Begindex;
		ZdrCalibrateVec[i] = accumulate(GlobalParam::ZdrCalibrationList.begin() + PosELBegEndVec[i].Begindex, GlobalParam::ZdrCalibrationList.begin() + PosELBegEndVec[i].Endindex, 0.0) / num * 1.0;
		PhidpCalibrateVec[i] = accumulate(GlobalParam::PhidpInitList.begin() + PosELBegEndVec[i].Begindex, GlobalParam::PhidpInitList.begin() + PosELBegEndVec[i].Endindex, 0.0) / num * 1.0;
	}

	/*计算波位内Zdr、Phidp的均值*/

	int az_num = 0, az_index_max = 0, rhiMode = writeJsonObj["MODE"]["RhiFlag"];
	if (rhiMode == 0)
	{
		az_num = 1;
		az_index_max = data_iAz;
	}
	else if (rhiMode == 1)
	{
		az_num = data_iAz;
		az_index_max = 1;
	}


	for (int rhi_index = 0; rhi_index < az_num; rhi_index++)
	{
		auto time = std::chrono::steady_clock::now();
		vector<int>& data_el_rangeList = RadarData::get_cite_el_rangeList();
		if (fileType == "can")
		{
			for (int i = 0; i < data_el_rangeList.size(); i++)
			{
				data_el_rangeList[i] = data_el_rangeList[0];
			}
		}

		vector<string> Comment_Data_Name;
		json TempObj;
		if (GlobalParam::Polarization == EPT_HoriAndVert || GlobalParam::Polarization == EPT_HoriOrVert)
		{
			TempObj = writeJsonObj["METEOROLOGYCHARACTER"]["Dual"];
		}
		else
		{
			TempObj = writeJsonObj["METEOROLOGYCHARACTER"]["Single"];
		}
		for (int i = 0; i < TempObj[fileType].size(); i++)
		{
			Comment_Data_Name.emplace_back(TempObj[fileType][i]);
		}
		int dataByte = 0, Data_num = 0;
		/*字节个数*/
		for (int i = 0; i < Comment_Data_Name.size(); i++)
		{
			dataByte += BinLength[Comment_Data_Name[i]];
		}
		Data_num = Comment_Data_Name.size();


		std::string file(writeJsonObj["CompressFlag"]);
		zipFile newZipFile = zipOpen((fileName + file).c_str(), APPEND_STATUS_CREATE);

		zip_fileinfo   zi = { 0 };
		zi.tmz_date.tm_sec = zi.tmz_date.tm_min = zi.tmz_date.tm_hour =
			zi.tmz_date.tm_mday = zi.tmz_date.tm_mon = zi.tmz_date.tm_year = 0;
		zi.dosDate = 0;
		zi.internal_fa = 0;
		zi.external_fa = 0;

		vector<string> outStamp;
		StringOperation strOperation;
		strOperation.SplitString(fileName, outStamp, "\\");
		zipOpenNewFileInZip(newZipFile, (outStamp[outStamp.size() - 1]).c_str(), &zi, NULL, 0, NULL, 0, NULL, Z_DEFLATED, 7);


		zipWriteInFileInZip(newZipFile, &TempGenericheader, sizeof(TempGenericheader));
		zipWriteInFileInZip(newZipFile, &TempSiteConfig, sizeof(TempSiteConfig));
		zipWriteInFileInZip(newZipFile, &TempTaskConfig, sizeof(TempTaskConfig));

		//写出扫描波束模块
		int TempWidth = TempSubpulseConfig.SubPulseWidth;
		for (int i = 0; i < TempTaskConfig.ScanBeamNumber; i++)
		{
			zipWriteInFileInZip(newZipFile, &TempBeamConfig[i], sizeof(TempBeamConfig[i]));
			if (TempSingleOrDual == EPT_Single)
			{
				for (int son = 0; son < 4; son++)
				{
					TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
					TempSubpulseConfig.HorNoise = GlobalParam::BasicNoise;
					TempSubpulseConfig.VerNoise = GlobalParam::BasicNoise;
					TempSubpulseConfig.HorCalibration = GlobalParam::BasicFactor;
					TempSubpulseConfig.VerCalibration = GlobalParam::BasicFactor;
					TempSubpulseConfig.ZdrCalibrate = ZdrCalibrateVec[i];
					TempSubpulseConfig.PhidpCalibrate = PhidpCalibrateVec[i];
					TempSubpulseConfig.LdrCalibrate = -25;
					zipWriteInFileInZip(newZipFile, &TempSubpulseConfig, sizeof(TempSubpulseConfig));
				}
			}
			else if (TempSingleOrDual == EPT_Dual)
			{
				TempSubpulseConfig.HorNoise = GlobalParam::BasicNoise;
				TempSubpulseConfig.VerNoise = GlobalParam::BasicNoise;
				TempSubpulseConfig.HorCalibration = GlobalParam::BasicFactor;
				TempSubpulseConfig.VerCalibration = GlobalParam::BasicFactor;
				TempSubpulseConfig.ZdrCalibrate = ZdrCalibrateVec[i];
				TempSubpulseConfig.PhidpCalibrate = PhidpCalibrateVec[i];
				TempSubpulseConfig.LdrCalibrate = -25;

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0] - GlobalParam::in_out_index;
				zipWriteInFileInZip(newZipFile, &TempSubpulseConfig, sizeof(TempSubpulseConfig));

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthNarrow1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = GlobalParam::in_out_index;
				zipWriteInFileInZip(newZipFile, &TempSubpulseConfig, sizeof(TempSubpulseConfig));

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0];
				zipWriteInFileInZip(newZipFile, &TempSubpulseConfig, sizeof(TempSubpulseConfig));

				TempSubpulseConfig.SubPulseWidth = GlobalParam::PulseWidthWide1[i] * 1000000;
				TempSubpulseConfig.PulsePoint = data_el_rangeList[0];
				zipWriteInFileInZip(newZipFile, &TempSubpulseConfig, sizeof(TempSubpulseConfig));
			}
		}
		//写出扫描配置块
		for (int i = 0; i < data_iEl; i++)
		{
			TempAllnewcutconfig[i].TxBeamIndex = ElindexBeamPos[i] + 1;
			TempAllnewcutconfig[i].TxBeamGain = TempBeamConfig[ElindexBeamPos[i]].TxBeamGain;
			zipWriteInFileInZip(newZipFile, &TempAllnewcutconfig[i], sizeof(TempAllnewcutconfig[i]));
		}

#pragma omp parallel for 
		for (int i = 0; i < data_iEl; i++)
		{
			for (int j = 0; j < data_iAz; j++)
			{
				auto& vec_dbZ = data_RadarData.arrDbz[i][j];
				auto& vec_dbZV = data_RadarData.arrDbzV[i][j];
				auto& vec_vel = data_RadarData.arrVel[i][j];
				auto& vec_velv = data_RadarData.arrVelV[i][j];
				auto& vec_wid = data_RadarData.arrWid[i][j];
				auto& vec_widv = data_RadarData.arrWidV[i][j];
				auto& vec_cc = data_RadarData.arrCc[i][j];
				auto& vec_zdr = data_RadarData.arrZdr[i][j];
				auto& vec_dp = data_RadarData.arrDp[i][j];
				auto& vec_kdp = data_RadarData.arrKdp[i][j];
				auto& vec_snr = data_RadarData.arrSnr[i][j];
				auto& vec_dbt = data_RadarData.arrDbt[i][j];
				float scale = Scale["dbz"], offset = Offset["dbz"];
				std::transform(vec_dbZ.begin(), vec_dbZ.end(), vec_dbZ.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = Scale["zc"], offset = Offset["zc"];
				std::transform(vec_dbZV.begin(), vec_dbZV.end(), vec_dbZV.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["v"], offset = NewOffset["v"];
				std::transform(vec_vel.begin(), vec_vel.end(), vec_vel.begin(), [scale, offset](float value) {
					if (value != NanValue && value < 125) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;

					});

				scale = NewScale["vc"], offset = NewOffset["vc"];
				std::transform(vec_velv.begin(), vec_velv.end(), vec_velv.begin(), [scale, offset](float value) {
					if (value != NanValue && value < 125) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});


				scale = NewScale["w"], offset = NewOffset["w"];
				std::transform(vec_wid.begin(), vec_wid.end(), vec_wid.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["wc"], offset = NewOffset["wc"];
				std::transform(vec_widv.begin(), vec_widv.end(), vec_widv.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["cc"], offset = NewOffset["cc"];
				std::transform(vec_cc.begin(), vec_cc.end(), vec_cc.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						value = (value > 1.2) ? 1.2 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});


				scale = NewScale["zdr"], offset = NewOffset["zdr"];
				std::transform(vec_zdr.begin(), vec_zdr.end(), vec_zdr.begin(), [scale, offset](float value) {
					if (value != NanValue && value < 100) {
						value = (value > 7.8) ? 7.8 : value;
						value = (value < -8) ? -8 : value;
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = Scale["dp"], offset = Offset["dp"];
				std::transform(vec_dp.begin(), vec_dp.end(), vec_dp.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["kdp"], offset = NewOffset["kdp"];
				std::transform(vec_kdp.begin(), vec_kdp.end(), vec_kdp.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = NewScale["snrh"], offset = NewOffset["snrh"];
				std::transform(vec_snr.begin(), vec_snr.end(), vec_snr.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});

				scale = Scale["dbt"], offset = Offset["dbt"];
				std::transform(vec_dbt.begin(), vec_dbt.end(), vec_dbt.begin(), [scale, offset](float value) {
					if (value != NanValue) {
						return value * scale + offset;
					}
					else
						return (float)EEIV_Single;
					});
			}
		}

		/*根据扫描时间计算波位时间均值*/
		float AzTime = GlobalParam::TimeResolution * 1.0 / az_index_max * 1.0;
		vector<float> PosTime(TempTaskConfig.ScanBeamNumber);
		float AzPosBegtime = AzTime / TempTaskConfig.ScanBeamNumber * 1.0;
		for (int i = 0; i < PosTime.size(); i++)
		{
			PosTime[i] = AzPosBegtime * (i + 1);
		}

		vector<int> data_velLabel = RadarData::get_velLabel();
		vector<float> data_elList = RadarData::get_elList();
		vector<vector<float>> data_el_azList = RadarData::get_el_azList();

		/*数据的写出*/
		for (int i = 0; i < data_iEl; i++)
		{
			//for (int j = 0; j < GlobalParam::Azlimit; j++)
			for (int j = 0; j < data_iAz; j++)
			{
				if (rhiMode == 1)
				{
					j = rhi_index;
				}
				//初始化数据头
				NewRadialHeader radialHeader;
				/*写入重频标志*/
				if (data_velLabel.size() > j)
					radialHeader.PRFFlag = MapPRFflag[data_velLabel[j]];

				radialHeader.RadialState = ERST_Mid;

				/*体扫的判断*/
				if (i == 0 && j == 0)
				{
					radialHeader.RadialState = ERST_ScanBegin;
				}
				else if (i == data_iEl - 1 && j == data_iAz - 1)
				{
					radialHeader.RadialState = ERST_ScanEnd;
				}
				else if (j == 0)
				{
					radialHeader.RadialState = ERST_azBegin;
				}
				else if (j == data_iAz - 1)
				{
					radialHeader.RadialState = ERST_azEnd;
				}

				/*计算该方位的时间*/
				float correctaztime = PosTime[ElindexBeamPos[i]] + j * AzTime;
				double fraction, integer;
				fraction = modf(correctaztime, &integer);
				DateOperation TempDataOper;
				//radialHeader.Seconds = TempDataOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds + int(integer) - GlobalParam::TimeResolution));
				radialHeader.Seconds = TempDataOper.calc_dates(RadarData::get_timeStamp(), (8 * Hour_Seconds + int(integer)));
				radialHeader.Microseconds = fraction * SecondsToMicrosecond;
				radialHeader.HorizontalEstimatedNoise = GlobalParam::BasicNoise * Noise_Scale;
				radialHeader.VerticalEstimatedNoise = GlobalParam::BasicNoise * Noise_Scale;
				radialHeader.SequenceNumber = i * data_iAz + j + 1;
				radialHeader.RadialNumber = j + 1;
				radialHeader.ElevationNumber = i + 1;
				radialHeader.Azimuth = data_el_azList[i][j];
				radialHeader.Elevation = data_elList[i];

				radialHeader.ScanBeamIndex = ElindexBeamPos[i] + 1;

				radialHeader.LengthData = data_el_rangeList[i] * dataByte + sizeof(NewMomentHeader) * Data_num;
				radialHeader.MomentNumber = Data_num;
				//写出数据头
				zipWriteInFileInZip(newZipFile, &radialHeader, sizeof(radialHeader));
				const byte_t* radialBytes = reinterpret_cast<const byte_t*>(&radialHeader);
				//写出所有的数据头和数据
				string strCommentDataNaem;
				for (int l = 0; l < Comment_Data_Name.size(); l++)
				{
					strCommentDataNaem = Comment_Data_Name[l];
					if (!Impl_WriteRadarData_CheckCharacterParam(strCommentDataNaem))
						continue;
					NewMomentHeader momentHeader;
					momentHeader.DataType = MomentDataType[strCommentDataNaem];
					momentHeader.Scale = Scale[strCommentDataNaem];
					momentHeader.Offset = Offset[strCommentDataNaem];
					momentHeader.BinLength = BinLength[strCommentDataNaem];
					momentHeader.Length = data_el_rangeList[i] * momentHeader.BinLength;
					zipWriteInFileInZip(newZipFile, &momentHeader, sizeof(momentHeader));
					if (momentHeader.DataType == EMDT_dBT)
					{
						std::vector<unsigned char> out_dbt(data_RadarData.arrDbt[i][j].begin(), data_RadarData.arrDbt[i][j].end());
						zipWriteInFileInZip(newZipFile, out_dbt.data(), data_el_rangeList[i]);

					}
					else if (momentHeader.DataType == EMDT_dBZ)//写入强度的径向数据
					{
						std::vector<unsigned char> out_dbzV(data_RadarData.arrDbz[i][j].begin(), data_RadarData.arrDbz[i][j].end());
						zipWriteInFileInZip(newZipFile, out_dbzV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_Zc)//写入强度的径向数据
					{
						std::vector<unsigned char> out_dbzVV(data_RadarData.arrDbzV[i][j].begin(), data_RadarData.arrDbzV[i][j].end());
						zipWriteInFileInZip(newZipFile, out_dbzVV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_V)//写入速度的径向数据
					{
						std::vector<unsigned char> out_velV(data_RadarData.arrVel[i][j].begin(), data_RadarData.arrVel[i][j].end());
						zipWriteInFileInZip(newZipFile, out_velV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_W)//写入谱宽的径向数据
					{
						std::vector<unsigned char> out_widV(data_RadarData.arrWid[i][j].begin(), data_RadarData.arrWid[i][j].end());
						zipWriteInFileInZip(newZipFile, out_widV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_Wc)//写入谱宽的径向数据
					{
						std::vector<unsigned char> out_widVV(data_RadarData.arrWidV[i][j].begin(), data_RadarData.arrWidV[i][j].end());
						zipWriteInFileInZip(newZipFile, out_widVV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_ZDR)//写入差分反射率的径向数据
					{
						std::vector<unsigned char> out_zdrV(data_RadarData.arrZdr[i][j].begin(), data_RadarData.arrZdr[i][j].end());
						zipWriteInFileInZip(newZipFile, out_zdrV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_CC)//写入相关系数的径向数据
					{
						std::vector<unsigned char> out_ccV(data_RadarData.arrCc[i][j].begin(), data_RadarData.arrCc[i][j].end());
						zipWriteInFileInZip(newZipFile, out_ccV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_DP)//写入差分相移的径向数据
					{
						std::vector<unsigned short> out_dp(data_RadarData.arrDp[i][j].size());
						std::transform(data_RadarData.arrDp[i][j].begin(), data_RadarData.arrDp[i][j].end(), out_dp.begin(), [](float value) {
							return static_cast<unsigned short>(value);
							});
						const byte_t* dp_bytes = reinterpret_cast<const byte_t*>(out_dp.data());
						zipWriteInFileInZip(newZipFile, dp_bytes, data_el_rangeList[i] * sizeof(short));
					}
					else if (momentHeader.DataType == EMDT_KDP)
					{
						std::vector<unsigned char> out_kdpV(data_RadarData.arrKdp[i][j].begin(), data_RadarData.arrKdp[i][j].end());
						zipWriteInFileInZip(newZipFile, out_kdpV.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_SNRH)
					{
						std::vector<unsigned char> out_snrH(data_RadarData.arrSnr[i][j].begin(), data_RadarData.arrSnr[i][j].end());
						zipWriteInFileInZip(newZipFile, out_snrH.data(), data_el_rangeList[i]);
					}
					else if (momentHeader.DataType == EMDT_Vc)
					{
						std::vector<unsigned char> out_velHV(data_RadarData.arrVelV[i][j].begin(), data_RadarData.arrVelV[i][j].end());
						zipWriteInFileInZip(newZipFile, out_velHV.data(), data_el_rangeList[i]);
					}
				}
			}
		}
		zipCloseFileInZip(newZipFile);
		zipClose(newZipFile, NULL);
		std::string timeStr = RunTime::ELAPSEDTIME(time);
		LOGINFO("[Inside] -- Compree  [{:s}] Finish, Running Time is {:s}s", writeJsonObj["CompressFlag"], timeStr);
	}
}
