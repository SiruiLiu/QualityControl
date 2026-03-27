#pragma once
#include <map>
#include <string>

static std::map<std::string, int> MomentDataType
{
	{"dbz",2},{"v",3},{"w",4},{"cc",9},{"zdr",7},{"dp",10},{"kdp",11},{"snrh",16},
	{"snrv",17},{"zc",32},{"vc",33},{"wc",34}, {"zdrc",35},
	{"ldr",8},{"dbt",1}
};

static std::map<std::string, float> BinScale
{
	{"dbz",1},{"v",100},
	{"w",1},{"cc",100},
	{"zdr",10},{"dp",1},
	{"kdp",1},{"snrh",1},{"snrv",1},{"zc",1},{"vc",100},{"wc",1},{"zdrc",1},
	{"ldr",1},{"dbt",1}
};

static std::map<std::string, int> Scale
{
	{"dbz",1},{"dp",1},
	{"v",2},{"w",2},{"cc",200},{"zdr",16},
	{"kdp",10},{"snrh",2},{"snrv",2},{"zc",1},{"vc",2},{"wc",2},{"zdrc",16},
	{"ldr",10},{"dbt",2}
};

static std::map<std::string, int> BinLength
{
	{"dbz",1},{"dp",2},
	{"v",1},{"w",1},{"cc",1},
	{"zdr",1},{"kdp",1},{"snrh",1},{"snrv",1},
	{"zc",1},{"vc",1},{"wc",1},{"zdrc",1},
	{"ldr",2},{"dbt",1}
};

static std::map<std::string, int> Offset
{
	{"dbz",25},{"dp",185},
	{"v",129},{"w",129},{"cc",5},
	{"zdr",130},{"kdp",50},{"snrh",20},{"snrv",20},
	{"zc",25},{"vc",129},{"wc",129},{"zdrc",130},
	{"ldr",500},{"dbt",66}
};

