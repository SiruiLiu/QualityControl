#pragma once

#ifndef M_PI
#define M_PI 3.141592653589793
#endif

const int window_az = 6;
const int window_bin = 20;


struct AzRangeArea
{
	float _elv;
	float _azv;
	float _begRange;
	float _endRange;
	int _azindex;
	int _elindex;
	int _begindex;
	int _endindex;
	float reference_vel = 0;
};

namespace SelectGoodRadial
{
	const float alpha_low = 0.1;
	const float alpha_high = 0.9;
	const float target_alpha_multiplier = 0.7;
	const int min_diff = 80;
	const int min_angle = 160;
	const int max_angle = 180;
	const int vel_diff = 20;
	const int vel_diff_2 = 20;
	const int vel_diff_3 = 20;
	const int mean_diff = 10;
}

namespace ReferenceRadial
{
	const int vel_diff_threshold = 4;
	const int vel_threshold = 6;
	const int vv_threshold = 6;
	const float alpha_1 = 0.3;
	const float alpha_2 = 0.3;
}

namespace FirstDealiase
{
	const int az_window = 4;
	const int bin_window = 10;
	const float alpha = 0.3;
	const int target_size = 10;
}


namespace CorrectVelAway
{
	const int az_window = 4;
	const int bin_window = 10;
	const float alpha = 0.3;
	const int target_size = 10;
}


namespace CorrectVelTowards
{
	const int az_window = 4;
	const int bin_window = 10;
	const float alpha = 0.3;
	const int target_size = 10;
}

namespace CorrectVelCounter
{
	const int az_window = 4;
	const int bin_window = 10;
	const float alpha = 0.3;
	const int target_size = 10;
}

namespace Isolate
{
	const int az_step = 4;
	const int bin_step = 20;
	const int search_step = 20;
	const int az_window = 8;
	const int bin_window = 40;
	const int az_window_2 = 6;
	const int bin_window_2 = 20;
	const int target_size = 10;
	const float filter_alpha = 0.4;
}


namespace CounterIsolate
{
	const int az_step = 3;
	const int bin_step = 10;
	const int search_step = 20;
	const int az_window = 8;
	const int bin_window = 40;
	const int az_window_2 = 6;
	const int bin_window_2 = 20;
	const int target_size = 10;
	const float filter_alpha = 0.4;
}


namespace CorrectVelAwayLoop
{
	const int az_window = 6;
	const int bin_window = 100;
	const int target_size_1 = 30;
	const int target_size_2 = 100;
	const float alpha_1 = 0.5;
	const float alpha_2 = 0.5;
}

namespace CorrectVelTowardsLoop
{
	const int az_window = 6;
	const int bin_window = 200;
	const int target_size_1 = 30;
	const int target_size_2 = 100;
	const float alpha_1 = 0.5;
	const float alpha_2 = 0.5;
}

namespace ProcessFlag
{
	const int   az_window = 6;
	const int   bin_window = 100;
	const int   target_size_1 = 30;
	const int   target_size_2 = 100;
	const float alpha_1 = 0.5;
	const float alpha_2 = 0.5;
}

namespace CounterFlag
{
	const int   az_window = 6;
	const int   bin_window = 100;
	const int   target_size_1 = 30;
	const int   target_size_2 = 100;
	const float alpha_1 = 0.5;
	const float alpha_2 = 0.5;
}




