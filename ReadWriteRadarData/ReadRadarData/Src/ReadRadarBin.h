#pragma once

#include "../Config/ReadFormatConfig.h"
#include "../../WriteRadarData/Config/WriteFormatConfig.h"
#include "../../ReadWriteCommonModule/Config/CommonStruct.h"
#include "../../ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../ReadWriteCommonModule/Src/RadarData.h"
#include "../../../Tools/UtilInclude.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"

#include "../../../GlobalVariable/RadarSingleton.h"
#include "../../../Tools/RunTimeRecord.h"

struct BinPackageBinnum
{
	// 当前波束个数N
	short beamNum = 0;
	// 盲区点数
	short blind = 0;
	// 窄脉冲点数
	short narrowSum = 0;
	// 探测总点数
	short dataLength = 0;
};


class Readbin
{
public:
	Readbin(const string filepath, int RadarDataNum, float azOffset, int beamPosNum, int in_out_index);
	~Readbin() = default;

public:

	int _Elnum = 0;
	int _Aznum = 0;
	int _MaxBinum = 0;
	vector<int >_Binnum1d;
	vector<vector<float>> _azlist2f;
	vector<int> _PrfFlag1d;
	vector<int > _beamNumList;	// 每一个波位对应的波束个数

	vector<vector<vector<float>>> _arrdbzh;
	vector<vector<vector<float>>> _arrdbzv;
	vector<vector<vector<float>>> _arrvelh;
	vector<vector<vector<float>>> _arrvelv;
	vector<vector<vector<float>>> _arrspwh;
	vector<vector<vector<float>>> _arrspwv;
	vector<vector<vector<float>>> _arrcc;
	vector<vector<vector<float>>> _arrzdr;
	vector<vector<vector<float>>> _arrphidp;


	int ImplReadBinAnalysis();


private:

	// 存储bin文件的每一包数据：方位 - 波位 vec 1d 
	vector<vector<DualDataHeader>> _BinPackageHeadData;
	// 存储雷达数据 方位 - 波位 -  物理量 * 波束 * 径向数据 vec 3d 
	vector<vector<vector<short>>> _BinPackageData;
	// 存储对应波位的编号 + 1 vec 2d 
	vector<vector<int>> _BinPackageElVLabel;
	// 存储每一个波位对应的距离库数
	vector<BinPackageBinnum> _BinPackageBinnum;
	// 存储【填充后】bin文件的每一包数据：方位 - 波位 vec 1d 
	vector<vector<DualDataHeader>> _FillBinPackageHeadData;
	// 存储【填充后】雷达数据 方位 - 波位 -  物理量 * 波束 * 径向数据 vec 3d 
	vector<vector<vector<short>>> _FillBinPackageData;


	// bin文件路径
	string _filepath = "";

	// 模拟波位个数
	int _BeamPosNum = 8;

	// 数据内部一共多少个物理量
	int _DualRadarDataNum = 9;

	// 方位角差值阈值
	short _AzDiffVpt = 300;

	// 窄脉冲取点数
	int _NarrowSum = 0;

	// 方位角偏移
	float _azOffset = 0;

private:

	/// <summary>
	/// 读取bin文件数据，并按照规则进行分段
	/// </summary>
	/// <returns></returns>
	int ReadBinPackageData();

	/// <summary>
	/// 基于分段的数据对确实的波位进行填充
	/// </summary>
	/// <returns></returns>
	int FillBinPackageData();

	/// <summary>
	/// 初始化雷达基础信息
	/// </summary>
	int InitRadarBasicMessage();

	/// <summary>
	/// bin文件数据维度转换
	/// </summary>
	/// <returns></returns>
	int BinDataFormatConvert();
};