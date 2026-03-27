# 模块说明
## 基本功能
    该模块的功能为解析外部参数文件，外部参数文件包含三个，三个文件均为Json文件，具体信息如下：
        level1qc_radar.json：质控基本信息
        MultimodalFusion.json：混合模式质控基本信息
        BasicRadarInformation.json 雷达硬件基本信息
    该模块的返回值均为Json对象，共返回三个Json对象，三个Json对象分别对应三个Json文件
## 使用说明
    构造函数说明：
        无参构造函数：ReadOutParameter()
        有参构造函数：ReadOutParameter(const string BasicQcPath, const string MultimodePath, const string RadarMessagePath);
    接口说明：
        json ReadOutParameter::GetBasicQcJsonInterface();
        json ReadOutParameter::GetMultimodeJsonInterface();
        json ReadOutParameter::GetRadarMessageJsonInterface();
    调用说明：
        //调用无参构造函数
        ReadOutParameter OutParameter;//三个Json文件路径为上层目录下的conf里
        //调用有参构造函数，
        const string BasicQcPath = ""；
        const string MultimodePath = "";
        const string RadarMessagePath = "";
        ReadOutParameter OutParameter(BasicQcPath,MultimodePath,RadarMessagePath);//三个Json文件路径为外部传入
        //接口调用
        json BasicQcJson = OutParameter.GetBasicQcJsonInterface();//获取质控基本信息Json对象
        json MultimodeJson = OutParameter.GetMultimodeJsonInterface();//获取混合模式质控基本信息Json对象
        json RadarMessageJson = OutParameter.GetRadarMessageJsonInterface();//获取雷达硬件基本信息Json对象
    异常捕捉：
        捕捉文件不存在异常与打开文件失败异常，并记录日志文件、控制台输出
    补充说明：
        json对象的使用与其他语言一致，这里不进行陈述
        目前使用的C++Json解析方法为：xxxxx方法，该方法仅依赖一个外部文件：json.hpp,无需再次导入外部依赖
    
## 目录说明

    E:
    │  ReadMe.md # 操作介绍
    │  
    ├─api
    │      ReadOutParameterInterface.cpp # 解析外部参数接口
    │      
    ├─conf
    │      BasicRadarInformation.json # 雷达硬件基本信息
    │      level1qc_radar.json # 质控基本信息
    │      MultimodalFusion.json # 混合模式质控基本信息
    │      
    └─core
            ReadOutParameter.cpp #.cpp
            ReadOutParameter.h #.h
## 常见问题说明
        调用无参构造的时候，注意配置相对路径，通过GetCurrentDirectory()方法获取当前程序的运行目录，自行回退目录
        eg:
            调用方法：
	            char path[MAX_PATH];
	            GetCurrentDirectory(MAX_PATH, path);
	            cout << path << endl;    
            out: E:\质控源码版本控制\001质控程序优化\Program\BaseData_QC_Process\out\build\x64-Release
	        无参构造调用路径如下：
               this->_RadarMessagePath = "../../../ReadOutParameter/conf/BasicRadarInformation.json";
	            this->_MultimodePath = "../../../ReadOutParameter/conf/MultimodalFusion.json";
	            this->_BasicQcPath = "../../../ReadOutParameter/conf/level1qc_radar.json";

           
