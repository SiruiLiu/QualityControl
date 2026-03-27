#include "JsonValidation.h"

void JsonValidation::SwitchCheck(const json& parameters)
{
	if (parameters.contains("QCSwitch") && parameters["QCSwitch"].is_object())
	{
		std::vector<std::string> warning_list;
		bool checkflag = false;

		/*底噪开关检查*/
		if (parameters["QCSwitch"].contains("isNoiseRemove"))
		{
			int button = parameters["QCSwitch"]["isNoiseRemove"];
			if (button == 0)
				warning_list.push_back("底噪滤除");
			if (!(button == 1 or button == 2 or button == 3 or button == 4 or button == 0))
			{
				std::cout << "QCJson: Invalid Noise Button, need to be 1 or 2 or 3" << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing NoiseRemove Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}

		if (parameters["QCSwitch"].contains("isProcessDiscretePt"))
		{
			int button = parameters["QCSwitch"]["isProcessDiscretePt"];
			if (button == 0)
				warning_list.push_back("离散点滤除");
			if (!(button == 1 or button == 0))
			{
				std::cout << "QCJson: Invalid DiscretePoint Button, need to be 1 or 0" << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing DiscretePt Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}

		if (parameters["QCSwitch"].contains("isGrobRemove"))
		{
			int button = parameters["QCSwitch"]["isGrobRemove"];
			if (button == 0)
				warning_list.push_back("地物滤除");
			if (!(button == 1 or button == 0 or button == 4))
			{
				std::cout << "QCJson: Invalid GrobRemove Button, Need to be 1 or 4 or 0" << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing GrobRemove Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}

		if (parameters["QCSwitch"].contains("isPhidpHvVel"))
		{
			int button = parameters["QCSwitch"]["isPhidpHvVel"];
			if (button == 0)
				warning_list.push_back("Phidp修正速度");
			if (!(button == 1 or button == 0))
			{
				std::cout << "QCJson: Invalid PhidpHvVel Button, Need to be 1 or 0" << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing PhidpHvVel Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}

		if (parameters["QCSwitch"].contains("isVelDealiasing"))
		{
			int button = parameters["QCSwitch"]["isVelDealiasing"];
			if (button == 0)
				warning_list.push_back("速度退模糊");
			if (!(button == 1 or button == 0 or button == 2 or button == 4))
			{
				std::cout << "QCJson: Invalid VelDealiasing Button, Need to be 1 or 2 or 0 " << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing VelDealiasing Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}


		if (parameters["QCSwitch"].contains("isCalibrate"))
		{
			int button = parameters["QCSwitch"]["isCalibrate"];
			if (button == 0)
				warning_list.push_back("强度定标");
			if (!(button == 1 or button == 0))
			{
				std::cout << "QCJson: Invalid Calibrate Button, Need to be 1 or 0" << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing Calibrate Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}

		if (parameters["QCSwitch"].contains("isAttCorrection"))
		{
			int button = parameters["QCSwitch"]["isAttCorrection"];
			if (button == 0)
				warning_list.push_back("衰减订正");
			if (!(button == 1 or button == 0 or button == 2))
			{
				std::cout << "QCJson: Invalid AttCorrection Button, Need to be 0 or 1 or 2" << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing AttCorrection Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}

		if (parameters["QCSwitch"].contains("isLightningArrester"))
		{
			int button = parameters["QCSwitch"]["isLightningArrester"];
			if (button == 0)
				warning_list.push_back("避雷针");
			if (!(button == 1 or button == 0))
			{
				std::cout << "QCJson: Invalid LightningArrester Button, Need to be 0 or 1" << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing LightningArrester Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}


		if (parameters["QCSwitch"].contains("isBipolarZdrQc"))
		{
			int button = parameters["QCSwitch"]["isBipolarZdrQc"];
			if (button == 0)
				warning_list.push_back("ZDR质控");
			if (!(button == 1 or button == 0 or button == 2 or button == 3))
			{
				std::cout << "QCJson: Invalid BipolarZdrQc Button, Need to be 0 or 1" << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing BipolarZdrQc Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}

		if (parameters["QCSwitch"].contains("isRadarSmooth"))
		{
			int button = parameters["QCSwitch"]["isRadarSmooth"];
			if (button == 0)
				warning_list.push_back("平滑算法");
			if (!(button == 1 or button == 0))
			{
				std::cout << "QCJson: Invalid RadarSmooth Button, Need to be 0 or 1" << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing RadarSmooth Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}

		if (parameters["QCSwitch"].contains("isRemovingBurr"))
		{
			int button = parameters["QCSwitch"]["isRemovingBurr"];
			if (button == 0)
				warning_list.push_back("毛刺滤除");
			if (!(button == 1 or button == 0))
			{
				std::cout << "QCJson: Invalid RemovingBurr Button, Need to be 0 or 1" << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing RemovingBurr Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}

		if (parameters["QCSwitch"].contains("isBadThreeWave"))
		{
			int button = parameters["QCSwitch"]["isBadThreeWave"];
			if (button == 0)
				warning_list.push_back("副瓣抑制");
			if (!(button == 1 or button == 0))
			{
				std::cout << "QCJson: Invalid BadThreeWave Button, Need to be 0 or 1" << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing BadThreeWave Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}

		if (parameters["QCSwitch"].contains("isFillHole"))
		{
			int button = parameters["QCSwitch"]["isFillHole"];
			if (button == 0)
				warning_list.push_back("空洞填充");
			if (!(button == 1 or button == 0 or button ==2))
			{
				std::cout << "QCJson: Invalid FillHole Button, Need to be 0 or 1" << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing FillHole Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}

		if (parameters["QCSwitch"].contains("isSuperResolution"))
		{
			int button = parameters["QCSwitch"]["isSuperResolution"];
			if (button == 0)
				warning_list.push_back("超分辨");
			if (!(button == 1 or button == 0))
			{
				std::cout << "QCJson: Invalid SuperResolution Button, Need to be 0 or 1" << std::endl;
				checkflag = true;
			}
		}
		else
		{
			std::cout << "QCJson: Missing SuperResolution Key in the QCSwitch structure" << std::endl;
			exit(-1);
		}

		if (checkflag == true)
		{
			exit(-1);
		}
		
		if (!warning_list.empty())
		{
			std::cout << std::endl;
			std::cout << "注意：以下质控开关处于关闭状态" << std::endl;
			for (const auto& i : warning_list)
			{
				std::cout << i << std::endl;
			}
			std::cout << std::endl;
		}
	}
	else
	{
		std::cout << "QCJson: Invalid or missing key in the QCSwitch structure" << std::endl;
		exit(-1);
	}

}

void JsonValidation::CheckArraySize(const json& arr, size_t expectedSize, const std::string& arrName)
{
	if (!arr.is_array() || arr.size() != expectedSize) 
	{
		std::cerr << "HardWareJson: " << arrName << " is not equal to size of beamPosNum = " << expectedSize << std::endl;
		exit(-1);
	}

	for (const auto& element : arr) 
	{
		if (!element.is_number()) {
			std::cerr << "HardWareJson: " << arrName << " elements should be numbers" << std::endl;
			exit(-1);
		}
	}
}

void JsonValidation::HardWareConfigCheck(const json& parameters)
{

	if (parameters.contains("Read") && parameters["Read"].is_object())
	{
		int beanNum = 0;
		if (!parameters["Read"].contains("beamPosNum"))
		{
			std::cerr << "HardWareJson: Invalid or missing key in the BeamParam structure" << std::endl;
			exit(-1);
		}
		else
		{
			if (parameters["Read"]["beamPosNum"].is_number())
			{
				beanNum = parameters["Read"]["beamPosNum"];
			}
			else
			{
				std::cerr << "HardWareJson: BeamPosNum should be number" << std::endl;
				exit(-1);
			}
			
		}
			
		if (!parameters.contains("BeamParam") || !parameters["BeamParam"].is_object())
		{
			std::cerr << "HardWareJson: Invalid or missing key in the Json structure: BeamParam" << std::endl;
			exit(-1);
		}

		// Traverse arrays inside "BeamParam"
		for (auto it = parameters["BeamParam"].begin(); it != parameters["BeamParam"].end(); ++it) 
		{
			// Skip "title" and "Comments"
			if (it.key() == "title" or it.key() == "Comments") 
			{
				continue;
			}

			// Check conditions for other arrays
			CheckArraySize(it.value(), beanNum, it.key());
		}

		if (!parameters["Write"].contains("BEAMCONFIGURATION") || !parameters["Write"]["BEAMCONFIGURATION"].is_object())
		{
			std::cerr << "HardWareJson: Invalid or missing key in the Json structure: BEAMCONFIGURATION" << std::endl;
			exit(-1);
		}

		// Check conditions for other arrays
		CheckArraySize(parameters["Write"]["BEAMCONFIGURATION"]["TxBeamDirect"], beanNum, "TxBeamDirect");
		CheckArraySize(parameters["Write"]["BEAMCONFIGURATION"]["TxBeamWidthV"], beanNum, "TxBeamWidthV");
		CheckArraySize(parameters["Write"]["BEAMCONFIGURATION"]["TxBeamGain"], beanNum, "TxBeamGain");
		
	}
	else
	{
		std::cout << "HardWareJson: Invalid or missing key in the Read structure" << std::endl;
		exit(-1);
	}
}