#include "BeamCorrect.h"
#include "../../../GlobalVariable/RadarSingleton.h"

BeamCorrect::BeamCorrect(json& Qcjson)
{
	_isDbzCalibrate = Qcjson["CorrecteSwitch"]["isDbzCorrecte"];
	_isZdrCalibrate = Qcjson["CorrecteSwitch"]["isZdrCorrecte"];
	_isCcCorrecte = Qcjson["CorrecteSwitch"]["isCcCorrecte"];
}


BeamCorrect::~BeamCorrect()
{
}


int BeamCorrect::Impl_BeamCorrect_Func(vector<vector<vector<float>>>& indbz, vector<vector<vector<float>>>& inCc, vector<vector<vector<float>>>& inZdr)
{
	int elnum = indbz.size();
	int aznum = indbz[0].size();
	int binnum = indbz[0][0].size();
#pragma omp parallel for
	for (int el = 0; el < elnum; ++el)
	{
		for (int az = 0; az < aznum; ++az)
		{
			for (int bin = 0; bin < binnum; ++bin)
			{
				if (indbz[el][az][bin] != NanValue and _isDbzCalibrate == 1)
				{
					indbz[el][az][bin] += GlobalParam::DbzCalibrationList[el];
				}
				if (inZdr[el][az][bin] != NanValue and _isZdrCalibrate == 1)
				{
					inZdr[el][az][bin] += GlobalParam::ZdrCalibrationList[el];
				}
				if (inCc[el][az][bin] != NanValue and _isCcCorrecte == 1)
				{
					inCc[el][az][bin] += GlobalParam::CcCalibrationList[el];
				}
			}
		}
	}
	return 0;
}