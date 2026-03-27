#include "RadarCcQc.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../../../UtilModule/UtilFuncs/Src/UtilOperation.h"
RadarCcQc::RadarCcQc(json& Qcjson, int CcSwitch)
{
	if (Qcjson.contains("Subjectivity"))
	{
		_SubjectivityFlag = Qcjson["Subjectivity"].value("isSubjectivity", -1);
		if (_SubjectivityFlag == 1)
		{
			_CCException = Qcjson["Subjectivity"]["Exception"].get<vector<float>>();
			_CCStandard = Qcjson["Subjectivity"]["Standard"].get<vector<float>>();
			_zeorHeight = Qcjson["Subjectivity"]["zeor_layer_height"].get<vector<float>>();
		}
	}
	else
	{
		_SubjectivityFlag = 0;
	}

	if (1 == CcSwitch)
	{
		json Cc1jsonObj = Qcjson["isBipolarCcQc_01"];
		this->_CcSqrt = Cc1jsonObj["isCcSqrt"];
		this->_SnrCorrectCc = Cc1jsonObj["SnrCorrectCc"];

	}
	else if (2 == CcSwitch)
	{
		json Cc2jsonObj = Qcjson["isBipolarCcQc_02"];
		// 径向抖动抑制
		if (!Cc2jsonObj.empty())
		{
			_RemoveThr = Cc2jsonObj.value("RemoveThr", 0.9);
			_RemoveRatio = Cc2jsonObj.value("RemoveRatio", 0.7);
		}


	}


	_ellist = RadarData::get_elList();
}



std::vector<std::vector<std::vector<float>>> RadarCcQc::Impl_RadarCcQc_func(const std::vector<std::vector<std::vector<float>>>& inSnr, std::vector<std::vector<std::vector<float>>>& rawCc)
{
	// 径向抖动抑制
	vector<std::vector<std::vector<float>>> BinRestrainShakeCc = Impl_BinRestrainShake(rawCc);
	//return BinRestrainShakeCc;
	// 通过Snr质控Cc
	Impl_CcCalibrateBySnr(inSnr, BinRestrainShakeCc);

	if (this->_CcSqrt == 1)
	{
		Impl_CcSqtr(inSnr, BinRestrainShakeCc);
	}
	if (_SubjectivityFlag == 1)
	{
		cout << "CC _SubjectivityFlag" << endl;
		return Subjectivity(BinRestrainShakeCc);
	}
	else
	{
		return BinRestrainShakeCc;
	}
}

std::vector<std::vector<std::vector<float>>> RadarCcQc::Impl_RadarCcQc_func2(std::vector<std::vector<std::vector<float>>>& rawCc)
{

	vector<std::vector<std::vector<float>>> BinRestrainShakeCc = Impl_RatioRemove(rawCc);
	if (_SubjectivityFlag == 1)
	{
		return Subjectivity(BinRestrainShakeCc);
	}
	else
	{
		return BinRestrainShakeCc;
	}
}


std::vector<std::vector<std::vector<float>>> RadarCcQc::Impl_RatioRemove(const std::vector<std::vector<std::vector<float>>>& boxCc)
{
	/*只是用cc -- 不进行删除数值，平滑*/
	_elnum = boxCc.size();
	_aznum = boxCc[0].size();
	_binnum = boxCc[0][0].size();

	std::vector<std::vector<std::vector<float>>> out_cc(boxCc);
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (boxCc[el][az][bin] != NanValue && boxCc[el][az][bin] < _RemoveThr)
				{

					int mini = std::max(0, bin - 5);
					int maxi = std::min(_binnum - 1, bin + 5);
					if ((maxi - mini) > 4)
					{
						int count = 0;
						float tmp_sum_cc = 0.0;
						for (int i = mini; i < maxi; i++)
						{
							tmp_sum_cc += boxCc[el][az][i];
							if (boxCc[el][az][bin] != NanValue && boxCc[el][az][i] > 0.9)
							{
								count++;
							}
						}
						if (count != 0)
						{
							float ratio = static_cast<float>(count) / static_cast<float>(maxi - mini);
							if (ratio > _RemoveRatio)
							{
								out_cc[el][az][bin] = tmp_sum_cc / (maxi - mini);
							}
						}

					}
				}
			}
		}
	}
	std::vector<std::vector<std::vector<float>>> cc_after_shake(out_cc);
	return cc_after_shake;
}

std::vector<std::vector<std::vector<float>>> RadarCcQc::Impl_BinRestrainShake(const std::vector<std::vector<std::vector<float>>>& boxCc)
{
	/*只是用cc -- 不进行删除数值，平滑*/
	_elnum = boxCc.size();
	_aznum = boxCc[0].size();
	_binnum = boxCc[0][0].size();

	std::vector<std::vector<std::vector<float>>> out_cc(boxCc);
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (boxCc[el][az][bin] != NanValue)
				{
					int mini = std::max(0, bin - 3);
					int maxi = std::min(_binnum - 1, bin + 3);
					if (boxCc[el][az][mini] != NanValue && boxCc[el][az][maxi] != NanValue)
					{
						float diff1 = boxCc[el][az][bin] - boxCc[el][az][mini];
						float diff2 = boxCc[el][az][bin] - boxCc[el][az][maxi];
						if (fabs(diff1) > 0.05 and fabs(diff2) > 0.05 and diff1 * diff2 > 0)
						{
							out_cc[el][az][bin] = (boxCc[el][az][mini] + boxCc[el][az][maxi]) / 2.0;
						}
					}
				}
			}
		}
	}
	std::vector<std::vector<std::vector<float>>> cc_after_shake(out_cc);

	//CalculateSum1(out_cc);
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (out_cc[el][az][bin] != NanValue)
				{
					int mini = bin - 3 < 0 ? 0 : bin - 3;
					int maxi = bin + 3 > _binnum - 1 ? _binnum - 1 : bin + 3;

					if (out_cc[el][az][mini] == NanValue and out_cc[el][az][maxi] != NanValue)
					{
						float diff1 = out_cc[el][az][bin] - out_cc[el][az][maxi];
						if (fabs(diff1) > 0.05)
							cc_after_shake[el][az][bin] = out_cc[el][az][maxi];
					}
					else if (out_cc[el][az][mini] != NanValue and out_cc[el][az][maxi] == NanValue)
					{
						float diff1 = out_cc[el][az][bin] - out_cc[el][az][mini];
						if (fabs(diff1) > 0.05)
							cc_after_shake[el][az][bin] = out_cc[el][az][mini];
					}
				}
			}
		}
	}
	return cc_after_shake;
}


void RadarCcQc::Impl_CcCalibrateBySnr(const std::vector<std::vector<std::vector<float>>>& inSnr,
	std::vector<std::vector<std::vector<float>>>& inCc)
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
		for (int az = 0; az < _aznum; ++az)
			for (int bin = 0; bin < _binnum; ++bin)
				if (inCc[el][az][bin] < _SnrCorrectCc and inSnr[el][az][bin] < 10) // TODO:0.9 
				{
					float snrM = 0.1 * inSnr[el][az][bin];
					float snrc = pow(10.0, snrM);
					inCc[el][az][bin] = inCc[el][az][bin] * (1.0 + 1.0 / snrc);
				}
}

void RadarCcQc::Impl_CcSqtr(const std::vector<std::vector<std::vector<float>>>& inSnr, std::vector<std::vector<std::vector<float>>>& rawCc)
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
		for (int az = 0; az < _aznum; ++az)
			for (int bin = 0; bin < _binnum; ++bin)
				if (rawCc[el][az][bin] != NanValue)
				{
					rawCc[el][az][bin] = sqrtf(rawCc[el][az][bin]);
				}
}

std::vector<std::vector<std::vector<float>>> RadarCcQc::Subjectivity(std::vector<std::vector<std::vector<float>>>& Cc)
{
	vector<std::vector<std::vector<float>>> CcTemp = Cc;
	for (int el = 0; el < _elnum; ++el)
	{
		float radians = _ellist[el] * PI / 180.0f;
		for (int bin = 0; bin < _binnum; bin++)
		{
			int height = bin * sinf(radians) * GlobalParam::LogResolution;
			if (height < _zeorHeight[0] or height > _zeorHeight[1])
			{
				for (int az = 0; az < _aznum; ++az)
				{
					if (Cc[el][az][bin] >= _CCException[0] and Cc[el][az][bin] <= _CCException[1])
					{
						CcTemp[el][az][bin] = ConstrainCount(Cc[el][az][bin], _CCException[0], _CCException[1], _CCStandard[0], _CCStandard[1]);
					}
				}
			}
			/*	else if (height > _zeorHeight[0] and height < _zeorHeight[1])
				{
					for (int az = 0; az < _aznum; ++az)
					{
						CcTemp[el][az][bin] = 0;
					}
				}*/

		}
	}

	return CcTemp;
}

float RadarCcQc::ConstrainCount(float DataValue, float DataMin, float DataMax, float StandardMin, float StandardMax)
{
	return 	StandardMin + (StandardMax - StandardMin) / (DataMax - DataMin) * (DataValue - DataMin);
}