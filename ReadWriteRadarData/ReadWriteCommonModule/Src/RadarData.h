#pragma once

#include <vector>
#include <string>
#include "../Config/CommonStruct.h"

using std::vector;

#define PROPERTY_REGISTER(type, name)\
	private:\
		static type name;\
	public:\
		static void set##name(type v) {\
			name = v;\
		}\
		static type get##name() {\
			return name;\
		}\
		static type& get_cite##name() {\
			return name;\
		}\

#define PROPERTY_INITIALIZE(type, name, classname)\
	type classname::name;\

class RadarData
{
	PROPERTY_REGISTER(vector<float>, _elList)				// 仰角信息
	PROPERTY_REGISTER(vector<vector<float>>, _el_azList)	// 每层仰角对应的方位角
	PROPERTY_REGISTER(vector<int>, _el_rangeList)				// 每层仰角对应距离库数
	PROPERTY_REGISTER(vector<int>, _beamNumList)			//波位--波束个数
	PROPERTY_REGISTER(vector<int>, _velLabel)				// 双重频标志  --方位重频
	PROPERTY_REGISTER(SVariableData, _data)					// 径向数据
	PROPERTY_REGISTER(vector<int>, _beamPos_Length) // 波位数据长度
	PROPERTY_REGISTER(int, _iEl)
	PROPERTY_REGISTER(int, _iAz)
	PROPERTY_REGISTER(int, _iRange)
	PROPERTY_REGISTER(vector<float>, _azList)

	PROPERTY_REGISTER(string, _timeStamp)
	PROPERTY_REGISTER(vector<unsigned int> , _millSecList)
public:
	static void ChangeDataDimension();
	static void FilterNanValue();
};


