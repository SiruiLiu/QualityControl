#include "IntensityCalibrate.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../../../Tools/UtilSpdlog.h"



Calibrate::Calibrate(json QcJson)
{
	_factor = QcJson["isCalibrate"]["isCalibrate_01"]["factor"];
}

void Calibrate::Impl_DbzCalibrate(std::vector<std::vector<std::vector<float>>>& inDbz, std::vector<std::vector<std::vector<float>>>& inDbt)
{
	LOGINFO("[Inside] --  Radar factor is {:0.3f}", _factor);
	int elnum = inDbz.size();
	int aznum = inDbz[0].size();
#pragma omp parallel for
	for (int i = 0; i < elnum; i++)
	{
		for (int j = 0; j < aznum; j++)
		{
			for (int k = 0; k < inDbz[i][j].size(); k++)
			{
				if (inDbz[i][j][k] != NanValue)
				{
					int Tempindex = k < GlobalParam::inOutIndexList[i] ? 0 : 1;
					// size :2 * elnum
					inDbz[i][j][k] = inDbz[i][j][k] - GlobalParam::NoiseList[Tempindex][i] + GlobalParam::FactorList[Tempindex][i] + 20.0 * log10(double((k + 1) * 30.0)) + _factor;
					if (inDbz[i][j][k] < -20 || inDbz[i][j][k] > 100)
					{
						inDbz[i][j][k] = -20;
					}
				}
				if (inDbt[i][j][k] != NanValue)
				{
					int Tempindex = k < GlobalParam::inOutIndexList[i] ? 0 : 1;
					// size :2 * elnum
					inDbt[i][j][k] = inDbt[i][j][k] - GlobalParam::NoiseList[Tempindex][i] + GlobalParam::FactorList[Tempindex][i] + 20.0 * log10(double((k + 1) * 30.0)) + _factor;
					if (inDbt[i][j][k] < -20 || inDbt[i][j][k] > 100)
					{
						inDbt[i][j][k] = -20;
					}
				}
			}
		}
	}
}

