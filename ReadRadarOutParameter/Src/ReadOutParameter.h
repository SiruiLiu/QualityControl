#pragma once
#include "../../Tools/UtilInclude.h"
#include "../../Tools/json.hpp"
#include "../../Tools/UtilSpdlog.h"
#include "../../UtilModule/UtilFuncs/Src/UtilOperation.h"
#include "../../GlobalVariable/RadarSingleton.h"

using json = nlohmann::json;

/**
 *	@CreateTime：2023-12-21 22:0
 *	@Author：ybhy
 *	@describe：读取外部参数类，外部参数分为：质控基本参数、雷达硬件基本参数
 */
class ReadOutParam
{
public:

	//有参构造函数 -- 读取外部文件
	ReadOutParam(string HardWareJsonPath, string QcJsonPath);

public:
	// 获取雷达基本质控信息接口
	json Impl_ReadOutParam_QcJsonObj();

	// 获取雷达硬件基本信息接口
	json Impl_ReadOutParam_HardWareJsonObj();

	// 获取文件读写路径配置信息
	json Impl_ReadOutParam_HardWareJsonFileObj();

private:
	string _BasicQcPath = "";		//质控基本参数文件
	string _HardWarePath = "";		//雷达硬件基本文件

	json _BasicQcJson;				//雷达基本质控Json对象
	json _HardWareJson;				//雷达硬件基本信息


	//读取雷达基本质控Json文件
	int _ReadBasicQcJson();

	//读取雷达硬件基本信息json文件
	int _ReadHardWareJson();

	// 全局变量赋值
	int _SetGlobalParam();
	
};