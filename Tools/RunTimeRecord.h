#pragma once
#include "UtilInclude.h"
#include <string>

class RunTime
{
public:

	/// <summary>
	/// 统计某一段程序的运行效率（以当前时间 - 上次运行的时间）
	/// </summary>
	/// <param name="Description：">记录位置的情况说明</param>
	/// <param name="afterTime：">上一次运行结束的时间</param>
	/// <returns>0</returns>
	static inline std::string  ELAPSEDTIME(std::chrono::steady_clock::time_point& afterTime)
	{
		auto Tempclock = std::chrono::duration<double>(std::chrono::steady_clock::now() - afterTime).count();
		std::string Temptime = std::to_string(Tempclock);
		afterTime = std::chrono::steady_clock::now();
		return Temptime;
	}
};