#include "BipolarProcess.h"


Phidp_Fold::Phidp_Fold()
{

}

Phidp_Fold::~Phidp_Fold()
{
}

vector<vector<vector<float>>> Phidp_Fold::Phidp_Fold_Interface(vector<vector<vector<float>>>& Qdpdata, int window_size, float binlen)
{
	vector<vector<vector<float>>> arrDpVel = Qdpdata;
	for (int i = 0; i < arrDpVel.size(); i++)
		for (int j = 0; j < arrDpVel[i].size(); j++)
			for (int k = 0; k < arrDpVel[i][j].size(); k++)
				if (arrDpVel[i][j][k] != NanValue)
					arrDpVel[i][j][k] = arrDpVel[i][j][k] / 2.0;

	_Init_Ref = GlobalParam::PhidpInitList;
	/*初始相位的处理*/
	for (int i = 0; i < _Init_Ref.size(); ++i)
	{
		_Init_Ref[i] = _Init_Ref[i] / 2.0;
	}
	vector<vector<vector<float>>> Temp_Qdpdata = arrDpVel;
	vector<vector<vector<float>>> STDQdpdata = Assign_Data(arrDpVel);
	/*核心函数*/
	Deal_Qdp_Fold_Tow(arrDpVel, STDQdpdata, Temp_Qdpdata, _Init_Ref, window_size, binlen);
	/*存储不减去初始相位的phidp数据*/
	vector<vector<vector<float>>> returdata = arrDpVel;
	return returdata;
}

std::vector<float> Phidp_Fold::ReadInitialPhaseFile(const string& filePath)
{
	// Read the file and return the vector
	std::ifstream initialPhaseFile(filePath);
	if (!initialPhaseFile.is_open())
	{
		throw std::runtime_error("Failed to open the configuration file: " + filePath);
	}
	std::string header;
	std::getline(initialPhaseFile, header);

	std::string line{};
	std::vector<float> elLabel;
	float initial_phase[64];

	int index = 0;
	while (std::getline(initialPhaseFile, line))
	{
		std::vector<string> v;
		StringOperation::SplitString(line, v, ",");
		initial_phase[index] = std::stof(v[3]);
		index++;
	}
	initialPhaseFile.close();

	for (int i = 0; i < RadarData::get_iEl(); i++)
	{
		elLabel.push_back(initial_phase[i]);
	}

	return elLabel;
}

int Phidp_Fold::Deal_Qdp_Fold_Tow(
	vector<vector<vector<float>>>& Qdpdata,
	vector<vector<vector<float>>> STDQdpdata,
	vector<vector<vector<float>>> Temp_Qdpdata,
	vector<float> Init_ref, int window_size, float binlen)
{
	float Tempbinlen = binlen / 1000.0;
	//cout << "Tempbinlen == " << Tempbinlen << endl;
#pragma omp parallel for
	for (int el = 0; el < Qdpdata.size(); ++el)
	{
		for (int az = 0; az < Qdpdata[el].size(); ++az)
		{
			float temp_Init = Init_ref[el];

			for (int bin = 2; bin < Qdpdata[el][az].size(); ++bin)
			{

				if (Qdpdata[el][az][bin] == NanValue)
					continue;
				double phidp_sum = 0.0, phidp_sum_2 = 0.0;
				double Phidp_180_sum = 0.0, phidp_180_sum_2 = 0.0;
				double Range_sum = 0.0, Range_sum_2 = 0.0;
				double Range_phidp_sum = 0.0, Range_phidp_180_sum = 0.0;
				double std = 0.0, std_180 = 0.0;
				double range = 0.0, slope = 0.0, slope_180 = 0.0;
				double final_std = 0.0;
				double final_slope = 0.0;
				int count = 0;
				if (bin < window_size - 1)
				{
					for (int i = 0; i <= bin; ++i)
					{
						if (Qdpdata[el][az][i] != NanValue)
						{
							count++;

							/*计算Phidp的和*/
							phidp_sum += Temp_Qdpdata[el][az][i] * 1.0;
							/*计算Phidp的平方和*/
							phidp_sum_2 += Temp_Qdpdata[el][az][i] * Temp_Qdpdata[el][az][i] * 1.0;
							/*-------------------------上述操作是为了计算std-------------------------------*/
							/*计算phidp+180和*/
							Phidp_180_sum += STDQdpdata[el][az][i] * 1.0;
							/*计算phidp+180的平方和*/
							phidp_180_sum_2 += STDQdpdata[el][az][i] * STDQdpdata[el][az][i] * 1.0;
							/*-------------------------上述操作是为了计算std_180-------------------------------*/
							/*距离和*/
							Range_sum += i * Tempbinlen;
							/*距离的平方的和*/
							Range_sum_2 += i * Tempbinlen * i * Tempbinlen;
							/*-------------------------上述操作是为了计算range_std-------------------------------*/

							/*距离*phidp 的和*/
							Range_phidp_sum += i * Tempbinlen * Temp_Qdpdata[el][az][i];
							/*距离*phidp+180 的和*/
							Range_phidp_180_sum += i * Tempbinlen * STDQdpdata[el][az][i];
						}
					}
				}
				else if (bin >= window_size - 1)
				{
					for (int i = bin - window_size + 1; i <= bin; ++i)
					{
						if (Qdpdata[el][az][i] != NanValue)
						{
							count++;

							phidp_sum += Temp_Qdpdata[el][az][i] * 1.0;
							/*计算Phidp的平方和*/
							phidp_sum_2 += Temp_Qdpdata[el][az][i] * Temp_Qdpdata[el][az][i] * 1.0;
							/*-------------------------上述操作是为了计算std-------------------------------*/
							/*计算phidp+180和*/
							Phidp_180_sum += STDQdpdata[el][az][i] * 1.0;
							/*计算phidp+180的平方和*/
							phidp_180_sum_2 += STDQdpdata[el][az][i] * STDQdpdata[el][az][i] * 1.0;
							/*-------------------------上述操作是为了计算std_180-------------------------------*/
							/*距离和*/
							Range_sum += i * Tempbinlen;
							/*距离的平方的和*/
							Range_sum_2 += i * Tempbinlen * i * Tempbinlen;
							/*-------------------------上述操作是为了计算range_std-------------------------------*/

							/*距离*phidp 的和*/
							Range_phidp_sum += i * Tempbinlen * Temp_Qdpdata[el][az][i];
							/*距离*phidp+180 的和*/
							Range_phidp_180_sum += i * Tempbinlen * STDQdpdata[el][az][i];
						}
					}
				}


				if (count <= 5)
					continue;

				std_180 = sqrt(phidp_180_sum_2 / count * 1.0 - pow(Phidp_180_sum / count * 1.0, 2));
				std = sqrt(phidp_sum_2 * 1.0 / count * 1.0 - pow(phidp_sum * 1.0 / count * 1.0, 2));


				if (std::isnan(std_180)) std_180 = 0;
				if (std::isnan(std)) std = 0;


				double temp = 0.0;
				if (temp = (count * Range_sum_2 - Range_sum * Range_sum))// 判断分母不为0
				{
					slope = (count * Range_phidp_sum - Range_sum * phidp_sum) / temp;
					slope_180 = (count * Range_phidp_180_sum - Range_sum * Phidp_180_sum) / temp;
				}



				if (std < std_180)
				{
					final_std = std;
					final_slope = slope;
				}
				else if (std > std_180)
				{
					final_std = std_180;
					final_slope = slope_180;
				}
				else if (fabs(std - std_180) < 0.0001)
				{
					final_std = std;
					final_slope = slope;
				}

				if (final_std < 20 && final_slope> -20 && final_slope < 20 /*&& snr >5*/)
				{
					temp_Init += final_slope * Tempbinlen;
					if (Qdpdata[el][az][bin] - temp_Init < -80.0)
					{
						Qdpdata[el][az][bin] += 180;
					}
					else if (Qdpdata[el][az][bin] - temp_Init > 80.0)
					{
						Qdpdata[el][az][bin] -= 180;
					}
				}
				else
				{
					if (Qdpdata[el][az][bin] - temp_Init < -80.0)
					{
						Qdpdata[el][az][bin] += 180;
					}
					else if (Qdpdata[el][az][bin] - temp_Init > 80.0)
					{
						Qdpdata[el][az][bin] -= 180;
					}
				}

			}
		}
	}
	return 0;
}

vector<vector<vector<float>>> Phidp_Fold::Db1LinearBinFill(const vector<vector<vector<float>>>& PhaseFoldp)
{
	int elnum = PhaseFoldp.size();
	int aznum = PhaseFoldp[0].size();
	int binnum = PhaseFoldp[0][0].size();
	// 输出出去的是全部填充后的值
	vector<vector<vector<float>>> FillPhidp = PhaseFoldp;
#pragma omp parallel for
	for (int el = 0; el < elnum; ++el)
	{
		for (int az = 0; az < aznum; ++az)
		{
			int Frist_Xnum = count_if(PhaseFoldp[el][az].begin(), PhaseFoldp[el][az].end(), [&](const short value) {return value != NanValue; });
			if (Frist_Xnum < 2)
				continue;
			for (int bin = 0; bin < binnum - 1; )
			{
				int nextbin = bin; // 寻找第一个有效点的下标
				while (PhaseFoldp[el][az][nextbin] == NanValue && nextbin < binnum - 1) nextbin++;
				if (nextbin >= binnum - 1)break;
				int nanbin = nextbin + 1;// 寻找在有效点后的第一个无效点的位置
				while (PhaseFoldp[el][az][nanbin] != NanValue && nanbin < binnum - 1) nanbin++;
				if (nanbin >= binnum - 1)break;
				int followbin = nanbin + 1;// 寻找接下来有效点的位置
				while (PhaseFoldp[el][az][followbin] == NanValue && followbin < binnum && nanbin < binnum) followbin++;
				if (followbin >= binnum)break;

				int front = nanbin - 1;
				if (followbin - front > 1 && PhaseFoldp[el][az][followbin] != NanValue)
				{
					for (int i_temp = nanbin; i_temp < followbin; i_temp++)
					{
						float K = (PhaseFoldp[el][az][followbin] * 1.0 - PhaseFoldp[el][az][front] * 1.0) / ((followbin - front) * 1.0);
						for (int i_temp = nanbin; i_temp < followbin; i_temp++)
						{
							FillPhidp[el][az][i_temp] = K * ((i_temp - front) * 1.0) + PhaseFoldp[el][az][front];
						}
					}
				}
				bin = followbin;
			}

			int nextbin = 0; // 寻找第一个有效点的下标
			while (PhaseFoldp[el][az][nextbin] == NanValue && nextbin < binnum)nextbin++;
			if (PhaseFoldp[el][az][nextbin] != NanValue && nextbin < binnum)
				for (int i = 0; i < nextbin; i++)
					FillPhidp[el][az][i] = PhaseFoldp[el][az][nextbin];


			int overbin = binnum - 1;
			while (PhaseFoldp[el][az][overbin] == NanValue && overbin > 0) overbin--;
			if (PhaseFoldp[el][az][overbin] != NanValue && overbin > 0)
				for (int i = overbin + 1; i < binnum; i++)
					FillPhidp[el][az][i] = PhaseFoldp[el][az][overbin];
		}
	}
	return FillPhidp;
}

/*倒置数据 -- 将数据做一备份（只要小于0，+360）*/
vector<vector<vector<float>>> Phidp_Fold::Assign_Data(vector<vector<vector<float>>> Qdpdata)
{
	vector<vector<vector<float>>> Tempdp = Qdpdata;
#pragma omp parallel for
	for (int el = 0; el < Qdpdata.size(); ++el)
	{
		for (int az = 0; az < Qdpdata[el].size(); ++az)
		{
			for (int bin = 0; bin < Qdpdata[el][az].size(); ++bin)
			{
				if (Qdpdata[el][az][bin] < 0)
				{
					Tempdp[el][az][bin] = Qdpdata[el][az][bin] + 180;
				}
				else if (Qdpdata[el][az][bin] >= 0)
				{
					Tempdp[el][az][bin] = Qdpdata[el][az][bin];
				}
			}
		}
	}
	return Tempdp;
}
