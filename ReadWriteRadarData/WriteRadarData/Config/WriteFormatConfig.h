#pragma once
#include <map>
#include <string>

/*雷达数据新标准格式标志配置表*/
static std::map<std::string, int> NewScale
{
	{"dbz",2},{"v",2},{"w",2},{"cc",200},{"zdr",16},{"dp",100},
	{"kdp",10},{"snrh",2},{"snrv",2},{"zc",2},{"vc",2},{"wc",2},{"zdrc",16},
	{"ldr",10},{"dbt",2}
};

static std::map<std::string, int> NewBinLength
{
	{"dbz",1},{"v",1},
	{"w",1},{"cc",1},
	{"zdr",1},{"dp",2},
	{"kdp",1},{"snrh",1},{"snrv",1},{"zc",1},{"vc",1},{"wc",1},{"zdrc",1},
	{"ldr",2},{"dbt",1}
};

static std::map<std::string, int> NewOffset
{
	{"dbz",66},{"v",129},
	{"w",129},{"cc",5},
	{"zdr",130},{"dp",50},
	{"kdp",50},{"snrh",20},{"snrv",20},{"zc",66},{"vc",129},{"wc",129},{"zdrc",130},
	{"ldr",500},{"dbt",66}
};

static std::map<int, int > MapPRFflag
{
	{1,11882188},{2,88128822}
};

