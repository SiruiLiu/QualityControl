#include "RadarData.h"
#include "../Config/CommonDefine.h"


PROPERTY_INITIALIZE(vector<float>, _elList, RadarData)
PROPERTY_INITIALIZE(vector<vector<float>>, _el_azList, RadarData)
PROPERTY_INITIALIZE(vector<int>, _el_rangeList, RadarData)
PROPERTY_INITIALIZE(vector<int>, _beamNumList, RadarData)
PROPERTY_INITIALIZE(vector<int>, _velLabel, RadarData)
PROPERTY_INITIALIZE(SVariableData, _data, RadarData)
PROPERTY_INITIALIZE(vector<int>, _beamPos_Length, RadarData)
PROPERTY_INITIALIZE(int, _iEl, RadarData)
PROPERTY_INITIALIZE(int, _iAz, RadarData)
PROPERTY_INITIALIZE(int, _iRange, RadarData)

PROPERTY_INITIALIZE(string, _timeStamp, RadarData)
PROPERTY_INITIALIZE(vector<float>, _azList, RadarData)
PROPERTY_INITIALIZE(vector<unsigned int>, _millSecList, RadarData)


void RadarData::ChangeDataDimension()
{
	SVariableData& outData = RadarData::get_cite_data();
	int data_Az(RadarData::get_iAz()), data_El(RadarData::get_iEl());
	vector<int> data_el_rangeList = get_el_rangeList();
	if (data_Az <= 0 || data_El <= 0 || data_el_rangeList.size() < data_El)
		return;
	for (int i = 0; i < data_El; i++)
	{
		int TempRange = data_el_rangeList[i];
		for (int j = 0; j < data_Az; j++)
		{
			outData.arrDbz[i][j].resize(TempRange);
			outData.arrDbzV[i][j].resize(TempRange);
			outData.arrVel[i][j].resize(TempRange);
			outData.arrVelV[i][j].resize(TempRange);
			outData.arrWid[i][j].resize(TempRange);
			outData.arrWidV[i][j].resize(TempRange);
			outData.arrCc[i][j].resize(TempRange);
			outData.arrDp[i][j].resize(TempRange);
			outData.arrZdr[i][j].resize(TempRange);
			outData.arrDbt[i][j].resize(TempRange);
			outData.arrSnr[i][j].resize(TempRange);
		}
	}
}

template <typename T>
int GetNanValueIndex(vector<T> vec, T nanValue)
{
	if (vec.empty())
		return 0;
	for (int i = 0; i < vec.size(); ++i)
	{
		if (vec[i] == nanValue)
			return i;
	}
	return vec.size();
}

void RadarData::FilterNanValue()
{
	SVariableData& outData = RadarData::get_cite_data();
	int data_Az(RadarData::get_iAz()), data_El(RadarData::get_iEl());
	vector<int>& data_el_rangeList = get_cite_el_rangeList();
	if (data_Az <= 0 || data_El <= 0 || data_el_rangeList.size() < data_El)
		return;
	for (int i = 0; i < data_El; i++)
	{
		int index = GetNanValueIndex<float>(outData.arrDbz[i][0], NanValue);
		data_el_rangeList[i] = index;
	}
}