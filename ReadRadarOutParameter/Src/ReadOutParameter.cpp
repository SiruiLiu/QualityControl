#include "ReadOutParameter.h"

/// <summary>
/// 有参构造函数 -- 读取外部文件
/// </summary>
/// <param name="HardWareJsonPath">雷达硬件基本参数</param>
/// <param name="QcJsonPath">质控基本参数</param>
ReadOutParam::ReadOutParam(string HardWareJsonPath, string QcJsonPath)
{

	//std::locale::global(std::locale("en_US.UTF-8"));
	_BasicQcPath = QcJsonPath;
	_HardWarePath = HardWareJsonPath;
	/*参数检测 -- 文件是否存在 -- 即可*/
	FileOperation fileOperate;
	if (fileOperate.JudgeFileExiste(_BasicQcPath.c_str()) == -1)
	{
		cout << "The " + _BasicQcPath + "	does not exist!" << endl;
		//LOGERROR("The " + _BasicQcPath + "	does not exist!");
		exit(-1);
	}

	if (fileOperate.JudgeFileExiste(_HardWarePath.c_str()) == -1)
	{
		cout << "The " + _HardWarePath + "	does not exist!" << endl;
		//LOGERROR("The " + _RadarMessagePath + "	does not exist!");
		exit(-1);
	}

}

/// <summary>
/// 获取雷达基本质控信息接口
/// </summary>
/// <returns>返回QcJson对象</returns>
json ReadOutParam::Impl_ReadOutParam_QcJsonObj()
{
	_ReadBasicQcJson();
	return _BasicQcJson;
}

/// <summary>
/// 获取雷达硬件基本信息接口
/// </summary>
/// <returns>返回HardWareJson中的Write对象</returns>
json ReadOutParam::Impl_ReadOutParam_HardWareJsonObj()
{
	_ReadHardWareJson();
	_SetGlobalParam();
	return _HardWareJson;
}

/// <summary>
/// 内部函数：将Qc文件转为QcJson对象
/// </summary>
/// <returns>返回QcJson对象</returns>
int ReadOutParam::_ReadBasicQcJson()
{
	ifstream jfile(_BasicQcPath);
	if (!jfile.is_open())
	{
		cout << "The " + _BasicQcPath + "	json file open error...!" << endl;
		//LOGERROR("The " + _BasicQcPath + "	json file open error...!");
		exit(-1);
	}
	else
	{
		jfile >> _BasicQcJson;
		jfile.close();
	}
	return 0;
}

/// <summary>
/// 将HardWare文件转为HardWareJson对象
/// </summary>
/// <returns>返回HardWareJson对象</returns>
int ReadOutParam::_ReadHardWareJson()
{
	ifstream jfile(_HardWarePath);
	if (!jfile.is_open())
	{
		cout << "The " + _HardWarePath + "	json file open error...!" << endl;
		//LOGERROR("The " + _HardWarePath + " json file open error...!");
		exit(-1);
	}
	else
	{
		jfile >> this->_HardWareJson;
		jfile.close();
	}
	return 0;
}

/// <summary>
/// 初始化全局变量
/// </summary>
/// <returns></returns>
int ReadOutParam::_SetGlobalParam()
{
	try
	{
		GlobalParam::beamPosNum = this->_HardWareJson["Read"]["beamPosNum"];
		json beamNumObj = this->_HardWareJson["BeamParam"]["beamNum"];
		for (int i = 0; i < beamNumObj.size(); i++)
		{
			GlobalParam::beamNumList.emplace_back(beamNumObj[i]);
		}
		json indexObj = this->_HardWareJson["BeamParam"]["in_out_index"];
		for (int i = 0; i < indexObj.size(); i++)
		{
			GlobalParam::inOutIndexList.emplace_back(indexObj[i]);
		}
		GlobalParam::Polarization = this->_HardWareJson["Read"]["Polarization"];
		GlobalParam::azOffset = this->_HardWareJson["Read"]["azOffset"];
		GlobalParam::azOffsetRaw = this->_HardWareJson["Read"]["azOffsetRaw"];
		//GlobalParam::firstElv = this->_HardWareJson["Read"]["firstElv"];
		//GlobalParam::AngularResolution = this->_HardWareJson["Read"]["AngularResolution"];
		json elvObj = this->_HardWareJson["BeamParam"]["firstElv"];
		for (int i = 0; i < elvObj.size(); i++)
		{
			GlobalParam::firstElvList.emplace_back(elvObj[i]);
		}
		json angularResolutionObj = this->_HardWareJson["BeamParam"]["AngularResolution"];
		for (int i = 0; i < angularResolutionObj.size(); i++)
		{
			GlobalParam::AngularResolutionList.emplace_back(angularResolutionObj[i]);
		}

		GlobalParam::LogResolution = this->_HardWareJson["Read"]["LogResolution"];
		GlobalParam::DopplerResolution = this->_HardWareJson["Read"]["DopplerResolution"];
		GlobalParam::TimeResolution = this->_HardWareJson["Read"]["TimeResolution"];

		// 数据处理
		if (!GlobalParam::beamNumList.empty())
		{
			auto maxElement = std::max_element(GlobalParam::beamNumList.begin(), GlobalParam::beamNumList.end());
			if (maxElement != GlobalParam::beamNumList.end())
			{
				GlobalParam::beamNum = *maxElement;
			}
		}
		if (!GlobalParam::inOutIndexList.empty())
		{
			GlobalParam::in_out_index = GlobalParam::inOutIndexList[0];
		}
	}
	catch (json::exception& e)
	{
		cout << e.what() << endl;;
	}
	return 0;
}
