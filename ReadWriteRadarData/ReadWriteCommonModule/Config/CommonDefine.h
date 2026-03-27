#pragma once


const int		Bin_Head_Flag = 0x5555AAAA;				// 协议包头包尾标识
const float		TimeStamp_Measuring_Unit_NS = 6.25;		// 纳秒级时间单位
const float		NsToMsRate = 0.000001;
const float		AzvRate = 0.01;							// 方位角缩放比例
const float		NanValue = 32767.0f;							// 无效值
const int		Interval_AZ = 20;						// az数据间隔
const int		MagicFlag = 0x4D545352;					// 旧标准格式魔术字
const int		InvalidCode = 5;						// 无效编码值
const int		NewMagicFlag = 0x4D545353;				// 新标准格式魔术字
const int		SubPulseNum = 4;						// 每个扫描波束配置包含的子脉冲块个数
const int		PRF_FLAG_Value1 = 11882188;				//重频一只取：N1PRF#1 N2PRF#1    N1PRF#2 N2PRF#2 为无效以88代替 因此最终结果 = 11:88:21:88 
const int		PRF_FLAG_Value2 = 88128822;				//重频二只取：N1PRF#2 N2PRF#2    N1PRF#1 N2PRF#1 为无效以88代替 因此最终结果 = 88:12:88:22
const int       SecondsToMicrosecond = 1000000;			// 秒--> 微妙
const float		MicrosecondToSeconds = 0.000001;		// 微秒--> 妙
const int		Hour_Seconds = 3600;					// 每小时秒数
const int		Noise_Scale = 100;						// 噪声缩放比例

const int		Define_Range_Limit = 18;
const float		PI = 3.141592653;
