#pragma once
/*#include "../../Tools/UtilInclude.h"*/
#include "../../../Tools/UtilInclude.h"




template<typename T>
class Vec1D {
public:
	using Type = std::vector<T>;
};

template<typename T>
class Vec2D {
public:
	using Type = std::vector<std::vector<T>>;
};

template<typename T>
class Vec3D {
public:
	using Type = std::vector<std::vector<std::vector<T>>>;
};




struct SVariableData
{
	vector<vector<vector<float>>> arrDbz;
	vector<vector<vector<float>>> arrDbzV;
	vector<vector<vector<float>>> arrVel;
	vector<vector<vector<float>>> arrVelV;
	vector<vector<vector<float>>> arrWid;
	vector<vector<vector<float>>> arrWidV;
	vector<vector<vector<float>>> arrCc;
	vector<vector<vector<float>>> arrZdr;
	vector<vector<vector<float>>> arrZdrV;
	vector<vector<vector<float>>> arrDp;
	vector<vector<vector<float>>> arrKdp;
	vector<vector<vector<float>>> arrSnr;
	vector<vector<vector<float>>> arrDbt;
};

#pragma pack(push,1)
struct TempRadarParam
{
	int Polarization = 4;
	float PRTnarrow1 = 123.0;
	float PRTnarrow2 = 153.0;
	float PRTwide1 = 301.0;
	float PRTwide2 = 376.0;
	float TheoryVmax = 36;
};

enum EPolarizationType
{
	EPT_None = 0,
	EPT_Horizontal = 1,
	EPT_Vertical = 2,
	EPT_HoriAndVert = 3,
	EPT_HoriOrVert = 4,
	EPT_Max,
};

struct BinHeader
{
	int header = 0;
	short type = 0;
	short temp1 = 0;
	int temp2 = 0;
	int temp3 = 0;
	int end = 0;
};

struct SingleDataHeader
{
	unsigned short narrowNoiseV;	// 窄脉冲噪声值
	unsigned short wideNoiseV;		// 宽脉冲噪声值
	unsigned short azV;				// 当前方位角
	unsigned short elVLabel;		// 当前波位
	unsigned short beamNum;			// 波束个数
	unsigned short blind;
	unsigned short narrowSum;
	unsigned short dataLength;
	float temp;
	char GPSInformation[72];
	unsigned int millSecDt;
	unsigned short velLabel2;
	unsigned short velLabel;
	char reserve[8];
};


struct DualDataHeader
{
	unsigned short hori_narrowNoiseV;
	unsigned short vert_narrowNoiseV;
	unsigned short hori_wideNoiseV;
	unsigned short vert_wideNoiseV;
	unsigned short azV;
	unsigned short elVLabel;
	unsigned short beamNum;
	unsigned short blind;
	unsigned short narrowSum;
	unsigned short dataLength;
	float temp;
	char GPSInformation[72];
	//char altitude[8];
	unsigned int millSecDt;
	unsigned short velLabel2;
	unsigned short velLabel;
	char reserve[4];
};

//通用头块
struct GenericHeader
{
	int MagicNumber = 1297371986;//魔术字-固定标志-0x4D545352
	short MajorVersion = 2;//主版本号
	short MinorVersion = 112;//次版本号
	int GenericType = 1;//文件类型-基数据文件
	int ProductType = 1;//产品类型-暂未生效
	int Flag = 0;
	char Reserved[12];//保留字段
};
//站点配置
struct SiteConfig
{
	char SiteCode[8] = "FS01";//站号
	char SiteName[32] = "FoShan";//站点名称
	float Latitude = 32.6;//纬度------------------
	float Longitude = 121.3;//经度----------------
	int AntennaHeight = 200;//天线高度------------
	int GroundHeight = 200;//地面高度-------------
	float Frequency = 9900;//工作频率-------------
	float BeamWidthHori = 0.1;//水平波束宽度（待定）
	float BeamWidthVert = 0.1;//垂直波束宽度（待定）
	int RDA_Version = 1;//RDA版本号（待定）
	short RadarType = 65;//雷达类型--------------------？
	short AntennaGain = 2;//天线增益（待定）
	short TransmittingFeederLoss = 2;//发射馈线损耗（待定）
	short ReceivingFeederLoss = 2;//接收馈线损耗
	short OtherLoss = 2;//其他损耗
	char Reserved[46];//保留字段
};
//任务配置
struct TaskConfig
{
	char TaskName[32] = "VCP21";//任务名称（待定）
	char TaskDescription[128];//任务描述（暂无）
	int Polarization = 3;//极化方式-bin获取-1水平-2垂直-3同时-4交替
	int ScanType = 0;//扫描任务类型-体扫--------------写死or传参？
	int PulseWidth = 40;//脉冲宽度----------------------------参1
	int ScanStartTime;//扫描开始时间-bin文件获取每个方位的扫描时间
	int CutNumber = 64;//扫描层数----------对应波束模式--------参2
	float HorizontalNoise;//水平通道噪声----------宽or窄为准？
	float VerticalNoise;//垂直通道噪声
	float HorizontalCalibration;//水平通道标定值--------------
	float VerticalCalibration;//垂直通道标定值----------------
	float HorizontalNoiseTemperature;//水平通道噪声温度---bin信处温度*1000转开式温度
	float VerticalNoiseTemperature;//垂直通道噪声温度---bin信处温度*1000
	float ZDR_Calibration;//ZDR标定偏差-----------------------
	float PHIDP_Calibration;//差分相移标定偏差----------------
	float LDR_Calibration;//系统LDR标定偏差-------------------
	float T1;
	float T2;
	float T1out;
	float T2out;
	char Reserved[24];//保留字段
};
//扫描配置
struct CutConfig
{
	int ProcessMode = 2;//处理模式-2-FFT
	int WaveForm = 5;//波形类别--------------------------单0-1-2/双重频5？
	float PRF1 = 357.2;//脉冲重复频率1
	float PRF2 = 476.2;//脉冲重复频率2
	int DealiasingMode;//速度退模糊方法-1，2，3，4模式
	float Azimuth;//方位角
	float Elevation;//仰角
	float StartAngle = 0;//ppi模式下的起始方位角--bin定一个
	float EndAngle = 359;//结束方位角
	float AngularResolution = 90.0 / 64.0;//角度分辨率(参数传入)
	float ScanSpeed;//扫描速度(参数传入)
	int LogResolution = 30;//强度分辨率(参数传入)
	int DopplerResolution = 30;//多普勒分辨率(参数传入)
	int MaximumRange1;//频率1最大距离（暂无）
	int MaximumRange2;//频率2最大距离（暂无）
	int StartRange;//起始距离（盲区距离）
	int Sample1;//频率1点数--------暂时写为最大点数（bin）
	int Sample2;//频率2点数
	int PhaseMode = 1;//相位编码模式-1固定相位
	float AtmosphericLoss = 0;//大气衰减-写死为0
	float NyquistSpeed = 24;//最大不模糊速度(参数传入)
	long long MomentsMask = 1692;//数据类型掩码-------------默认全存（待定）
	long long MomentsSizeMask = 1024;//数据大小掩码----------对应位置数据的字节长度
	int MiscFilterMask = 0;//滤波设置掩码---------------写死
	float SQI_Threshold = 0.0;//
	float SIG_Threshold = 0.0;//
	float CSR_Threshold = 0.0;//
	float LOG_Threshold = 0.0;//
	float CPA_Threshold = 0.0;//
	float PMI_Threshold = 0.0;//
	float DPLOG_Threshold = 0.0;//
	char ThresholdsReserved[4];//阈值门限保留
	int dBT_Mask = 0;//dBT质控掩码
	int dBZ_Mask = 0;//dBZ质控掩码
	int Velocity_Mask = 0;//速度质控掩码
	int SpectrumWidth_Mask = 0;//谱宽质控掩码
	int DP_Mask = 0;//偏振量质控掩码
	char MaskReserved[12];//质控掩码保留位
	int ScanSync;//扫描同步标志（暂无）
	int Direction = 1;//天线运行方向(参数传入)
	short GroundClutterClassifierType = 1;//地物杂波图类型（暂无）
	short GroundClutterFilterType = 0;//地物滤波类型（暂无）
	short GroundClutterFilterNotchWidth = 1;//地物滤波宽度（暂无）
	short GroundClutterFilterWindow = 0;//滤波窗口类型（暂无）



	float BasicNoise = 0;
	float BasicFactor = 0;
	float DbzCorrect = 0;
	float ZdrCorrect = 0;
	float CcCorrect = 0;
	float Reserved_01 = 0;
	float Reserved_02 = 0;
	float Reserved_03 = 0;
	float Reserved_04 = 0;
	float InitPhidp = 0;

	char Reserved[32];//保留字段

	//264
};
//径向头块
struct RadialHeader
{
	int RadialState = 999;//径向数据状态-3开始1中间4结束
	int SpotBlank = 0;//消隐标志-0正常
	int SequenceNumber;//序号-体扫中的序号
	int RadialNumber;//径向数-扫描中的数量
	int ElevationNumber;//仰角编号-第几层仰角
	float Azimuth;//方位角
	float Elevation;//仰角
	int Seconds;//径向数据采集的时间
	int Microseconds;//除去秒数剩下的微妙
	int LengthData;//后面的径向数据块所占用的长度
	int MomentNumber;//数据类别数量--后面有几种数据
	short Reserve;//保留字段
	short HorizontalEstimatedNoise;//径向的水平估计噪声
	short VerticalEstimatedNoise;//径向的垂直估计噪声
	char ZipType = 0;//0默认不压缩
	char Reserved[13];//保留字段
};
//径向数据头（后面跟一个径向一个种类的数据）
struct MomentHeader
{
	int DataType;//数据类型0-64中的一种
	int Scale;//比例---为正即除---为负即乘
	int Offset;//偏移
	short BinLength;//库字节长度-----一个点数据的字节长度
	short Flags;//数据标志位（暂无）
	int Length;//距离库数据的长度---后面的径向数据的字节长度
	char Reserved[12];//保留字段
};
//-----------------------------------------新标准格式---------------------------------------------------
//通用头块
struct NewGenericHeader
{
	int MagicNumber = 0x4D545353;		//魔术字-固定标志-0x4D545353
	unsigned short MajorVersion = 2;	//主版本号
	unsigned short MinorVersion = 112;	//次版本号
	int GenericType = 16;				//文件类型-基数据文件
	int ProductType = 1;				//产品类型-暂未生效
	int flag = 0;
	int NewOldFlag = 0;
	char Reserved[8];					//保留字段
};
//站点配置
struct NewSiteConfig
{
	char SiteCode[8] = "Site";		//站号
	char SiteName[32] = "Code";		//站点名称
	float Latitude = 32.6;			//纬度
	float Longitude = 121.3;		//经度
	int AntennaHeight = 200;		//天线高度
	int GroundHeight = 200;			//地面高度
	float Frequency = 9900;			//工作频率
	int AntennaType = 2;			//天线类型
	int TRNumber = 64;				//收发单元数量
	int RDAVersion = 1;				//RDA版本号（待定）
	short RadarType = 70;			//雷达类型
	char Reserved[54];				//保留字段
};
//任务配置
struct NewTaskConfig
{
	char TaskName[32] = "VCP21";	//任务名称（待定）
	char TaskDescription[128];		//任务描述（暂无）
	int Polarization = 3;			//极化方式-bin获取-1水平-2垂直-3同时-4交替
	int ScanType = 0;				//扫描任务类型-体扫--------------写死or传参？
	int ScanBeamNumber = 4;			//扫描配置中的发射波束数量
	int CutNumber = 48;				//接收仰角数目
	int RayOrder = 1;				//径向数据排序
	long long ScanStartTime;		//扫描开始时间-bin文件获取每个方位的扫描时间
	char Reserved[68];				//保留字段
};
/*波束扫描配置块*/
struct NewBeamConfig
{
	int BeamIndex = 0;			//扫描波束编号
	int BeamType = 1;			//扫描波束类型
	int SubPulseNumber = 2;		//子脉冲数量（待定）
	float TxBeamDirect = 0.8;	//发射波束中心指向（待定）
	float TxBeamWidthH = 1.5;	//发射波束水平宽度（待定）
	float TxBeamWidthV = 1.5;	//发射波束垂直宽度（待定）
	float TxBeamGain = 1.5;		//发射波束增益（待定）
	char BeamNum = 1;			// 字段新增波束个数
	char Reserved[99];			//（待定）
};
// 子脉冲参数(待定)
struct NewSubPulseConfig
{
	int SubPulseStrategy = 0;		//子脉冲策略
	int SubPulseModulation = 0;		//子脉冲调频方式
	float SubPulseFrequency = 0;	//子脉冲中心频率
	float SubPulseBandWidth = 0;	//子脉冲带宽
	int SubPulseWidth = 0;			//子脉冲脉冲宽度
	float HorNoise = 50;			//水平通道噪声
	float VerNoise = 50;			//垂直通道噪声
	float HorCalibration = 50;		//水平通道标定
	float VerCalibration = 50;		//垂直通道标定
	float HorNoiseTemperature = 50;	//水平通道噪声温度
	float VerNoiseTemperature = 50;	//垂直通道噪声温度
	float ZdrCalibrate = 10;		//zdr标定偏差
	float PhidpCalibrate = 180;		//phidp标定偏差
	float LdrCalibrate = 0;			//ldr标定偏差
	short PulsePoint = 0;			//脉冲距离库数
	char Reserved[70];
};
//接收仰角配置块
struct NewCutConfig
{
	short CutIndex = 0;			//扫描层索引
	short TxBeamIndex = 0;		//发射波束索引
	float RxBeamElv = 0.0;		//接收波束指向
	float TxBeamGain = 0;		//发射波束增益
	float RxBeamWidthH = 0;		//接收波束水平宽度
	float RxBeamWidthV = 0;		//接收波束垂直宽度
	float RxBeamGain = 0;		//接收波束增益


	int ProcessMode = 2;		//处理模式-2-FFT
	int WaveForm = 5;			//波形类别--单0-1-2/双重频5？
	float N1PRF1 = 357.2;		//第一组脉冲重复频率1
	float N1PRF2 = 476.2;		//第一组脉冲重复频率2
	float N2PRF1 = 357.2;		//第二组脉冲重复频率1
	float N2PRF2 = 476.2;		//第二组脉冲重复频率2

	int DealiasingMode;			//速度退模糊方法-1，2，3，4模式
	float Azimuth = 0;			//方位角
	float StartAngle = 0;		//ppi模式下的起始方位角--bin定一个
	float EndAngle = 359;		//结束方位角
	float AngularResolution = 90.0 / 64.0;//角度分辨率(参数传入)
	float ScanSpeed = 0;		//扫描速度(参数传入)
	float LogResolution = 30;	//强度分辨率(参数传入)
	float DopplerResolution = 30;//多普勒分辨率(参数传入)
	int MaximumRange1 = 1472;	//频率1最大距离（暂无）
	int MaximumRange2 = 1472;	//频率2最大距离（暂无）
	int StartRange = 0;			//起始距离（盲区距离）
	int Sample1 = 1472;			//频率1点数--------暂时写为最大点数（bin）
	int Sample2 = 1472;			//频率2点数
	int PhaseMode = 1;			//相位编码模式-1固定相位
	float AtmosphericLoss = 0;	//大气衰减-写死为0
	float NyquistSpeed = 24;		//最大不模糊速度(参数传入)
	long long MomentsMask = 1692;	//数据类型掩码-------------默认全存（待定）
	long long MomentsSizeMask = 1024;	//数据大小掩码----------对应位置数据的字节长度
	int MiscFilterMask = 0;		//滤波设置掩码---------------写死
	float SQI_Threshold = 0.0;
	float SIG_Threshold = 0.0;
	float CSR_Threshold = 0.0;
	float LOG_Threshold = 0.0;
	float CPA_Threshold = 0.0;
	float PMI_Threshold = 0.0;
	float DPLOG_Threshold = 0.0;
	char ThresholdsReserved[4];		//阈值门限保留
	int dBT_Mask = 0;				//dBT质控掩码
	int dBZ_Mask = 0;				//dBZ质控掩码
	int Velocity_Mask = 0;			//速度质控掩码
	int SpectrumWidth_Mask = 0;		//谱宽质控掩码
	int DP_Mask = 0;				//偏振量质控掩码
	char MaskReserved[12];			//质控掩码保留位
	char Reserved[4];				//质控掩码保留位


	int Direction = 1;				//天线运行方向(参数传入)
	short GroundClutterClassifierType = 1;//地物杂波图类型（暂无）
	short GroundClutterFilterType = 0;//地物滤波类型（暂无）
	short GroundClutterFilterNotchWidth = 1;//地物滤波宽度（暂无）
	short GroundClutterFilterWindow = 0;//滤波窗口类型（暂无）


	//int BasicNoise = 70;
	//int BasicFactor = -140;
	//char Reserved2[36];		//保留字段

	float BasicNoise = 0;
	float BasicFactor = 0;
	float DbzCorrect = 0;
	float ZdrCorrect = 0;
	float CcCorrect = 0;
	float Reserved_01 = 0;
	float Reserved_02 = 0;
	float Reserved_03 = 0;
	float Reserved_04 = 0;
	float InitPhidp = 0;
	char RadarMode = 0;
	char Reserved_05 = 0;
	char Reserved_06 = 0;
	char Reserved_07 = 0;
};
//径向头块
struct NewRadialHeader
{
	int RadialState = 999;			//径向数据状态-3开始1中间4结束
	int SpotBlank = 0;				//消隐标志-0正常
	int SequenceNumber;				//序号-体扫中的序号
	int RadialNumber;				//径向数-扫描中的数量
	int ElevationNumber;			//仰角编号-第几层仰角
	float Azimuth;					//方位角
	float Elevation;				//仰角
	long long Seconds;				//径向数据采集的时间
	int Microseconds;				//除去秒数剩下的微妙
	int LengthData;					//后面的径向数据块所占用的长度
	int MomentNumber;				//数据类别数量--后面有几种数据
	short ScanBeamIndex;			//波束编号
	short HorizontalEstimatedNoise;	//径向的水平估计噪声
	short VerticalEstimatedNoise;	//径向的垂直估计噪声
	unsigned int PRFFlag = 0;		//重频标志

	char Reserved[70];				//保留字段
};

//径向数据头（后面跟一个径向一个种类的数据）
struct NewMomentHeader
{
	int DataType;		//数据类型0-64中的一种
	int Scale;			//比例---为正即除---为负即乘
	int Offset;			//偏移
	short BinLength;		//库字节长度-----一个点数据的字节长度
	short Flags;		//数据标志位（暂无）
	int Length;			//距离库数据的长度---后面的径向数据的字节长度
	char Reserved[12];	//保留字段
};


enum EMomentDataType
{
	EMDT_dBT = 1,
	EMDT_dBZ = 2,
	EMDT_V = 3,
	EMDT_W = 4,
	EMDT_ZDR = 7,
	EMDT_LDR = 8,
	EMDT_CC = 9,
	EMDT_DP = 10,
	EMDT_KDP = 11,
	EMDT_SNRH = 16,
	EMDT_SNRV = 17,
	EMDT_Zc = 32,
	EMDT_Vc = 33,
	EMDT_Wc = 34,
	EMDT_ZDRc = 35,
};

enum ERadialStateType
{
	ERST_azBegin = 0,
	ERST_Mid,
	ERST_azEnd,
	ERST_ScanBegin,
	ERST_ScanEnd,
	ERST_RHIBegin,
	ERST_RHIEnd,
	ERST_Max = 999,
};

enum EPulseType
{
	EPT_Single = 1,
	EPT_Dual = 2,
};

enum EEncodeInvaildValue
{
	EEIV_Single = 0,	// 信号小于门限
	EEIV_RF,			// 距离折叠RF
	EEIV_UnScanned,		// 未扫描
	EEIV_Unknown,		// 未知数据
	EEIV_Reverse,		// 保留
	EEIV_Boundary,
};

// 水利测雨雷达基数据
/*
* 结构组成： 文件卷标 + 数据头文件 + 数据记录块
* 1、雷达基数据：RD；衍生数据标识符 GD
* 2、国家、省和水利测雨雷达站名等雷达站基本信息须采用汉字标注，其中雷达站名标注为所在地的行政村名称。
* 3、文件名、数据文件头的时制为世界时，占8位
* 4、数据块中仰角层必须从正北开始，沿顺时针等间隔存储
* 5、所有距离库长度必须相同，按实际距离库长存储
* 6、偏移与缩放
* 7、文件压缩方式位BZip2，后缀位bz2
*/

/*
* 文件命名格式："水利部门标识" + '_' + "雷达基数据标识" + '_' + "年月日" + '_' + "时分秒" + '_' + "水利测雨雷达站编码" + '.dat'
* 水利部门标识为‘SL’
* 雷达基数据标识为‘BO’
*
*/
// 文件卷标
struct WCFileLable
{
	char VolumeLable[4];	// 雷达基数据固定标识符
	char VersionNo[4];		// 数据格式版本号
	unsigned long int FileLength; // 字节数
	unsigned int RayOrder; // 1 先仰角后方位角  0：先方位角后仰角
	WCFileLable(string lable = "", string version = "", int length = 0, int order = 0) :FileLength(length), RayOrder(order)
	{
		if (!lable.empty())
		{
			int copyLength = lable.length() > sizeof(VolumeLable) - 1 ? sizeof(VolumeLable) - 1 : lable.length();
			std::memcpy(VolumeLable, lable.c_str(), copyLength);
			VolumeLable[copyLength] = '\0';
		}
		if (!version.empty())
		{
			int copyLength = version.length() > sizeof(VersionNo) - 1 ? sizeof(VersionNo) - 1 : version.length();
			std::memcpy(VersionNo, version.c_str(), copyLength);
			VersionNo[copyLength] = '\0';
		}
	}
};

// 数据头文件
struct WCDataHeader
{
	char Country[20];		// 国家名
	char Province[20];		// 省名
	char SiteName[32];		// 水利测雨雷达站名
	char SiteID[12];		// 水利测雨雷达站编码
	char RadarType[20];		// 雷达型号
	int Longitude;			// 天线所在经度 以1/10000度为计数单位
	int Latitude;			// 天线所在纬度 以1/10000度为计数单位
	int Height;				// 天线高度 以1/10米为计数单位
	short SYear;
	short SMonth;
	short SDay;
	short SHour;
	short SMinute;
	short SSecond;
	short EYear;
	short EMonth;
	short EDay;
	short EHour;
	short EMinute;
	short ESecond;
	WCDataHeader(string country = "", string province = "", string siteName = "", string siteID = "",
		string radarType = "", int longitude = 0, int latitude = 0, int height = 0,
		short sYear = 0, short sMonth = 0, short sDay = 0, short sHour = 0, short sMinute = 0, short sSecond = 0,
		short eYear = 0, short eMonth = 0, short eDay = 0, short eHour = 0, short eMinute = 0, short eSecond = 0)
		: Longitude(longitude), Latitude(latitude), Height(height), SYear(sYear), SMonth(sMonth), SDay(sDay),
		SHour(sHour), SMinute(sMinute), SSecond(sSecond), EYear(eYear), EMonth(eMonth), EDay(eDay),
		EHour(eHour), EMinute(eMinute), ESecond(eSecond)
	{
		if (!country.empty())
		{
			int copyLength = country.length() > sizeof(Country) - 1 ? sizeof(Country) - 1 : country.length();
			std::memcpy(Country, country.c_str(), copyLength);
			Country[copyLength] = '\0';
		}
		if (!province.empty())
		{
			int copyLength = province.length() > sizeof(Province) - 1 ? sizeof(Province) - 1 : province.length();
			std::memcpy(Province, province.c_str(), copyLength);
			Province[copyLength] = '\0';
		}
		if (!siteName.empty())
		{
			int copyLength = siteName.length() > sizeof(SiteName) - 1 ? sizeof(SiteName) - 1 : siteName.length();
			std::memcpy(SiteName, siteName.c_str(), copyLength);
			SiteName[copyLength] = '\0';
		}
		if (!siteID.empty())
		{
			int copyLength = siteID.length() > sizeof(SiteID) - 1 ? sizeof(SiteID) - 1 : siteID.length();
			std::memcpy(SiteID, siteID.c_str(), copyLength);
			SiteID[copyLength] = '\0';
		}
		if (!radarType.empty())
		{
			int copyLength = radarType.length() > sizeof(RadarType) - 1 ? sizeof(RadarType) - 1 : radarType.length();
			std::memcpy(RadarType, radarType.c_str(), copyLength);
			RadarType[copyLength] = '\0';
		}
	}
};

struct LayerParam
{
	unsigned int		DBegin;			// 本层数据记录开始位置(字节数)
	short int			ElevationAngle;	// 本层仰角度数，单位为 1 / 100度
	unsigned short int	MaxV;			// 本层的最大可测速度, 计数单位为 0.01 米 / 秒
	unsigned short int	MaxL;			// 本层的最大可测距离, 以 10 米为计数单位
	short int			VarCounts;		// 本层变量个数（最多 7 个）
	vector<short>		VarCode;
	vector<short>		GateCounts;
};

struct WCDataBlockInfo
{
	unsigned short int LayerCounts;		// 仰角层数
	unsigned short int RadialCounts;		// 扫描线根数
	unsigned int DataWidth;		// 数据库长, 以米为单位
	vector<LayerParam> LayerInfo;
};

struct WCDataBlock
{
	vector<vector<vector<vector<short>>>> Data;
};

// 水利雷达各参量对应枚举
enum WCVarCodeType
{
	EWCCT_None = 0,
	EWCCT_Dbz,
	EWCCT_V,
	EWCCT_W,
	EWCCT_Zdr,
	EWCCT_Dp,
	EWCCT_Kdp,
	EWCCT_CC,
	EWCCT_Max,
};


struct BeamPosDataHeader
{
	unsigned int	MagicNumberBegin = 0xAAAAAAAA;	//校验码  固定为：0xAAAAAAAA
	long long		DataWidth;					// 数据包大小
	uint64_t		ScanTime;					// 探测时间戳
	short			AzMs;						// 毫秒
	unsigned short	Azimuth;					// 方位角  0.01
	short			CPIFlag;					//重频标志1 - CPI1 、2 - CPI2
	short			ElevationNum;				// 仰角个数
	short			ElRangeList[90];			// 距离库数
	short			MomentNum;					//基数据个数
	unsigned char   Moment[36] = { '\0' };					//基数据标识码
	unsigned short  Scale[36] = { 0 };						// 比例;比例顺序与基数据标识码对应，真实值 = 存储值 / 比例
	char			SiteCode[8] = { '\0' };
	char			Reserved[182];				//保留字段
	unsigned int	MagicNumberEnd = 0xFFFFFFFF;	//校验码  固定为：0xAAAAAAAA
};

#pragma pack(pop)
