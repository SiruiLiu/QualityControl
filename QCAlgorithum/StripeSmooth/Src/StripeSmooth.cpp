#include "StripeSmooth.h"

StripeSmooth::StripeSmooth(const json& StripeSmoothPara, int elnum, int aznum, int binnum, const vector<int> PRTFlag)
{

	this->_StripeSpw_interp_round_01.DPRF_FLAG_SELF_flag = StripeSmoothPara["StripeSpw_interp_round_01"]["DPRF_FLAG_SELF_flag"];
	this->_StripeSpw_interp_round_01.win_range = StripeSmoothPara["StripeSpw_interp_round_01"]["win_range"];
	this->_StripeSpw_interp_round_01.win_azi = StripeSmoothPara["StripeSpw_interp_round_01"]["win_azi"];
	this->_StripeSpw_interp_round_01.threthold = StripeSmoothPara["StripeSpw_interp_round_01"]["threthold"];

	this->_StripeSpw_interp_round_02.DPRF_FLAG_SELF_flag = StripeSmoothPara["StripeSpw_interp_round_02"]["DPRF_FLAG_SELF_flag"];
	this->_StripeSpw_interp_round_02.win_range = StripeSmoothPara["StripeSpw_interp_round_02"]["win_range"];
	this->_StripeSpw_interp_round_02.win_azi = StripeSmoothPara["StripeSpw_interp_round_02"]["win_azi"];
	this->_StripeSpw_interp_round_02.threthold = StripeSmoothPara["StripeSpw_interp_round_02"]["threthold"];

	this->_StripeCc_interp.DPRF_FLAG_SELF_flag = StripeSmoothPara["StripeCc_interp"]["DPRF_FLAG_SELF_flag"];
	this->_StripeCc_interp.win_azi = StripeSmoothPara["StripeCc_interp"]["win_azi"];
	this->_StripeCc_interp.win_range = StripeSmoothPara["StripeCc_interp"]["win_range"];

	this->_StripeCc_smooth.win_azi = StripeSmoothPara["StripeCc_smooth"]["win_azi"];
	this->_StripeCc_smooth.win_range = StripeSmoothPara["StripeCc_smooth"]["win_range"];
	this->_StripeCc_smooth.threthold = StripeSmoothPara["StripeCc_smooth"]["threthold"];
	this->_StripeCc_smooth.percentile = StripeSmoothPara["StripeCc_smooth"]["percentile"];



	_elnum = elnum; _aznum = aznum; _binnum = binnum;
	_PRTFlag = PRTFlag;
}

vector<vector<vector<float>>> StripeSmooth::ImplStripeSmoothWidFunc(const vector<vector<vector<float>>>& arrWid)
{
	vector<vector<vector<float>>> arrWid01 = interp_round(arrWid, _StripeSpw_interp_round_01.DPRF_FLAG_SELF_flag, _StripeSpw_interp_round_01.win_range, _StripeSpw_interp_round_01.win_azi, _StripeSpw_interp_round_01.threthold);
	vector<vector<vector<float>>> arrWid02 = interp_round(arrWid01, _StripeSpw_interp_round_02.DPRF_FLAG_SELF_flag, _StripeSpw_interp_round_02.win_range, _StripeSpw_interp_round_02.win_azi, _StripeSpw_interp_round_02.threthold);
	return arrWid02;
}

vector<vector<vector<float>>> StripeSmooth::ImplStripeSmoothCcFunc(const vector<vector<vector<float>>>& arrCc)
{
	vector<vector<vector<float>>> Ccinterp = ele_interp_percentile(arrCc);
	vector<vector<vector<float>>> Ccsmooth = ele_smooth_percentile(Ccinterp);
	return Ccsmooth;
}

vector<vector<vector<float>>> StripeSmooth::interp_round(const vector<vector<vector<float>>>& arrWid, int DPRF_FLAG_SELF_flag, int win_range, int win_azi, float threthold)
{
	vector<vector<vector<float>>> finalWid = arrWid;
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			int minaz = az - win_azi < 0 ? 0 : az - win_azi;
			int maxaz = az + win_azi >= _aznum ? _aznum - 1 : az + win_azi;
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (_PRTFlag[az] != DPRF_FLAG_SELF_flag and arrWid[el][az][bin] != NanValue)
				{
					/*确定边界范围*/
					int mini = bin - win_range < 0 ? 0 : bin - win_range;
					int maxi = bin + win_range > _binnum - 1 ? _binnum - 1 : bin + win_range;
					vector<float> MedianVel;
					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							if (arrWid[el][az_index][bin_index] != NanValue and _PRTFlag[az_index] == DPRF_FLAG_SELF_flag)
							{
								MedianVel.emplace_back(arrWid[el][az_index][bin_index]);
							}
						}
					}
					if (MedianVel.size() > 0)
					{
						float ref_median = std::accumulate(MedianVel.begin(), MedianVel.end(), 0.0) / MedianVel.size();;
						if (fabs(ref_median - arrWid[el][az][bin]) >= threthold)
							finalWid[el][az][bin] = ref_median;
					}
				}

			}
		}
	}
	return finalWid;
}

vector<vector<vector<float>>> StripeSmooth::ele_interp_percentile(const vector<vector<vector<float>>>& arrCc)
{
	int DPRF_FLAG_SELF_flag = _StripeCc_interp.DPRF_FLAG_SELF_flag;
	int win_azi = _StripeCc_interp.win_azi;
	int win_range = _StripeCc_interp.win_range;
	vector<vector<vector<float>>> finalCc = arrCc;
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			int minaz = az - win_azi < 0 ? 0 : az - win_azi;
			int maxaz = az + win_azi >= _aznum ? _aznum - 1 : az + win_azi;
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (_PRTFlag[az] != DPRF_FLAG_SELF_flag and arrCc[el][az][bin] != NanValue)
				{
					/*确定边界范围*/
					int mini = bin - win_range < 0 ? 0 : bin - win_range;
					int maxi = bin + win_range > _binnum - 1 ? _binnum - 1 : bin + win_range;
					vector<float> MedianCc;
					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							if (arrCc[el][az_index][bin_index] != NanValue and _PRTFlag[az_index] == DPRF_FLAG_SELF_flag)
							{
								MedianCc.emplace_back(arrCc[el][az_index][bin_index]);
							}
						}
					}
					if (MedianCc.size() > 0)
					{
						finalCc[el][az][bin] = std::accumulate(MedianCc.begin(), MedianCc.end(), 0.0) / MedianCc.size();
					}
				}
			}
		}
	}
	return finalCc;
}

vector<vector<vector<float>>> StripeSmooth::ele_smooth_percentile(const vector<vector<vector<float>>>& arrCc)
{
	int win_azi = _StripeCc_smooth.win_azi;
	int win_range = _StripeCc_smooth.win_range;
	float threthold = _StripeCc_smooth.threthold;
	int percentile = _StripeCc_smooth.percentile;
	vector<vector<vector<float>>> finalCc = arrCc;
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			int minaz = az - win_azi < 0 ? 0 : az - win_azi;
			int maxaz = az + win_azi >= _aznum ? _aznum - 1 : az + win_azi;
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (arrCc[el][az][bin] != NanValue)
				{
					/*确定边界范围*/
					int mini = bin - win_range < 0 ? 0 : bin - win_range;
					int maxi = bin + win_range > _binnum - 1 ? _binnum - 1 : bin + win_range;
					vector<float> MedianCc;
					for (int az_index = minaz; az_index <= maxaz; az_index++)
					{
						for (int bin_index = mini; bin_index <= maxi; bin_index++)
						{
							if (arrCc[el][az_index][bin_index] != NanValue and bin_index != bin and az_index != az)
							{
								MedianCc.emplace_back(arrCc[el][az_index][bin_index]);
							}
						}
					}
					if (MedianCc.size() > 0)
					{
						sort(MedianCc.begin(), MedianCc.end());

						int upindex = std::ceil((MedianCc.size() - 1) * percentile / 100.0f);
						int downindex = std::floor((MedianCc.size() - 1) * percentile / 100.0f);


						float ref_median = (MedianCc[upindex] + MedianCc[downindex]) / 2.0;;
						if (ref_median - arrCc[el][az][bin] >= threthold)
							finalCc[el][az][bin] = ref_median;
					}
				}
			}
		}
	}
	return finalCc;
}


