#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../GlobalVariable/RadarSingleton.h"
#include "../../../ReadWriteRadarData/ReadRadarData/Src/ReadRadar.h"
#include "../../../Tools/RunTimeRecord.h"


#include "../../../ReadWriteRadarData/WriteRadarData/Src/WriteRadar.h"

//algorithm module header files here:
#include "../../../QCAlgorithum/NoiseRemove/Src/NoiseRemove.h"
#include "../../../QCAlgorithum/DiscretePointRemove/Src/DiscretePointRemove.h"


bool ImplRadarAnalysisFunc(string strFileType, string strFileName);

int ImplWriteRawDataFunc(SVariableData& data_RadarData, string OutRawPath, json hardWareJson);

int ImplWriteCanDataFunc(SVariableData& data_RadarData, string OutCanPath, json hardWareJson, bool bDataFlag);