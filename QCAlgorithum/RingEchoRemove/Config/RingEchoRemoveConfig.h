#pragma once

struct RemoveConfig
{
	int32_t		range_th = 200;
	int32_t		win_az = 1;
	int32_t		win_range = 5;
	float		min_dpth = 0.2;
	float		max_dpth = 0.8;
	float		snr_th = 30.0;
};