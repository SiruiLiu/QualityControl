#pragma once

const float _binResolution = 0.03;    //距离库分辨率（单位：km）
const float _tolerance = 0.0001;
const int radar_height = 0;
const int valid_azumith_size = 3;


namespace DbzMean
{
	const int az_window = 0;
	const int bin_window = 5;
}

namespace BoxUpperLimit
{
	const int bin_window = 1;
}


namespace ErrorRemove
{
	const int az_window = 1;
	const int bin_window = 3;
	const int abnormal_judgement_range = 200;

	const int phidp_std_limit_1 = 15;
	const int phidp_std_limit_2 = 5;
	const int dbz_mean_limit = 40;
}

namespace kdpCalculationPre
{
	const int bin_window = 10;
	const int ValueNum = 100;
	const int KdpStdWins = 10;
	const float kdp_std_limit = 10;
}

namespace CalKdpStd1d
{
	const int bin_window = 10;
	const float kdp_std_limit = 10;
}

namespace CalDpStdStd2d
{
	const int az_window = 1;
	const int bin_window = 10;
}



namespace CalDpStdStd1d
{
	const int bin_window = 7;
	const float thres2d = 25;
}


namespace RmvRrroDp
{
	const int bin_window = 20;
	const float diff_thres = 5;
	const float std_thres = 20;
}


namespace UnFoldData
{
	const int window_size = 33;
	const int std_upper_limit = 20;
	const int slope_upper_limit = 20;
	const int slope_lower_limit = -20;
	const int phidp_fold_range = 80;
}

namespace ThreeWay
{
	const int el_window = 1;						//仰角开窗大小
	const int az_window = 1;						//方位角开窗大小
	const int bin_window = 5;						//径向开窗大小
}