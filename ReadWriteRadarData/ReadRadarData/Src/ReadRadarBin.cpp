#include "ReadRadarBin.h"


Readbin::Readbin(const string filepath, int RadarDataNum, float azOffset, int beamPosNum, int in_out_index)
{
	this->_filepath = filepath;
	_DualRadarDataNum = RadarDataNum;
	_azOffset = azOffset;
	_BeamPosNum = beamPosNum;
	_NarrowSum = in_out_index;
}


int Readbin::ImplReadBinAnalysis()
{
	auto beforeTime = std::chrono::steady_clock::now();
	auto afterTime = std::chrono::steady_clock::now();
	string TimesRecord;
	ReadBinPackageData();
	TimesRecord = RunTime::ELAPSEDTIME(afterTime);
	LOGINFO("[Process] --  Radar Bin ReadBinPackageData Finish, Running Time is {:s}s", TimesRecord);
	FillBinPackageData();
	TimesRecord = RunTime::ELAPSEDTIME(afterTime);
	LOGINFO("[Process] --  Radar Bin FillBinPackageData Finish, Running Time is {:s}s", TimesRecord);
	BinDataFormatConvert();
	TimesRecord = RunTime::ELAPSEDTIME(afterTime);
	LOGINFO("[Process] --  Radar Bin BinDataFormatConvert Finish, Running Time is {:s}s", TimesRecord);
	return 0;
}

int Readbin::ReadBinPackageData()
{
	// 读取文件
	FILE* TempFileRead = fopen(_filepath.c_str(), "rb+");
	// 遍历文件，读取每一包数据，复制给_BinPackageData进行数据存储 结束标记
	DualDataHeader TempDualData;
	vector<int> TempBinPackageElVLabel(_BeamPosNum, 0);
	vector<vector<short>> TempBinBeamData(_BeamPosNum);
	vector <DualDataHeader >TempBinPackageHeadData(_BeamPosNum);
	_BinPackageBinnum.resize(_BeamPosNum);

	bool TempReadHead = false;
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
	//TempReadHead = true;
	int index = 0;
	/*先找到0波位，对数据内部进行初始化*/
	while (true)
	{
		if (TempReadHead) { fread(&TempBinHeader, sizeof(TempBinHeader), 1, TempFileRead); }
		// 读取头部信息
		fread(&TempDualData, sizeof(DualDataHeader), 1, TempFileRead);
		int BeamPosAllLength = _DualRadarDataNum * TempDualData.beamNum * TempDualData.dataLength;
		vector<short> TempBeamPosdata(BeamPosAllLength);
		// 读取数据信息
		fread(TempBeamPosdata.data(), BeamPosAllLength * sizeof(short), 1, TempFileRead);
		/*找到0波位才开始存储数据*/
		if (TempDualData.elVLabel == 0)
		{
			// 存储头部信息
			TempBinPackageHeadData[TempDualData.elVLabel] = TempDualData;
			// 存储数据信息
			TempBinBeamData[TempDualData.elVLabel] = TempBeamPosdata;
			// 存储波位号
			TempBinPackageElVLabel[TempDualData.elVLabel] = TempDualData.elVLabel + 1;

			// 存储每个波位对应的波束个数
			_BinPackageBinnum[TempDualData.elVLabel].beamNum = TempDualData.beamNum;
			// 存储每个波位对应的盲区库数
			_BinPackageBinnum[TempDualData.elVLabel].blind = TempDualData.blind;
			// 存储每个波位对应的窄脉冲库数
			_BinPackageBinnum[TempDualData.elVLabel].narrowSum = TempDualData.narrowSum;
			// 存储每个波位对应的总距离库数
			_BinPackageBinnum[TempDualData.elVLabel].dataLength = TempDualData.dataLength;
			break;
		}
	}
	int TempelVLabel = TempDualData.elVLabel;
	// 直接分段处理

	while (true)
	{
		if (TempReadHead) { fread(&TempBinHeader, sizeof(TempBinHeader), 1, TempFileRead); }
		// 读取头部信息
		int errorflag = fread(&TempDualData, sizeof(DualDataHeader), 1, TempFileRead);
		if (errorflag <= 0) break;

		// 当前波位号为0 or 后来的波位号 < 之前存储的最后一个波位的波位号 开始分段处理
		if (TempDualData.elVLabel == 0 or TempDualData.elVLabel < TempelVLabel)
		{
			//cout << "index = " << index << "：";
			//cout << "  存在分段" << endl;
			// 认定方位开始了，则保存上一个方位的信息
			_BinPackageHeadData.emplace_back(TempBinPackageHeadData);
			_BinPackageData.emplace_back(TempBinBeamData);
			_BinPackageElVLabel.emplace_back(TempBinPackageElVLabel);

			TempBinPackageHeadData.clear();
			TempBinBeamData.clear();
			TempBinPackageElVLabel.clear();

			TempBinBeamData.resize(_BeamPosNum);
			TempBinPackageHeadData.resize(_BeamPosNum);
			TempBinPackageElVLabel.resize(_BeamPosNum, 0);
			index++;

		}
		// 存储数据 and 头部信息
		TempBinPackageHeadData[TempDualData.elVLabel] = TempDualData;
		TempBinPackageElVLabel[TempDualData.elVLabel] = TempDualData.elVLabel + 1;

		int BeamPosAllLength = _DualRadarDataNum * TempDualData.beamNum * TempDualData.dataLength;
		vector<short> TempBeamPosdata(BeamPosAllLength);
		fread(TempBeamPosdata.data(), BeamPosAllLength * sizeof(short), 1, TempFileRead);
		TempBinBeamData[TempDualData.elVLabel] = TempBeamPosdata;



		// 存储每个波位对应的波束个数
		_BinPackageBinnum[TempDualData.elVLabel].beamNum = TempDualData.beamNum;
		// 存储每个波位对应的盲区库数
		_BinPackageBinnum[TempDualData.elVLabel].blind = TempDualData.blind;
		// 存储每个波位对应的窄脉冲库数
		_BinPackageBinnum[TempDualData.elVLabel].narrowSum = TempDualData.narrowSum;
		// 存储每个波位对应的总距离库数
		_BinPackageBinnum[TempDualData.elVLabel].dataLength = TempDualData.dataLength;

		TempelVLabel = TempDualData.elVLabel;
	}

	/*直接存储最后一个*/
	_BinPackageHeadData.emplace_back(TempBinPackageHeadData);
	_BinPackageData.emplace_back(TempBinBeamData);
	_BinPackageElVLabel.emplace_back(TempBinPackageElVLabel);


	vector <DualDataHeader >().swap(TempBinPackageHeadData);
	vector<vector<short>>().swap(TempBinBeamData);
	vector<int>().swap(TempBinPackageElVLabel);

	fclose(TempFileRead);
	return 0;
}


int Readbin::FillBinPackageData()
{
	// _BinPackageHeadData.size() 相当于方位个数。遍历方位
	for (int azindex = 0; azindex < _BinPackageHeadData.size(); azindex++)
	{
		int NanZeroCount = std::count_if(_BinPackageElVLabel[azindex].begin(), _BinPackageElVLabel[azindex].end(), [](int i) {return i != 0; });
		// 如果相等，代表你这个方位的数据是好的，直接复制即可
		if (NanZeroCount == _BeamPosNum)
		{
			// 复制头部信息
			_FillBinPackageHeadData.emplace_back(_BinPackageHeadData[azindex]);
			// 复制数据信息
			_FillBinPackageData.emplace_back(_BinPackageData[azindex]);
		}
		// 认为这个方位的数据值得拯救
		else if (NanZeroCount > _BeamPosNum / 2 and NanZeroCount < _BeamPosNum)// 如果你超过了一半以上 并且你的实际个数 < 理论波位个数
		{
			// 0波位丢失的处理
			if (_BinPackageElVLabel[azindex][0] == 0)
			{
				// 循环寻找不为0的第一个波位
				// _BinPackageElVLabel：里头存储的波位号 + 1
				auto Tempiter = find_if(_BinPackageElVLabel[azindex].begin(), _BinPackageElVLabel[azindex].end(), [](int i) {return i != 0; });
				// 计算下标
				int Tempindex = Tempiter - _BinPackageElVLabel[azindex].begin();

				// 头信息的复制
				_BinPackageHeadData[azindex][0] = _BinPackageHeadData[azindex][Tempindex];
				// 关键字段的修改

				_BinPackageHeadData[azindex][0].elVLabel = 0;
				_BinPackageHeadData[azindex][0].beamNum = _BinPackageBinnum[0].beamNum;
				_BinPackageHeadData[azindex][0].blind = _BinPackageBinnum[0].blind;
				_BinPackageHeadData[azindex][0].narrowSum = _BinPackageBinnum[0].narrowSum;
				_BinPackageHeadData[azindex][0].dataLength = _BinPackageBinnum[0].dataLength;
				// 使用真正的距离点数、波束个数进行空数据的创造
				int BeamPosAllLength = _DualRadarDataNum * _BinPackageBinnum[0].beamNum * _BinPackageBinnum[0].dataLength;
				vector<short> TempBeamPosdata(BeamPosAllLength, 0);
				_BinPackageData[azindex][0] = TempBeamPosdata;
			}

			for (int beamindex = 1; beamindex < _BinPackageElVLabel[azindex].size(); beamindex++)
			{
				// 如果当前方位存在丢包，但是下一个方位不存在丢包，则进行填充
				if (_BinPackageElVLabel[azindex][beamindex] == 0)
				{
					// 没有可以借鉴的数据，
					// 头部信息的处理：那就使用该方位的不为空的波位头信息复制。同一方位不同波位的角度相差不大。可直接复制，但是波束个数、盲区点数、窄脉冲点数、距离库数需替换为真正的数据
					// 数据信息的处理：使用真正的距离点数、波束个数进行空数据的创造
					_BinPackageHeadData[azindex][beamindex] = _BinPackageHeadData[azindex][beamindex - 1];

					_BinPackageHeadData[azindex][beamindex].elVLabel = beamindex;
					_BinPackageHeadData[azindex][beamindex].beamNum = _BinPackageBinnum[beamindex].beamNum;
					_BinPackageHeadData[azindex][beamindex].blind = _BinPackageBinnum[beamindex].blind;
					_BinPackageHeadData[azindex][beamindex].narrowSum = _BinPackageBinnum[beamindex].narrowSum;
					_BinPackageHeadData[azindex][beamindex].dataLength = _BinPackageBinnum[beamindex].dataLength;
					// 补偿的时候数据需要进行空值补偿，头部信息复制上一个的即可
					int BeamPosAllLength = _DualRadarDataNum * _BinPackageBinnum[beamindex].beamNum * _BinPackageBinnum[beamindex].dataLength;
					vector<short> TempBeamPosdata(BeamPosAllLength, 0);
					_BinPackageData[azindex][beamindex] = TempBeamPosdata;
				}
			}

			// 复制头部信息
			_FillBinPackageHeadData.emplace_back(_BinPackageHeadData[azindex]);
			// 复制数据信息
			_FillBinPackageData.emplace_back(_BinPackageData[azindex]);
		}
	}

	vector<vector<DualDataHeader>>().swap(_BinPackageHeadData);
	vector<vector<vector<short>>>().swap(_BinPackageData);
	vector<vector<int>>().swap(_BinPackageElVLabel);
	return 0;
}



int Readbin::InitRadarBasicMessage()
{
	_Aznum = _FillBinPackageData.size();
	_beamNumList.resize(_BinPackageBinnum.size());

	for (int elindex = 0; elindex < _BinPackageBinnum.size(); elindex++)
	{
		_beamNumList[elindex] = _BinPackageBinnum[elindex].beamNum;
		_Elnum += _BinPackageBinnum[elindex].beamNum;
	}
	// 获取最大探测点数
	_MaxBinum = _BinPackageBinnum[0].dataLength;

	_Binnum1d.resize(_Elnum);
	_PrfFlag1d.resize(_Aznum);
	_azlist2f.resize(_Elnum);

	for (int el = 0; el < _Elnum; el++)
	{
		_azlist2f[el].resize(_Aznum);
	}
	return 0;
}


int Readbin::BinDataFormatConvert()
{

	InitRadarBasicMessage();

	_arrdbzh = vector<vector<vector<float>>>(_Elnum, vector<vector<float>>(_Aznum, vector<float>(_MaxBinum)));
	_arrdbzv = vector<vector<vector<float>>>(_Elnum, vector<vector<float>>(_Aznum, vector<float>(_MaxBinum)));
	_arrvelh = vector<vector<vector<float>>>(_Elnum, vector<vector<float>>(_Aznum, vector<float>(_MaxBinum)));
	_arrvelv = vector<vector<vector<float>>>(_Elnum, vector<vector<float>>(_Aznum, vector<float>(_MaxBinum)));
	_arrspwh = vector<vector<vector<float>>>(_Elnum, vector<vector<float>>(_Aznum, vector<float>(_MaxBinum)));
	_arrspwv = vector<vector<vector<float>>>(_Elnum, vector<vector<float>>(_Aznum, vector<float>(_MaxBinum)));
	_arrcc = vector<vector<vector<float>>>(_Elnum, vector<vector<float>>(_Aznum, vector<float>(_MaxBinum)));
	_arrzdr = vector<vector<vector<float>>>(_Elnum, vector<vector<float>>(_Aznum, vector<float>(_MaxBinum)));
	_arrphidp = vector<vector<vector<float>>>(_Elnum, vector<vector<float>>(_Aznum, vector<float>(_MaxBinum)));

	for (int azindex = 0; azindex < _Aznum; azindex++)
	{
		int elindex = 0;
		// 可代表波位号
		for (int Packindex = 0; Packindex < _BinPackageBinnum.size(); Packindex++)
		{
			auto begiter = _FillBinPackageData[azindex][Packindex].begin();


			for (int i = 0; i < _BinPackageBinnum[Packindex].beamNum; i++)
			{
				_Binnum1d[elindex] = _BinPackageBinnum[Packindex].dataLength - _BinPackageBinnum[Packindex].blind - _BinPackageBinnum[Packindex].narrowSum;
				_azlist2f[elindex][azindex] = _FillBinPackageHeadData[azindex][Packindex].azV / 100.0;
				_PrfFlag1d[azindex] = _FillBinPackageHeadData[azindex][Packindex].velLabel;


				auto enditer = begiter + _BinPackageBinnum[Packindex].dataLength;
				// 俯仰波束水平极化回波强度
				std::copy(begiter, enditer, _arrdbzh[elindex][azindex].begin());	begiter = enditer; enditer += _BinPackageBinnum[Packindex].dataLength;
				// 俯仰波束水平极化回波速度
				std::copy(begiter, enditer, _arrvelh[elindex][azindex].begin());	begiter = enditer; enditer += _BinPackageBinnum[Packindex].dataLength;
				// 俯仰波束水平极化回波带宽
				std::copy(begiter, enditer, _arrspwh[elindex][azindex].begin());	begiter = enditer; enditer += _BinPackageBinnum[Packindex].dataLength;
				// 俯仰波束垂直极化回波强度
				std::copy(begiter, enditer, _arrdbzv[elindex][azindex].begin());	begiter = enditer; enditer += _BinPackageBinnum[Packindex].dataLength;
				// 俯仰波束垂直极化回波速度
				std::copy(begiter, enditer, _arrvelv[elindex][azindex].begin());	begiter = enditer; enditer += _BinPackageBinnum[Packindex].dataLength;
				// 俯仰波束垂直极化回波带宽
				std::copy(begiter, enditer, _arrspwv[elindex][azindex].begin());	begiter = enditer; enditer += _BinPackageBinnum[Packindex].dataLength;
				// 俯仰波束相关系数
				std::copy(begiter, enditer, _arrcc[elindex][azindex].begin());		begiter = enditer; enditer += _BinPackageBinnum[Packindex].dataLength;
				// 俯仰波束差分反射率
				std::copy(begiter, enditer, _arrzdr[elindex][azindex].begin());		begiter = enditer; enditer += _BinPackageBinnum[Packindex].dataLength;
				// 俯仰波束差分传播相移
				std::copy(begiter, enditer, _arrphidp[elindex][azindex].begin());	begiter = enditer; /*enditer += _BinPackageBinnum[Packindex].dataLength;*/
				elindex++;
			}
		}
	}





	// 方位角偏移
	float tempazoffset = _azOffset;
	for (int elindex = 0; elindex < _Elnum; elindex++)
	{
		std::transform(_azlist2f[elindex].begin(), _azlist2f[elindex].end(), _azlist2f[elindex].begin(),
			[tempazoffset](float value) {
				value += tempazoffset;
				if (value >= 360) {
					value -= 360;
				}
				else if (value < 0) {
					value += 360;
				}
				return value;
			});
	}

	/*数据裁剪*/
#pragma omp parallel for 
	for (int elindex = 0; elindex < _Elnum; elindex++)
	{
		for (int azindex = 0; azindex < _Aznum; azindex++)
		{
			_arrdbzh[elindex][azindex].erase(_arrdbzh[elindex][azindex].begin() + _NarrowSum, _arrdbzh[elindex][azindex].begin() + _NarrowSum + _BinPackageBinnum[0].blind + _BinPackageBinnum[0].narrowSum);
			_arrdbzv[elindex][azindex].erase(_arrdbzv[elindex][azindex].begin() + _NarrowSum, _arrdbzv[elindex][azindex].begin() + _NarrowSum + _BinPackageBinnum[0].blind + _BinPackageBinnum[0].narrowSum);
			_arrvelh[elindex][azindex].erase(_arrvelh[elindex][azindex].begin() + _NarrowSum, _arrvelh[elindex][azindex].begin() + _NarrowSum + _BinPackageBinnum[0].blind + _BinPackageBinnum[0].narrowSum);
			_arrvelv[elindex][azindex].erase(_arrvelv[elindex][azindex].begin() + _NarrowSum, _arrvelv[elindex][azindex].begin() + _NarrowSum + _BinPackageBinnum[0].blind + _BinPackageBinnum[0].narrowSum);
			_arrspwh[elindex][azindex].erase(_arrspwh[elindex][azindex].begin() + _NarrowSum, _arrspwh[elindex][azindex].begin() + _NarrowSum + _BinPackageBinnum[0].blind + _BinPackageBinnum[0].narrowSum);
			_arrspwv[elindex][azindex].erase(_arrspwv[elindex][azindex].begin() + _NarrowSum, _arrspwv[elindex][azindex].begin() + _NarrowSum + _BinPackageBinnum[0].blind + _BinPackageBinnum[0].narrowSum);
			_arrcc[elindex][azindex].erase(_arrcc[elindex][azindex].begin() + _NarrowSum, _arrcc[elindex][azindex].begin() + _NarrowSum + _BinPackageBinnum[0].blind + _BinPackageBinnum[0].narrowSum);
			_arrzdr[elindex][azindex].erase(_arrzdr[elindex][azindex].begin() + _NarrowSum, _arrzdr[elindex][azindex].begin() + _NarrowSum + _BinPackageBinnum[0].blind + _BinPackageBinnum[0].narrowSum);
			_arrphidp[elindex][azindex].erase(_arrphidp[elindex][azindex].begin() + _NarrowSum, _arrphidp[elindex][azindex].begin() + _NarrowSum + _BinPackageBinnum[0].blind + _BinPackageBinnum[0].narrowSum);
		}
	}

	_MaxBinum -= (_BinPackageBinnum[0].blind + _BinPackageBinnum[0].narrowSum);

	/*数据偏移缩放 -- 只对cc、vel、velv、zdr进行数据的缩放*/
	float CcScale = 100;
	float VelScale = 100;
	float ZdrScale = 10;

#pragma omp parallel for 
	for (int elindex = 0; elindex < _Elnum; elindex++)
	{
		for (int azindex = 0; azindex < _Aznum; azindex++)
		{
			/*处理velh*/
			std::transform(_arrvelh[elindex][azindex].begin(), _arrvelh[elindex][azindex].end(), _arrvelh[elindex][azindex].begin(), [VelScale](float value) {return value / VelScale; });
			/*处理velv*/
			std::transform(_arrvelv[elindex][azindex].begin(), _arrvelv[elindex][azindex].end(), _arrvelv[elindex][azindex].begin(), [VelScale](float value) {return value / VelScale; });
			/*处理cc*/
			std::transform(_arrcc[elindex][azindex].begin(), _arrcc[elindex][azindex].end(), _arrcc[elindex][azindex].begin(), [CcScale](float value) {return value / CcScale; });
			/*处理zdr*/
			std::transform(_arrzdr[elindex][azindex].begin(), _arrzdr[elindex][azindex].end(), _arrzdr[elindex][azindex].begin(), [ZdrScale](float value) {return value / ZdrScale; });

		}
	}
	return 0;
}


