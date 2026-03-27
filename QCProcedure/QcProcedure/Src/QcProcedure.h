#pragma once
#include "../../../Tools/UtilInclude.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h"
#include "../../../ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h"
#include "../../../GlobalVariable/RadarSingleton.h"

//algorithm module header files here:
#include "../../../QCAlgorithum/NoiseRemove/Src/NoiseRemove.h"
#include "../../../QCAlgorithum/DiscretePointRemove/Src/DiscretePointRemove.h"
#include "../../../QCAlgorithum/IntensityCalibrate/Src/IntensityCalibrate.h"
#include "../../../QCAlgorithum/ZdrQc/Src/RadarZdrQc.h"
#include "../../../QCAlgorithum/CcQc/Src/RadarCcQc.h"
#include "../../../QCAlgorithum/PhidpAndKdp/Src/RadarPhidpKdpQc.h"
#include "../../../QCAlgorithum/VelocityDealiasing/Src/VelocityDealiasing.h"
#include "../../../UtilModule/JsonValidation/Src/JsonValidation.h"


#include "../../../Tools/cnpy.h"
#include "../../../QCAlgorithum/GroundClutterSuppression/Src/GroundClutterSuppression.h"
#include "../../../QCAlgorithum/AttenuationCorrection/Src/AttenuationCorrection.h"
#include "../../../QCAlgorithum/VelocityDealiasing/Src/BipolarProcess.h"
#include "../../../QCAlgorithum/VelocityDealiasing/Src/PhidpCountHVVel.h"
#include "../../../QCAlgorithum/LightningArrester/Src/LightningArrester.h"
#include "../../../QCAlgorithum/BurrRemove/Src/BurrRemove.h"
#include "../../../QCAlgorithum/BadThreeWayRemove/Src/BadThreeWayRemove.h"
#include "../../../QCAlgorithum/FillHole/Src/FillHole.h"
#include "../../../QCAlgorithum/RadarSmooth/Src/RadarSmooth.h"
#include "../../../QCAlgorithum/SuperResolution/Src/SuperResolution.h"
#include "../../../QCAlgorithum/Resolution/Src/Resolution.h"
#include "../../../Tools/RunTimeRecord.h"
#include "../../../QCAlgorithum/GroundClutterSuppression/Src/BayesGrobRemove.h"
#include "../../../DataDPPS/RadarDPPS.h"
#include "../../../QCAlgorithum/BeamCorrect/Src/BeamCorrect.h"
#include "../../../QCAlgorithum/BadThreeWayRemove/Src/SidelobeFilter.h"
#include "../../../QCAlgorithum/SeaClutter/Src/SeaClutterRemove.h"
#include "../../../QCAlgorithum/ShipFilter/ShipFilter.h"

#include "../../../QCAlgorithum/VelocityDealiasing/Src/DoublePRTVelDealiasing.h"
#include "../../../QCAlgorithum/StripeSmooth/Src/StripeSmooth.h"

#include "../../../QCAlgorithum/VelocityDealiasing/Src/ComVelDealiasing.h"
#include "../../../QCAlgorithum/ZdrQc/Src/RadarZdrQcNew.h"
#include "../../../QCAlgorithum/RingEchoRemove/Src/RingEchoRemove.h"

/*质控主流程*/
SVariableData QcProcedure(SVariableData& InputData, json& QcJson, int RadarScanType);


// 数据预处理模块 + 基本质控（新版去噪 + 离散点） + Raw数据写出 
SVariableData QcPreprocesses(SVariableData& Inputdata, json& QcJson, json hardWareJson, RadarDPPS& Dpps);
