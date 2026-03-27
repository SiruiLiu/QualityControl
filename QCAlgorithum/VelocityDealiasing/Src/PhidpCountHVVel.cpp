#include "PhidpCountHVVel.h"


HvVel::HvVel(int HvBegbinFold)
{
	VMAX = GlobalParam::GlobalVMAX;
	// 获取初始相位
	this->Initdp = GlobalParam::PhidpInitList;
	_HvBegbinFold = HvBegbinFold; // 底层折叠
}

HvVel::~HvVel()
{
	//cout << "~HvVel()" << endl;
}

vector<vector<vector<float>>> HvVel::ImplHvVel(const vector<vector<vector<float>>>& arrdp, const vector<vector<vector<float>>>& Vel1,
	const vector<vector<vector<float>>>& vvVel)
{
	vector<vector<vector<float>>> additiveDp = InitDpAdditive(arrdp);
	vector<vector<vector<float>>> newvel = PhidpCountVel(additiveDp, Vel1);
	return VelCriterion(arrdp, Vel1, vvVel, newvel);
}

vector<vector<vector<float>>> HvVel::InitDpAdditive(const vector<vector<vector<float>>>& arrdp)
{
	vector<vector<vector<float>>> tempdp(arrdp);
	vector<float> tempinit = Initdp;

	while (1)
	{
		int number = 0;
		for (int i = 1; i < arrdp.size(); i++)
		{
			if (tempinit[i] - tempinit[i - 1] < -200)
			{
				number++;
				for (int w = 0; w < arrdp[i].size(); w++)
				{
					for (int k = 0; k < arrdp[i][w].size(); k++)
					{
						if (tempdp[i][w][k] != NanValue)
							tempdp[i][w][k] += 180;
					}
				}
				tempinit[i] += 360;
			}
		}
		if (number == 0)
			break;
	}

	return tempdp;
}

vector<vector<vector<float>>> HvVel::PhidpCountVel(const vector<vector<vector<float>>>& InitDpAdd, const vector<vector<vector<float>>>& Vel1)
{
	float pi = 3.141592653;
	int elnum = InitDpAdd.size();
	int aznum = InitDpAdd[0].size();
	vector<vector<vector<float>>> NewVel;
	NewVel.resize(elnum);
	for (int el = 0; el < elnum; el++)
	{
		NewVel[el].resize(aznum);
		for (int az = 0; az < aznum; az++)
		{
			NewVel[el][az].resize(InitDpAdd[el][az].size(), NanValue);
		}
	}


#pragma omp parallel for
	for (int i = 0; i < elnum; i++)
	{
		for (int j = 0; j < aznum; j++)
		{
			//cout << "az == " << dataProperty.azV[j] << endl;
			for (int k = 0; k < InitDpAdd[i][j].size(); k++)
			{
				if (InitDpAdd[i][j][k] != NanValue)
				{
					// -------- 计算相位 ------- 
					// phidp 角度转弧度
					float RadDp = -(InitDpAdd[i][j][k]) * pi / 180.0;
					// 计算速度
					float velvalue = -Vel1[i][j][k] * pi / VMAX[i][j][k];
					std::complex<float> vel{ 0, velvalue };
					std::complex<float> phidp{ 0, RadDp };
					// 获取初相
					std::complex<float> InitPhidp = exp(vel) * exp(phidp);
					float initdp = arg(InitPhidp);

					float newVel = -VMAX[i][j][k] / pi * initdp;
					NewVel[i][j][k] = newVel;
				}
			}
		}
	}
	return NewVel;
}

vector<vector<vector<float>>> HvVel::VelCriterion(const vector<vector<vector<float>>>& InitDpAdd,
	const vector<vector<vector<float>>>& Vel1,
	const vector<vector<vector<float>>>& vvVel,
	const vector<vector<vector<float>>>& newvel)
{
	vector<vector<vector<float>>> tempdp(InitDpAdd);
	vector<vector<vector<float>>> NewVel(newvel);
	int elnum = InitDpAdd.size();
	int aznum = InitDpAdd[0].size();
	bool flag = false;

	if (_HvBegbinFold == 0) // 我认为不太正常
	{
		flag = true;
		cout << "lower el Phidp Exist Fold" << endl;
		vector<float> tempinit = Initdp;
		tempinit[0] += 360;
		for (int w = 0; w < aznum; w++)
		{
			for (int k = 0; k < InitDpAdd[0][w].size(); k++)
			{
				if (tempdp[0][w][k] != NanValue)
					tempdp[0][w][k] += 180;
			}
		}


		while (1)
		{
			int number = 0;
			for (int i = 1; i < elnum; i++)
			{
				if (tempinit[i] - tempinit[i - 1] < -200)
				{
					number++;
					for (int w = 0; w < aznum; w++)
					{
						for (int k = 0; k < InitDpAdd[i][w].size(); k++)
						{
							if (tempdp[i][w][k] != NanValue)
								tempdp[i][w][k] += 180;
						}
					}
					tempinit[i] += 360;
				}
			}
			if (number == 0)
				break;
		}
	}
	// 重新计算
	if (flag == true)
		return PhidpCountVel(tempdp, Vel1);
	else
		return NewVel;
}
