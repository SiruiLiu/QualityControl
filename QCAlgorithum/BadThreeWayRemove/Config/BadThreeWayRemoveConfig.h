#pragma once

#pragma once

// cc开窗阈值
const int cc_window_az = 3;
const int cc_window_bin = 3;

// 强度开窗阈值
const int dbz_window_az = 10;
const int dbz_window_bin = 10;

//高度阈值
const int begin_height = 5000;
const int end_height = 9000;

const float	UniteAreaFlag = 50.0f;
const float invalid_float = -999.0;

struct parameters_badThreeWave
{
	int el = 17;
	int useFlag = 2;
	int snrMax_th = 30;
	int snrValidSum_th = 10;
	int snrDiff_min = 20;
	int snrDiff_max = 100;
	int height = 5;
	int range_validnum_th = 100;
	float vertical_valid_th = 0.3;
	int vel_std_th = 5;
	int phidp_std_th = 50;
	float cc_std_th = 0.25;
	int Cycle = 360;

	int L_easing = 2;
	int el_limit = 30;
	int N_RANGE_easing = 30;
	float RANGE_FRAC_LIM_easing = 0.3;
	int connectivity = 4;
	int AreaLimit1 = 0;
	int AreaLimit2 = 300;
};

struct SWindow
{
	int az_win;
	int bin_win;
	void init(int az = 0, int bin = 0)
	{
		az_win = az;
		bin_win = bin;
	}
	SWindow(int az = 0, int bin = 0)
		: az_win(az), bin_win(bin)
	{
	}
};

struct  parameters_window
{
	SWindow	snrWin;
	SWindow phidpWin;
	SWindow velWin;
	SWindow ccWin;
	SWindow snrValidWin;
	SWindow expandZoneWin;
	parameters_window(int snrAz = 2, int snrBin = 5, int phidpAz = 3, int phidpBin = 20, int velAz = 3, int velBin = 20, int ccAz = 1, int ccBin = 5, int snrValidAz = 0, int snrValidBin = 200, int expandZoneAz = 2, int expandZoneBin = 5)
		: snrWin(snrAz, snrBin), phidpWin(phidpAz, phidpBin), velWin(velAz, velBin), ccWin(ccAz, ccBin), snrValidWin(snrValidAz, snrValidBin), expandZoneWin(expandZoneAz, expandZoneBin)
	{
	}
};
