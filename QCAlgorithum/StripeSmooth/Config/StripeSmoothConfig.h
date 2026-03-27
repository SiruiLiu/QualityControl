#pragma once

#if 0
namespace interp_round_01
{
	const int DPRF_FLAG_SELF_flag = 1;
	const int win_range = 5;
	const int win_azi = 1;
	const float threthold = 0.7;

	
}

namespace interp_round_02
{
	const int DPRF_FLAG_SELF_flag = 2;
	const int win_range = 2;
	const int win_azi = 1;
	const float threthold = 0.5;
}


namespace ele_interp_percentile
{
	const int DPRF_FLAG_SELF_flag = 1;
	const int win_azi = 1;
	const int win_range = 0;
}



namespace ele_smooth_percentile
{
	const int win_azi = 1;
	const int win_range = 20;
	const float threthold = 0.05;
	const int percentile = 70;
}
#endif