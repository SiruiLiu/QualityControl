#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../Tools/json.hpp"

using json = nlohmann::json;

class JsonValidation
{
public:
	/*开关检查*/
	static void SwitchCheck(const json & parameters);
	/*硬件参数检查*/
	static void HardWareConfigCheck(const json& parameters);

private:
	/*硬件数组检查*/
	static void CheckArraySize(const json & arr, size_t expectedSize, const std::string& arrName);

};

