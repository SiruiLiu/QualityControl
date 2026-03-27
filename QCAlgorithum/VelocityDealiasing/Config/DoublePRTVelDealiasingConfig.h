#pragma once


namespace Remove_Error_Data_Range
{
	const int count_threshold = 2;
	const int win_range = 5;
}

namespace Remove_Error_Data_Azi
{
	const int count_threshold = 0;
	const int win_azi = 1;
	const int win_range = 0;
}

namespace DPRF_Vel_Dealias_Method
{
	const float win_azi = 1;
	const int win_range = 0;
}

namespace DPRF_Vel_Dealias_Range
{
	const int count_threshold = 3;
	const int win_azi = 0;
	const int win_range = 5;
}

namespace Remove_Error_Data_2D
{
	const int count_threshold = 0;
	const int win_azi = 2;
	const int win_range = 30;
}