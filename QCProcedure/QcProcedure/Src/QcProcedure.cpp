#include "QcProcedure.h"


SVariableData QcPreprocesses(SVariableData& Inputdata, json& QcJson, json hardWareJson, RadarDPPS& Dpps)
{
	SVariableData data_RadarData = Inputdata;
	data_RadarData.arrSnr = Dpps.Impl_RadarDPPS_Func(QcJson, data_RadarData.arrDbz);

	for (int i = 0; i < data_RadarData.arrDbz.size(); i++)
	{
		for (int j = 0; j < data_RadarData.arrDbz[i].size(); j++)
		{
			for (int k = 0; k < data_RadarData.arrDbz[i][j].size(); k++)
			{
				if (data_RadarData.arrSnr[i][j][k] == NanValue)
				{
					data_RadarData.arrCc[i][j][k] = NanValue;
					data_RadarData.arrDbt[i][j][k] = NanValue;
					data_RadarData.arrDbz[i][j][k] = NanValue;
					data_RadarData.arrDp[i][j][k] = NanValue;
					data_RadarData.arrVel[i][j][k] = NanValue;
					data_RadarData.arrVelV[i][j][k] = NanValue;
					data_RadarData.arrWid[i][j][k] = NanValue;
					data_RadarData.arrZdr[i][j][k] = NanValue;
					data_RadarData.arrKdp[i][j][k] = NanValue;
				}
			}
		}
	}

	if (Dpps._BasicNoise == -9999)
	{
		// 以源文件写出
		return Inputdata;
	}
	else if (Dpps._BasicNoise > 0)
	{
		NoiseRemove noiserm(QcJson, 2);
		noiserm.Impl_SnrRemoveAll(data_RadarData);
		noiserm.Impl_RatioThrRemoveAll(data_RadarData);

		// 信噪比结合速度滤噪
		//noiserm.Impl_SnrVelStd_Remove(data_RadarData.arrVel, data_RadarData.arrDbz, data_RadarData);

		DiscretePointRemove discreterm(QcJson);
		discreterm.Impl_RemoveAll(data_RadarData);

		data_RadarData.arrDbz = data_RadarData.arrSnr;
		data_RadarData.arrDbt = data_RadarData.arrDbz;
		return data_RadarData;
	}
	else if (Dpps._BasicNoise == 0)
	{
		cout << "_BasicNoise == " << Dpps._BasicNoise << "	Error!!!!" << endl;
		// 以源文件写出
		return Inputdata;
	}
}



short Get_Mode(vector<short> data, int n)
{
	int i = 0;
	int MaxCount = 1;
	int index = 0;
	while (i < n - 1)//遍历
	{
		int count = 1;
		int j;
		for (j = i; j < n - 1; j++)
		{
			if (data[j] == data[j + 1])//存在连续两个数相等，则众数+1
			{
				count++;
			}
			else
			{
				break;
			}
		}
		if (MaxCount < count)
		{
			MaxCount = count;//当前最大众数
			index = j;//当前众数标记位置
		}
		++j;
		i = j;//位置后移到下一个未出现的数字
	}

	return  data[index];
}

int GetDataMode(vector<int>& nums)
{
	std::map<int, int> freq;
	for (std::vector<int>::iterator it = nums.begin(); it != nums.end(); ++it) {
		freq[*it]++;
	}

	int mode = -1, max_freq = -1;
	for (std::map<int, int>::iterator it = freq.begin(); it != freq.end(); ++it) {
		if (it->second > max_freq) {
			mode = it->first;
			max_freq = it->second;
		}
	}
	//std::cout << "Mode: " << mode << '\n';
	return mode;
}

/*获取初始相位并写进文件*/
// 使用就近点的数据进行初始相位的统计,返回某层仰角的初始相位
vector<float>  CountNearbyInitdp(const vector<vector<vector<float>>>& inData, const vector<vector<vector<float>>>& snrData)
{
	int elnum = inData.size();
	int aznum = inData[0].size();
	int binnum = inData[0][0].size();

	vector<float> retruninit(elnum, 999);

	for (int el = 0; el < elnum; el++)
	{
		// 从每根径向的200个点开始统计，往外统计最多200个有效点，
		vector<int> sortDp;
		int countbinall = 0; // 用于计数
		int snrlow5 = 0;
		int snrhigh5 = 0;
		for (int j = 0; j < aznum; j++)
		{
			int countbin = 0; // 用于计数  每一根径向最大取200个点
			for (int k = 200; k < binnum; k++)
			{
				if (inData[el][j][k] != NanValue)
				{
					countbinall++;
					countbin++;
					sortDp.push_back(floor(inData[el][j][k] * 1.0 / 5.0)); // 向下取整
					if (snrData[el][j][k] < 5 && snrData[el][j][k] != NanValue)snrlow5++;
					if (snrData[el][j][k] >= 5 && snrData[el][j][k] != NanValue)snrhigh5++;
				}
				if (countbin > 300) break;
			}
		}
		if (sortDp.size() > 0) // 如果统计得到的数据量> 0我证明它统计到了
		{
			float low5radio = snrlow5 * 1.0 / countbinall * 1.0;
			float high5radio = snrhigh5 * 1.0 / countbinall * 1.0;

			if (high5radio > low5radio) //认为有统计的必要
			{
				sort(sortDp.begin(), sortDp.end());//数据由低到高进行排序
				int phidp_init = GetDataMode(sortDp);
				retruninit[el] = phidp_init * 5;
			}
		}
	}
	return retruninit;
}



SVariableData QcProcedure(SVariableData& InputData, json& QcJson, int RadarScanType)
{


	SVariableData radar_data = InputData;
	//运行效率统计
	auto beforeTime = std::chrono::steady_clock::now();
	auto afterTime = std::chrono::steady_clock::now();
	string TimesRecord;

	//TODO：质控缺少单双偏振的判断
	std::cout << "质控开始" << std::endl;
	//方位角数据
	auto& azV_elV = RadarData::get_cite_el_azList();
	//仰角数据
	auto& elV = RadarData::get_cite_elList();
	/*QC开关检查*/
	JsonValidation::SwitchCheck(QcJson);


	/*避雷针处理*/
	int isLightningArrester = QcJson["QCSwitch"]["isLightningArrester"];
	isLightningArrester = 0;
	if (isLightningArrester == 1 and RadarScanType != 5)
	{
		LightArrester light(QcJson);
		light.Impl_LightArrester_Func(azV_elV[0], radar_data.arrDbz, radar_data.arrZdr, radar_data.arrCc);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isLightningArrester = {:d} Finish, Running Time is {:s}s", isLightningArrester, TimesRecord);
	}

	/*------ZDR质控第一部分------Zdr径向滤波*/

	/*------ZDR质控第一部分------Zdr径向滤波*/
	int isBipolarZdrQc = QcJson["QCSwitch"]["isBipolarZdrQc"];

	/*下面两行要放在地物滤除之前进行*/
	int isRawZdrSmooth = QcJson["QCSwitch"]["isRawZdrSmooth"];

	if (isRawZdrSmooth == 1 && isBipolarZdrQc == 1 and RadarScanType != 5)
	{
		RadarZdrQc zdr_qc(QcJson["isBipolarZdrQc"]["isBipolarZdrQc_01"]);
		radar_data.arrZdr = zdr_qc.Impl_ZdrAzimuthFilter(radar_data.arrZdr);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isRawZdrSmooth = {:d} Finish, Running Time is {:s}s", isRawZdrSmooth, TimesRecord);
	}

	int isGrobRemove = QcJson["QCSwitch"]["isGrobRemove"];
	if (isGrobRemove == 4 and RadarScanType != 5)// 这里的dbt并未进行删除地物
	{
		std::vector<std::vector<std::vector<float>>> tempDbz(radar_data.arrDbz);
		std::vector<std::vector<std::vector<float>>> tempDp(radar_data.arrDp);
		NoiseRemove noiseremove(QcJson);//QcJson
		noiseremove.Impl_SnrRemoveSingle(tempDbz);
		for (int i = 0; i < radar_data.arrDbz.size(); i++)
			for (int j = 0; j < radar_data.arrDbz[i].size(); j++)
				for (int k = 0; k < radar_data.arrDbz[i][j].size(); k++)
					if (tempDbz[i][j][k] == NanValue)
						tempDp[i][j][k] = NanValue;
		DiscretePointRemove discreterm_for_ground(QcJson);
		auto dpfloat = discreterm_for_ground.Impl_RemoveDp(tempDp);
		GroundSuppression grobRemovenew;
		grobRemovenew.Impl_ClutterRemove_Zdr(dpfloat, radar_data, elV);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isGrobRemove = {:d} Finish, Running Time is {:s}s", isGrobRemove, TimesRecord);
	}


	/*------底噪滤除------*/
	int isNoiseRemove = QcJson["QCSwitch"]["isNoiseRemove"];

	if (RadarScanType == 5 and isNoiseRemove != 0)
	{
		isNoiseRemove = 4;
	}


	if (isNoiseRemove == 1 and RadarScanType != 5)				/*速度差值*/
	{
		NoiseRemove noiserm(QcJson);
		noiserm.Impl_VelDifferRemoveAll(radar_data);

		//noiserm.Impl_SnrRemoveSingle(radar_data.arrDbt); //TODO：删除该步骤

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isNoiseRemove = {:d} Finish, Running Time is {:s}s", isNoiseRemove, TimesRecord);
	}
	else if (isNoiseRemove == 2 and RadarScanType != 5)				/*信噪比*/
	{
		NoiseRemove noiserm(QcJson);
		noiserm.Impl_SnrRemoveAll(radar_data);
		//noiserm.Impl_SnrRemoveSingle(radar_data.arrDbt); //TODO：radar_data.arrDbt 合并
		noiserm.Impl_RatioThrRemoveAll(radar_data);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isNoiseRemove = {:d} Finish, Running Time is {:s}s", isNoiseRemove, TimesRecord);
	}
	else if (isNoiseRemove == 3 and RadarScanType != 5)				/*混合方法：TOD0：缺少最大不模糊速度的计算（从公共模块中获取）*/
	{
		int sumT = accumulate(GlobalParam::inOutIndexList.begin(), GlobalParam::inOutIndexList.end(), 0);
		if (sumT == 0)
		{
			NoiseRemove noiserm(QcJson);
			noiserm.Impl_SnrVelStd_Remove(radar_data.arrVel, radar_data.arrDbz, radar_data);

			TimesRecord = RunTime::ELAPSEDTIME(afterTime);
			LOGINFO("[Process] --  Radar Qc isNoiseRemove = {:d} Finish, Running Time is {:s}s", isNoiseRemove, TimesRecord);
		}
		else
		{
			//TODO：提示为双脉宽，判断
		}
	}
	else if (isNoiseRemove == 4)				/*信噪比*/
	{
		NoiseRemove noiserm(QcJson);
		noiserm.Impl_SnrRemoveAll(radar_data);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isNoiseRemove = {:d} Finish, Running Time is {:s}s", isNoiseRemove, TimesRecord);
	}


	int isProcessDiscretePt = QcJson["QCSwitch"]["isProcessDiscretePt"];

	if (RadarScanType == 5 and isProcessDiscretePt != 0)
	{
		isProcessDiscretePt = 2;
	}

	if (isProcessDiscretePt == 1)
	{
		DiscretePointRemove discreterm(QcJson);
		discreterm.Impl_RemoveAll(radar_data);
		radar_data.arrDbt = discreterm.Impl_RemoveDp(radar_data.arrDbt);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isProcessDiscretePt = {:d} Finish, Running Time is {:s}s", isProcessDiscretePt, TimesRecord);
	}
	else if (isProcessDiscretePt == 2)
	{
		DiscretePointRemove discreterm(QcJson);
		discreterm.Impl_RemoveAll_AzEl(radar_data);
		radar_data.arrDbt = discreterm.Impl_RemoveDp(radar_data.arrDbt);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isProcessDiscretePt = {:d} Finish, Running Time is {:s}s", isProcessDiscretePt, TimesRecord);
	}

	// TODO：模块自检
	int isCalibrate = QcJson["QCSwitch"]["isCalibrate"];
	if (isCalibrate == 1)
	{
		Calibrate calibrate(QcJson);
		calibrate.Impl_DbzCalibrate(radar_data.arrDbz, radar_data.arrDbt);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isCalibrate = {:d} Finish, Running Time is {:s}s", isCalibrate, TimesRecord);
	}

	int iEl = RadarData::get_iEl(), iAz = RadarData::get_iAz(), iRange = RadarData::get_iRange();
	vector<float> elList = RadarData::get_elList();


	// 海杂波滤除
	int32_t isSeaClutter = QcJson["QCSwitch"].value("isSeaClutter", -1);
	Vec3D<unsigned char>::Type SeaRemovePoint(iEl, Vec2D<unsigned char>::Type(iAz, std::vector<unsigned char>(iRange, 0)));
	if (isSeaClutter == 1 and RadarScanType != 5)
	{
		SeaClutterRemove SeaRemove(QcJson["isSeaClutter"], RadarData::get_el_rangeList(), elList, RadarData::get_cite_el_azList(), GlobalParam::LogResolution);
		SeaRemovePoint = SeaRemove.Impl_SeaClutterRemove(radar_data.arrDbz, radar_data.arrVelV, radar_data.arrCc, radar_data.arrDp);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isSeaClutter = {:d} Finish, Running Time is {:s}s", isSeaClutter, TimesRecord);
	}

	// 地物滤除
	isGrobRemove = QcJson["QCSwitch"].value("isGrobRemove", -1);
	Vec3D<unsigned char>::Type BayesRemovePoint(iEl, Vec2D<unsigned char>::Type(iAz, std::vector<unsigned char>(iRange, 0)));
	if (isGrobRemove == 1 and RadarScanType != 5)
	{
		float TempFactor = QcJson["isCalibrate"]["isCalibrate_01"]["factor"];
		BayesGrobRemove bayes(QcJson["isGrobRemove"], TempFactor, 1, GlobalParam::NoiseList, RadarData::get_el_rangeList());
		BayesRemovePoint = bayes.Impl_BayesGrobRemove(radar_data.arrDbz, radar_data.arrZdr, radar_data.arrDp, radar_data.arrVelV, elList, GlobalParam::GlobalVMAX);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isGrobRemove = {:d} Finish, Running Time is {:s}s", isGrobRemove, TimesRecord);
	}

	// 三波位滤除
	int32_t isBadThreeWave = QcJson["QCSwitch"].value("isBadThreeWave", -1);
	Vec3D<unsigned char>::Type BadThreeRemovePoint(iEl, Vec2D<unsigned char>::Type(iAz, std::vector<unsigned char>(iRange, 0)));
	if (isBadThreeWave == 1 and RadarScanType != 5)
	{
		SidelobeFilter sidelobeFilter(QcJson["isBadThreeWave"], RadarData::get_el_rangeList(), elList, GlobalParam::GlobalVMAX);
		BadThreeRemovePoint = sidelobeFilter.Impl_BadThreeWaveNew_Remove(radar_data.arrSnr, radar_data.arrDp, radar_data.arrVel, radar_data.arrCc);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isBadThreeWave = {:d} Finish, Running Time is {:s}s", isBadThreeWave, TimesRecord);
	}


	// 环状回波滤除
	int32_t isRingEchoRemove = QcJson["QCSwitch"].value("isRingEchoRemove", -1);
	Vec3D<unsigned char>::Type EchoRemovePoint(iEl, Vec2D<unsigned char>::Type(iAz, std::vector<unsigned char>(iRange, 0)));
	if (isRingEchoRemove == 1)
	{
		RingEchoRemove echoremove(QcJson["isRingEchoRemove"], RadarData::get_el_rangeList());
		EchoRemovePoint = echoremove.Impl_RingEchoRemove(radar_data.arrDp, radar_data.arrSnr);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isRingEchoRemove = {:d} Finish, Running Time is {:s}s", isRingEchoRemove, TimesRecord);
	}

	Vec3D<unsigned char>::Type HeightRemovePoint(iEl, Vec2D<unsigned char>::Type(iAz, std::vector<unsigned char>(iRange, 0)));
	// 高度滤除
	/*新增高度滤除*/
	int isRemoveHeight = 0;
	auto itemp = QcJson["isBadThreeWave"]["RemoveHeight"].find("isRemoveSwitch");
	if (itemp != QcJson["isBadThreeWave"]["RemoveHeight"].end()) { isRemoveHeight = QcJson["isBadThreeWave"]["RemoveHeight"]["isRemoveSwitch"]; }
	if (isRemoveHeight == 1)
	{
		vector<float> elList = RadarData::get_elList();
		float RemoveHeightVPT = 18;
		auto itemp = QcJson["isBadThreeWave"]["RemoveHeight"].find("height");
		if (itemp != QcJson["isBadThreeWave"]["RemoveHeight"].end()) { RemoveHeightVPT = QcJson["isBadThreeWave"]["RemoveHeight"]["height"]; }
		cout << "RemoveHeightVPT == " << RemoveHeightVPT << endl;
		int iEl = RadarData::get_iEl(), iAz = RadarData::get_iAz(), iRange = RadarData::get_iRange();
#pragma omp parallel for 
		for (int i = 0; i < iEl; i++)
			for (int j = 0; j < iAz; j++)
				for (int k = 0; k < iRange; k++)
				{
					if (sin(elList[i] / 180.0 * PI) * (k + 1) * 0.03 > RemoveHeightVPT)
					{
						HeightRemovePoint[i][j][k] = 1;
					}
				}
	}

	Vec3D<unsigned char>::Type RemoveResult(iEl, Vec2D<unsigned char>::Type(iAz, std::vector<unsigned char>(iRange, 0)));

	// 合并滤除结果
#pragma omp parallel for 
	for (int el = 0; el < iEl; ++el) {
		for (size_t az = 0; az < iAz; ++az) {
			for (size_t range = 0; range < iRange; ++range) {
				// 对应位置上元素求||
				RemoveResult[el][az][range] = BayesRemovePoint[el][az][range] || SeaRemovePoint[el][az][range] || BadThreeRemovePoint[el][az][range] || HeightRemovePoint[el][az][range] || EchoRemovePoint[el][az][range];
			}
		}
	}


	std::set<int> velLabelSet(RadarData::get_cite_velLabel().begin(), RadarData::get_cite_velLabel().end());

	// 保留数据
	int32_t isShipFilter = QcJson["QCSwitch"]["isShipFilter"];
	if (isShipFilter == 1 and velLabelSet.size() == 1 and RadarScanType != 5)
	{
		SVariableData shipRadarDataCopy = radar_data;
		int iEl = RadarData::get_iEl(), iAz = RadarData::get_iAz(), iRange = RadarData::get_iRange();
		vector<float> elList = RadarData::get_elList();
		json param = QcJson["isShipFilter"];
		int SwitchSum = isRemoveHeight + isSeaClutter + isGrobRemove + isBadThreeWave + isRingEchoRemove;
		ShipFilter shipFilter(iEl, iAz, iRange, elList, SwitchSum > 0, RemoveResult, param, QcJson);
		shipFilter.Impl_ShipFilter(shipRadarDataCopy.arrSnr, shipRadarDataCopy.arrDbz, shipRadarDataCopy.arrDbzV, shipRadarDataCopy.arrVel, shipRadarDataCopy.arrVelV, shipRadarDataCopy.arrWid,
			shipRadarDataCopy.arrWidV, shipRadarDataCopy.arrCc, shipRadarDataCopy.arrZdr, shipRadarDataCopy.arrDp, shipRadarDataCopy.arrKdp, shipRadarDataCopy.arrDbt);
		radar_data = shipRadarDataCopy;
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isShipFilter = {:d} Finish, Running Time is {:s}s", isShipFilter, TimesRecord);
	}
	else
	{
		// 滤除并集区域的杂波
#pragma omp parallel for 
		for (int i = 0; i < iEl; i++)
			for (int j = 0; j < iAz; j++)
				for (int k = 0; k < iRange; k++)
				{
					if (RemoveResult[i][j][k] == 1)
					{
						radar_data.arrDbz[i][j][k] = NanValue;
						radar_data.arrVelV[i][j][k] = NanValue;
						radar_data.arrSnr[i][j][k] = NanValue;
						radar_data.arrVel[i][j][k] = NanValue;
						radar_data.arrWid[i][j][k] = NanValue;
						radar_data.arrWidV[i][j][k] = NanValue;
						radar_data.arrCc[i][j][k] = NanValue;
						radar_data.arrZdr[i][j][k] = NanValue;
						radar_data.arrDp[i][j][k] = NanValue;
						radar_data.arrKdp[i][j][k] = NanValue;
					}
				}
	}


	int isStripeSmooth = QcJson["QCSwitch"]["isStripeSmooth"];
	if (isStripeSmooth == 1 and velLabelSet.size() == 2 and RadarScanType != 5)
	{
		int iEl = RadarData::get_iEl(), iAz = RadarData::get_iAz(), iRange = RadarData::get_iRange();
		StripeSmooth Stripe(QcJson["isStripeSmooth"]["isStripeSmooth_01"], iEl, iAz, iRange, RadarData::get_cite_velLabel());
		int isStripeSmooth_Spw = QcJson["isStripeSmooth"]["isStripeSmooth_01"]["isStripeSmooth_Spw"];
		if (isStripeSmooth_Spw == 1)
			radar_data.arrWid = Stripe.ImplStripeSmoothWidFunc(radar_data.arrWid);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isStripeSmooth = {:d} Finish, Running Time is {:s}s", isStripeSmooth, TimesRecord);
	}

	/*------离散点------*/
	if (isProcessDiscretePt == 1)
	{
		DiscretePointRemove discreterm(QcJson);
		discreterm.Impl_RemoveAll(radar_data);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isProcessDiscretePt = {:d} Finish, Running Time is {:s}s", isProcessDiscretePt, TimesRecord);
	}
	else if (isProcessDiscretePt == 2)
	{
		DiscretePointRemove discreterm(QcJson);
		discreterm.Impl_RemoveAll_AzEl(radar_data);
		radar_data.arrDbt = discreterm.Impl_RemoveDp(radar_data.arrDbt);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isProcessDiscretePt = {:d} Finish, Running Time is {:s}s", isProcessDiscretePt, TimesRecord);
	}





	/*------离散点------*/
	//isProcessDiscretePt = QcJson["QCSwitch"]["isProcessDiscretePt"];
	if (isProcessDiscretePt == 1)
	{
		DiscretePointRemove discreterm(QcJson);
		discreterm.Impl_RemoveAll(radar_data);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isProcessDiscretePt = {:d} Finish, Running Time is {:s}s", isProcessDiscretePt, TimesRecord);
	}
	else if (isProcessDiscretePt == 2)
	{
		DiscretePointRemove discreterm(QcJson);
		discreterm.Impl_RemoveAll_AzEl(radar_data);
		radar_data.arrDbt = discreterm.Impl_RemoveDp(radar_data.arrDbt);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isProcessDiscretePt = {:d} Finish, Running Time is {:s}s", isProcessDiscretePt, TimesRecord);
	}

#if 1

	vector<float>  initialPhase2 = CountNearbyInitdp(radar_data.arrDp, radar_data.arrSnr);

	cout << " ----------------------- CountNearbyInitdp new ---------------------------- " << endl;
	for (int i = 0; i < radar_data.arrZdr.size(); i++)
	{
		cout << initialPhase2[i] << ", ";
	}

	cout << endl;

	vector<short> initialPhase;
	for (int i = 0; i < radar_data.arrDp.size(); i++)
	{
		vector<short> sortDp;
		for (int j = 0; j < radar_data.arrDp[i].size(); j++)
		{
			for (int k = 0; k < 300; k++)
			{
				if (radar_data.arrDp[i][j][k] == NanValue) { continue; }
				sortDp.push_back(round(radar_data.arrDp[i][j][k] / 5.0));
			}
		}
		if (sortDp.size() == 0)
		{
			initialPhase.push_back(0);
		}
		else if (sortDp.size() > 0)
		{
			sort(sortDp.begin(), sortDp.end());//数据由低到高进行排序
			short phidp_init = Get_Mode(sortDp, sortDp.size());
			initialPhase.push_back(phidp_init * 5);
		}
	}


	vector<float> offsetZdr(radar_data.arrZdr.size());
	for (int i = 0; i < radar_data.arrZdr.size(); i++)
	{
		vector<float>ppiData;
		for (int j = 0; j < radar_data.arrZdr[i].size(); j++)
		{
			for (int k = 0; k < radar_data.arrZdr[i][j].size(); k++)
			{
				if (radar_data.arrZdr[i][j][k] == NanValue) { continue; }
				ppiData.push_back(radar_data.arrZdr[i][j][k]);
			}
		}
		if (ppiData.size() == 0) { continue; }
		offsetZdr[i] = 0 - accumulate(ppiData.begin(), ppiData.end(), 0.0) / ppiData.size();
	}

	cout << " ----------------------- CountNearbyInitdp old ---------------------------- " << endl;

	for (int i = 0; i < radar_data.arrZdr.size(); i++)
	{
		cout << initialPhase[i] << ", ";
	}


	cout << endl;

	for (int i = 0; i < radar_data.arrZdr.size(); i++)
	{
		cout << offsetZdr[i] << ", ";
	}

#endif


	// 新增波束顶正模块
	int isCorrection = QcJson["QCSwitch"]["isCorrection"];
	if (isCorrection == 1)
	{
		BeamCorrect beamCorr(QcJson["isCorrection"]);
		beamCorr.Impl_BeamCorrect_Func(radar_data.arrDbz, radar_data.arrCc, radar_data.arrZdr);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isCorrection = {:d} Finish, Running Time is {:s}s", isCorrection, TimesRecord);
	}

	int isPhidpHvVel = QcJson["QCSwitch"]["isPhidpHvVel"];
	if (isPhidpHvVel == 1 and RadarScanType != 5 and GlobalParam::RadarMode == 0)
	{
		int HvBegbinFold = QcJson["isPhidpHvVel"]["isPhidpHvVel_01"]["HvBegbinFold"];
		vector<vector<vector<float>>> arrDpVel = radar_data.arrDp;
		Phidp_Fold flodp;
		arrDpVel = flodp.Phidp_Fold_Interface(arrDpVel, 33, GlobalParam::LogResolution); //TODO：常量

		HvVel hvel(HvBegbinFold);
		radar_data.arrVel = hvel.ImplHvVel(arrDpVel, radar_data.arrVel, radar_data.arrVelV);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isPhidpHvVel = {:d} Finish, Running Time is {:s}s", isPhidpHvVel, TimesRecord);
	}


	// 保留一份未进行速度退模糊的数据
	Vec3D<float>::Type WriteTempVel = radar_data.arrVel;

	// 数据平滑
	int isRadarSmooth = QcJson["QCSwitch"]["isRadarSmooth"];
	if (isRadarSmooth == 1 and RadarScanType != 5)
	{
		RadarSmooth radarsmooth(QcJson);

		int iEl = RadarData::get_iEl(), iAz = RadarData::get_iAz(), iRange = RadarData::get_iRange();
		bool needZdrSmooth = isBipolarZdrQc == 2 ? false : true;
		vector<vector<vector<float>>> PhidpMax = vector<vector<vector<float>>>(iEl, vector<vector<float>>(iAz, vector<float>(iRange, 180)));
		radarsmooth.Impl_RadarSmooth_Func(radar_data, GlobalParam::GlobalVMAX, PhidpMax, needZdrSmooth);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isRadarSmooth = {:d} Finish, Running Time is {:s}s", isRadarSmooth, TimesRecord);
	}




	/*-------速度退模糊---------*/
	/*读一下rawdata的数据，后续新版舍弃*/
	int isVelDealiasing = QcJson["QCSwitch"]["isVelDealiasing"];
	// 速度退模糊开关校验
	if (isVelDealiasing == 1 and velLabelSet.size() == 2)
	{
		LOGWARN("[Process] --  Radar Qc isVelDealiasing = {:d} , but PRTnum == {:d}, Check related parameters !!!", isVelDealiasing, velLabelSet.size());
		isVelDealiasing = 2;
	}
	else if (isVelDealiasing == 2 and velLabelSet.size() == 1)
	{
		LOGWARN("[Process] --  Radar Qc isVelDealiasing = {:d} , but PRTnum == {:d}, Check related parameters !!!", isVelDealiasing, velLabelSet.size());
		isVelDealiasing = 1;
	}
	else if (isVelDealiasing == 4 and velLabelSet.size() == 1)
	{
		LOGWARN("[Process] --  Radar Qc isVelDealiasing = {:d} , but PRTnum == {:d}, Check related parameters !!!", isVelDealiasing, velLabelSet.size());
		isVelDealiasing = 1;
	}

	if (isVelDealiasing == 1 and RadarScanType != 5)
	{
		VelocityDealiasing dealias(QcJson["isVelDealiasing"]["isVelDealiasing_01"], true, GlobalParam::VelMaxAll["PRTwide1"], GlobalParam::RadarMode);
		dealias.Impl_PreTreatment(radar_data);

		auto vel_result = dealias.Impl_DealiasingProcess(true);
		//auto vel_result = dealias.Impl_DealiasingProcess();

		radar_data.arrVel = dealias.Impl_PostProcess(vel_result);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isVelDealiasing = {:d} Finish, Running Time is {:s}s", isVelDealiasing, TimesRecord);
	}
	else if (isVelDealiasing == 2 and RadarScanType != 5)
	{
		int iEl = RadarData::get_iEl(), iAz = RadarData::get_iAz(), iRange = RadarData::get_iRange();
		DoublePRTVel DPRTVel(QcJson["isVelDealiasing"]["isVelDealiasing_02"], iEl, iAz, iRange, RadarData::get_cite_velLabel(), GlobalParam::PRTwide1List, GlobalParam::PRTwide2List);
		radar_data.arrVel = DPRTVel.ImplDoublePRTVelFunc(radar_data.arrVel, GlobalParam::GlobalVMAX);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isVelDealiasing = {:d} Finish, Running Time is {:s}s", isVelDealiasing, TimesRecord);
	}
	else if (isVelDealiasing == 4 and velLabelSet.size() == 2 and RadarScanType != 5)
	{
		DoublePRFVelDeal  PRFVelDeal(GlobalParam::VelMaxAll, GlobalParam::inOutIndexList, RadarData::get_cite_velLabel());
		radar_data.arrVel = PRFVelDeal.ImplDoublePRFVelDealFunc(radar_data.arrVel);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isVelDealiasing = {:d} Finish, Running Time is {:s}s", isVelDealiasing, TimesRecord);
	}

	radar_data.arrVelV = WriteTempVel;
	// 填充算法
	int isFillHole = QcJson["QCSwitch"]["isFillHole"];
	if (isFillHole == 1 and RadarScanType != 5)
	{
		FillHole qcAlgorithm;
		qcAlgorithm.DoFillHole(radar_data, QcJson["isFillHole"]["isFillHole_01"]);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isFillHole = {:d} Finish, Running Time is {:s}s", isFillHole, TimesRecord);
	}
	if (isFillHole == 2 and RadarScanType != 5)
	{
		FillHole qcAlgorithm;
		qcAlgorithm.DoFillHole_snr(radar_data, BayesRemovePoint, QcJson["isFillHole"]["isFillHole_02"]);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isFillHole = {:d} Finish, Running Time is {:s}s", isFillHole, TimesRecord);
	}

	int isRemovingBurr = QcJson["QCSwitch"]["isRemovingBurr"];
	if (isRemovingBurr == 1 and RadarScanType != 5)
	{
		BurrRemoval remove_burr;
		radar_data.arrDbz = remove_burr.Impl_DbzRemovingBurr_All(radar_data);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isRemovingBurr = {:d} Finish, Running Time is {:s}s", isRemovingBurr, TimesRecord);
	}

	// Zdr 质控
	if (isBipolarZdrQc == 1 and RadarScanType != 5)
	{
		RadarZdrQc zdr_qc(QcJson["isBipolarZdrQc"]["isBipolarZdrQc_01"]);
		/*整体异常值去除*/
		zdr_qc.Impl_OverallOutliersFilter(radar_data.arrZdr);
		/*径向异常点去除*/
		radar_data.arrZdr = zdr_qc.Impl_OutliersHandler(radar_data.arrZdr);
		/*Zdr处理*/
		radar_data.arrZdr = zdr_qc.Impl_ZdrSmoothing(radar_data.arrZdr, radar_data.arrSnr);
		//radar_data.arrZdr = zdr_qc.Impl_ZdrSmoothing(radar_data.arrZdr);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isBipolarZdrQc = {:d} Finish, Running Time is {:s}s", isBipolarZdrQc, TimesRecord);
	}

	else if (2 == isBipolarZdrQc and RadarScanType != 5)
	{
		RadarZdrQcNew zdrqc;
		int iEl = RadarData::get_iEl(), iAz = RadarData::get_iAz(), iRange = RadarData::get_iRange();
		radar_data.arrZdr = zdrqc.Impl_RadarZdrQcNew_ZdrQc(radar_data.arrZdr, radar_data.arrDbz, iEl, iAz, iRange, QcJson["isBipolarZdrQc"]["isBipolarZdrQc_02"]);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isBipolarZdrQc = {:d} Finish, Running Time is {:s}s", isBipolarZdrQc, TimesRecord);
	}
	else if (3 == isBipolarZdrQc and RadarScanType != 5)
	{
		RadarZdrQcNew zdrqc;
		radar_data.arrZdr = zdrqc.Impl_RadarZdrQc_quickQCFilter(radar_data.arrZdr, QcJson["isBipolarZdrQc"]["isBipolarZdrQc_03"]);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isBipolarZdrQc = {:d} Finish, Running Time is {:s}s", isBipolarZdrQc, TimesRecord);
	}

	// CC质控
	int isBipolarCcQc = QcJson["QCSwitch"]["isBipolarCcQc"];
	if (isBipolarCcQc == 1 and RadarScanType != 5)
	{
		/*------CC质控------*/
		RadarCcQc cc_qc(QcJson["isBipolarCcQc"], isBipolarCcQc);
		radar_data.arrCc = cc_qc.Impl_RadarCcQc_func(radar_data.arrSnr, radar_data.arrCc);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isBipolarCcQc = {:d} Finish, Running Time is {:s}s", isBipolarCcQc, TimesRecord);
	}
	else if (isBipolarCcQc == 2 and RadarScanType != 5)
	{
		/*------CC质控------*/
		RadarCcQc cc_qc(QcJson["isBipolarCcQc"], isBipolarCcQc);
		radar_data.arrCc = cc_qc.Impl_RadarCcQc_func2(radar_data.arrCc);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isBipolarCcQc = {:d} Finish, Running Time is {:s}s", isBipolarCcQc, TimesRecord);
	}

	if (isStripeSmooth == 1 and velLabelSet.size() == 2 and RadarScanType != 5)
	{
		int iEl = RadarData::get_iEl(), iAz = RadarData::get_iAz(), iRange = RadarData::get_iRange();
		StripeSmooth Stripe(QcJson["isStripeSmooth"]["isStripeSmooth_01"], iEl, iAz, iRange, RadarData::get_cite_velLabel());
		int isStripeSmooth_Cc = QcJson["isStripeSmooth"]["isStripeSmooth_01"]["isStripeSmooth_Cc"];
		if (isStripeSmooth_Cc == 1)
			radar_data.arrCc = Stripe.ImplStripeSmoothCcFunc(radar_data.arrCc);
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isStripeSmooth = {:d} Finish, Running Time is {:s}s", isStripeSmooth, TimesRecord);
	}

	/*------Phidp & Kdp质控 ------*/
	int isBipolarPhidpKdpQc = QcJson["QCSwitch"]["isBipolarPhidpKdpQc"];
	if (isBipolarPhidpKdpQc == 1 and RadarScanType != 5)
	{
		RadarPhidpKdpQc phidp_kdp_qc(QcJson["isBipolarPhidpKdpQc"]["isBipolarPhidpKdpQc_01"], GlobalParam::RadarMode, radar_data.arrDp, radar_data.arrDbz);
		//异常点滤除
		auto clear_Dp = phidp_kdp_qc.Impl_RemoveAnomalies(radar_data.arrSnr, radar_data.arrDp);
		//Phidp去折叠
		auto final_Dp = phidp_kdp_qc.Impl_PhidpProcess(clear_Dp);
		// 噪声滤除
		std::vector<std::vector<std::vector<float>>> RemoveErrorDp = phidp_kdp_qc.Impl_PhidpRemoveError(final_Dp);
		// Phidp 平滑
		std::vector<std::vector<std::vector<float>>> SmoothDP = phidp_kdp_qc.ImplSmoothDpFunc(RemoveErrorDp, 30);
		vector<float> elList = RadarData::get_elList();
		auto [Final_Dp_Result, Final_Kdp_Result] = phidp_kdp_qc.Impl_KdpProcess(SmoothDP, radar_data, elList);
		radar_data.arrDp = Final_Dp_Result;
		radar_data.arrKdp = Final_Kdp_Result;

		int iEl = RadarData::get_iEl(), iAz = RadarData::get_iAz(), iRange = RadarData::get_iRange();
#pragma omp parallel for 
		for (int el = 0; el < iEl; ++el)
		{
			for (int az = 0; az < iAz; ++az)
			{
				for (int bin = 0; bin < iRange; ++bin)
				{
					if (radar_data.arrKdp[el][az][bin] == NanValue and radar_data.arrDbz[el][az][bin] != NanValue)
					{
						radar_data.arrKdp[el][az][bin] = 0;
					}
					if (radar_data.arrDp[el][az][bin] == NanValue and radar_data.arrDbz[el][az][bin] != NanValue)
					{
						radar_data.arrDp[el][az][bin] = 0;
					}
				}
			}
		}
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isBipolarPhidpKdpQc = {:d} Finish, Running Time is {:s}s", isBipolarPhidpKdpQc, TimesRecord);
	}

	// 先存储订正前的，后续更改
	radar_data.arrDbzV = radar_data.arrDbz;
	radar_data.arrZdrV = radar_data.arrZdr;


	/*------衰减订正 ------*/
	int isAttCorrection = QcJson["QCSwitch"]["isAttCorrection"];
	if (isAttCorrection == 1 and RadarScanType != 5)
	{
		//cout << "isAttCorrection == " << isAttCorrection << endl;
		AttenuationCorrection attcorrention;
		attcorrention.Impl_DbzAttCorrection(radar_data.arrDbz);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isAttCorrection = {:d} Finish, Running Time is {:s}s", isAttCorrection, TimesRecord);
	}
	else if (isAttCorrection == 2 and RadarScanType != 5)
	{
		//cout << "isAttCorrection == " << isAttCorrection << endl;
		AttenuationCorrection attcorrention;
		attcorrention.Impl_AttCorrectionByKdp(QcJson["isAttCorrection"]["isAttCorrection_02"], radar_data.arrDbz, radar_data.arrZdr, radar_data.arrKdp);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isAttCorrection = {:d} Finish, Running Time is {:s}s", isAttCorrection, TimesRecord);
	}

	// 超分算法
	int isSuperResolution = QcJson["QCSwitch"]["isSuperResolution"];
	if (isSuperResolution == 1 and RadarScanType != 5)
	{
		/*1代表除dp和vel之外其他做均值，0代表旧方法*/
		int method = QcJson["isSuperResolution"]["isSuperResolution_01"]["Method"];
		SuperResolution superResolution(QcJson["isSuperResolution"]["isSuperResolution_01"], radar_data.arrDbz);
		auto new_el_az_list = superResolution.Impl_ProcessAll(radar_data, method);
		/*对单一一个量超分辨，1代表复数域方法，0代码均值方法*/
		RadarData::get_cite_iAz() = new_el_az_list[0].size();
		RadarData::get_cite_el_azList() = std::move(new_el_az_list);

		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isSuperResolution = {:d} Finish, Running Time is {:s}s", isSuperResolution, TimesRecord);
	}

	// 分辨率修改
	int isResolutionChange = QcJson["QCSwitch"]["isResolutionChange"];
	if (isResolutionChange == 1 and RadarScanType != 5)
	{
		int iAz = RadarData::get_iAz(), iEl = RadarData::get_iEl(), iRange = RadarData::get_iRange();
		float oldResolution = 360.0 / iAz;
		float newResolution = QcJson["isResolutionChange"]["value"];
		float setp = QcJson["isResolutionChange"]["stepThreshold"];

		//SVariableData& data = RadarData::get_cite_data();
		vector<vector<float>>& oldazList = RadarData::get_cite_el_azList();
		Resolution resolution(iEl, iAz, iRange, QcJson["isResolutionChange"]);
		if (oldResolution > newResolution)
		{
			resolution.RiseResolution(oldResolution, radar_data, oldazList, newResolution, setp);
		}
		else
		{
			resolution.ReduceResolution(oldResolution, radar_data, oldazList, newResolution);
		}
		RadarData::set_iAz(oldazList[0].size());
		TimesRecord = RunTime::ELAPSEDTIME(afterTime);
		LOGINFO("[Process] --  Radar Qc isResolutionChange = {:d} Finish, Running Time is {:s}s", isResolutionChange, TimesRecord);
	}



	// Can数据写出
	Vec3D<float>::Type Tempdata = radar_data.arrDbz; radar_data.arrDbz = radar_data.arrDbzV; radar_data.arrDbzV = Tempdata;
	Tempdata = radar_data.arrZdr; radar_data.arrZdr = radar_data.arrZdrV; radar_data.arrZdrV = Tempdata;
	Tempdata = radar_data.arrVel; radar_data.arrVel = radar_data.arrVelV; radar_data.arrVelV = Tempdata;

	// 数据精度的保留处理 * 10 --> Round --> /10 ;; 设计的物理量：强度、速度、谱宽、信噪、dbt
#pragma omp parallel for 
	for (int el = 0; el < iEl; ++el)
	{
		for (int az = 0; az < iAz; ++az)
		{
			for (int bin = 0; bin < iRange; ++bin)
			{
				// dbz
				if (radar_data.arrDbz[el][az][bin] != NanValue)
					radar_data.arrDbz[el][az][bin] = round(radar_data.arrDbz[el][az][bin] * 10) / 10.0;

				// dbt
				if (radar_data.arrDbt[el][az][bin] != NanValue)
					radar_data.arrDbt[el][az][bin] = round(radar_data.arrDbt[el][az][bin] * 10) / 10.0;

				// snr
				if (radar_data.arrSnr[el][az][bin] != NanValue)
					radar_data.arrSnr[el][az][bin] = round(radar_data.arrSnr[el][az][bin] * 10) / 10.0;

				// zc
				if (radar_data.arrDbzV[el][az][bin] != NanValue)
					radar_data.arrDbzV[el][az][bin] = round(radar_data.arrDbzV[el][az][bin] * 10) / 10.0;


				// vel
				if (radar_data.arrVel[el][az][bin] != NanValue)
					radar_data.arrVel[el][az][bin] = round(radar_data.arrVel[el][az][bin] * 10) / 10.0;

				// spw
				if (radar_data.arrWid[el][az][bin] != NanValue)
					radar_data.arrWid[el][az][bin] = round(radar_data.arrWid[el][az][bin] * 10) / 10.0;
			}
		}
	}


	return radar_data;
}


