#include "ComVelDealiasing.h"

//////////////////////////////////////////////////////////////////
/////////////双重频速度退模糊//////////////////////////////////////////
/////////////////////////////////////////////////////////////////

DoublePRFVelDeal::DoublePRFVelDeal(const map<string, vector<float>>& VelMaxAll, const vector<int>& inOutIndexList, const vector<int>& velLabel)
{
	// TODO：缺少重频信息
	_VelMaxAll = VelMaxAll;
	_inOutIndexList = inOutIndexList;
	_velLabel = velLabel;
}

vector<vector<vector<float>>> DoublePRFVelDeal::ImplDoublePRFVelDealFunc(const vector<vector<vector<float>>>& VelInput)
{
	vector<vector<vector<float>>> inVel = VelInput;
	ComVelDealiasing(inVel);
	return VelSmooth(inVel);
}

int DoublePRFVelDeal::ComVelDealiasing(vector<vector<vector<float>>>& inVel)
{
	_Elnum = inVel.size();
	_Aznum = inVel[0].size();
	_Binnum = inVel[0][0].size();
	int in_out_index = _inOutIndexList[0];

	vector<vector<float>> velMaxList(2, vector<float>(2, 0.0));

	float multiple = 1.0;

	//cout << "multiple == " << multiple << endl;
	velMaxList[0][0] = multiple * _VelMaxAll["PRTnarrow1"][0];
	velMaxList[0][1] = multiple * _VelMaxAll["PRTnarrow2"][0];
	velMaxList[1][0] = multiple * _VelMaxAll["PRTwide1"][0];
	velMaxList[1][1] = multiple * _VelMaxAll["PRTwide2"][0];


	vector<vector<vector<vector<float>>>> velAllList(5, vector<vector<vector<float>>>(_Elnum, vector<vector<float>>(_Aznum, vector<float>(_Binnum, 0))));
#pragma omp parallel for
	for (int i = 0; i < _Elnum; i++)
	{
		for (int j = 0; j < _Aznum; j++)
		{
			for (int k = 0; k < _Binnum; k++)
			{
				velAllList[0][i][j][k] = inVel[i][j][k] - 4.0 * velMaxList[k < in_out_index ? 0 : 1][_velLabel[j] - 1];
				velAllList[1][i][j][k] = inVel[i][j][k] - 2.0 * velMaxList[k < in_out_index ? 0 : 1][_velLabel[j] - 1];
				velAllList[2][i][j][k] = inVel[i][j][k];
				velAllList[3][i][j][k] = inVel[i][j][k] + 2.0 * velMaxList[k < in_out_index ? 0 : 1][_velLabel[j] - 1];
				velAllList[4][i][j][k] = inVel[i][j][k] + 4.0 * velMaxList[k < in_out_index ? 0 : 1][_velLabel[j] - 1];
			}

		}
	}

#pragma omp parallel for
	for (int j = 0; j < _Aznum; j++)
	{
		//后5个方位寻找另一重频
		int jAbj = -1;
		for (int n = j + 1; n < j + 5; n++)
		{
			int jTemp = n;
			if (n >= _Aznum)
			{
				jTemp -= _Aznum;
			}
			if (_velLabel[j] != _velLabel[jTemp])
			{
				jAbj = jTemp;
				break;
			}
		}
		/*向前找5个方位*/
		int jAbj2 = -1;
		for (int n = 1; n <= 5; n++)
		{
			int jTemp = j - n;
			if (jTemp < 0)
			{
				jTemp += _Aznum;
			}
			if (_velLabel[j] != _velLabel[jTemp])
			{
				jAbj2 = jTemp;
				break;
			}
		}

		if (jAbj >= 0 && jAbj2 >= 0)
		{
			int azList[3] = { j, jAbj ,jAbj2 };
			for (int i = 0; i < _Elnum; i++)
			{
				float velEffort = 0.0;
				vector<float>velSlip;
				for (int k = 0; k < 5; k++)
				{
					for (int az = 0; az < 3; az++)
					{
						for (int pow = 0; pow < 5; pow++)
						{
							velSlip.push_back(velAllList[pow][i][azList[az]][k]);
						}
					}
				}


				int velIndex = 0;

				for (int k = 2; k < _Binnum - 3; k++)
				{
					for (int az = 0; az < 3; az++)
					{
						for (int pow = 0; pow < 5; pow++)
						{
							velSlip[velIndex] = velAllList[pow][i][azList[az]][k + 5];
							velIndex++;
						}
					}
					if (velIndex == 75) velIndex = 0;



					if (inVel[i][j][k] == NanValue) continue;

					vector<float>velSort = velSlip;

					velSort.erase(remove_if(velSort.begin(), velSort.end(), [](float n) {return  fabs(n) > 70; }), velSort.end());

					if (velSort.size() < 25) continue;
					sort(velSort.begin(), velSort.end());

					vector<float>velOnly = velSort;
					int fast = 1, slow = 1, n = velOnly.size();
					while (fast < n)
					{
						if (velOnly[fast] != velOnly[fast - 1])
						{
							velOnly[slow] = velOnly[fast];
							++slow;
						}
						++fast;
					}
					if (slow < 2) continue;
					vector<int> velNum(slow, 0);
					vector<int> varNum(slow, 0);
					for (int s = 0; s < slow; s++)
					{
						varNum[s] = count(velSort.begin(), velSort.end(), velOnly[s]);
					}
					//遍历set，双指针检索velSort
					for (int s = 0; s < slow; s++)
					{
						float velTemp = velOnly[s];
						int leftIndex = 0, rightIndex = slow - 1, leftAns = slow;
						while (leftIndex <= rightIndex)
						{
							int mid = (leftIndex + rightIndex) / 2;
							if (velOnly[mid] >= velTemp - 1.5)
							{
								rightIndex = mid - 1;
								leftAns = mid;
							}
							else leftIndex = mid + 1;
						}
						leftIndex = 0, rightIndex = slow - 1;
						int rightAns = slow;
						while (leftIndex <= rightIndex)
						{
							int mid = (leftIndex + rightIndex) / 2;
							if (velOnly[mid] >= velTemp + 1.5)
							{
								rightIndex = mid - 1;
								rightAns = mid;
							}
							else leftIndex = mid + 1;
						}
						velNum[s] = accumulate(varNum.begin() + leftAns, varNum.begin() + rightAns, 0.0);//rightAns - leftAns + 1;
					}
					int numMaxIndex = (int)(std::max_element(velNum.begin(), velNum.end()) - (velNum.begin()));
					inVel[i][j][k] = velOnly[numMaxIndex];
				}
			}
		}
	}

#if 1
	vector<vector<vector<short>>> velConfig(_Elnum, vector<vector<short>>(_Aznum, vector<short>(_Binnum, 0)));
#pragma omp parallel for
	for (int i = 0; i < _Elnum; i++)
	{
		for (int j = 0; j < _Aznum; j++)
		{
			std::queue<float> velQueue;
			std::queue<float> vel2Queue;
			float velSum = 0;
			float vel2Sum = 0;
			for (int k = 0; k < 10; k++)
			{
				if (inVel[i][j][k] != NanValue)
				{
					float vel2 = inVel[i][j][k] * inVel[i][j][k];
					velQueue.push(inVel[i][j][k]);
					vel2Queue.push(vel2);
					velSum += inVel[i][j][k];
					vel2Sum += vel2;
				}
			}

			for (int k = 0; k < _Binnum; k++)
			{
				int kFinal = k + 10;
				if (k <= _Binnum - 11 && inVel[i][j][kFinal] != NanValue)
				{
					float vel2 = inVel[i][j][kFinal] * inVel[i][j][kFinal];
					velQueue.push(inVel[i][j][kFinal]);
					vel2Queue.push(vel2);
					velSum += inVel[i][j][kFinal];
					vel2Sum += vel2;
				}
				//cout << "velQueue.size() == " << velQueue.size() << endl;
				if (velQueue.size() <= 0)
					continue;
				int kFirst = k - 10;
				if (k >= 10 && inVel[i][j][kFirst] != NanValue)
				{
					float vel2 = inVel[i][j][kFirst] * inVel[i][j][kFirst];
					velQueue.pop();
					vel2Queue.pop();
					velSum -= inVel[i][j][kFirst];
					vel2Sum -= vel2;
				}

				float velStd = sqrt(vel2Sum * 1.0 / vel2Queue.size() - pow(velSum * 1.0 / velQueue.size(), 2));
				if (velStd <= 2) velConfig[i][j][k] = 2;
			}
		}
	}

	//找到初始区域最多的方位
	vector<vector<short>> rawCount(_Elnum, vector<short>(_Aznum, 0));
	vector<vector<short>> rawLabel(_Elnum, vector<short>(_Aznum, 9999));
#pragma omp parallel for 
	for (int i = 0; i < _Elnum; i++)
		for (int j = 0; j < _Aznum; j++)
			for (int k = 0; k < _Binnum; k++)
				if (velConfig[i][j][k] == 2)
				{
					rawCount[i][j]++;
					if (rawLabel[i][j] == 9999) rawLabel[i][j] = k;
				}

	//开始单偏振退模糊处理
	float Th = 15;
#pragma omp parallel for 
	for (int i = _Elnum - 1; i >= 0; i--)
	{
		int azFirst = (int)(std::max_element(rawCount[i].begin(), rawCount[i].end()) - (rawCount[i].begin()));
		int rFirst = rawLabel[i][azFirst];
		for (int j = azFirst; j < azFirst + _Aznum; j++)
		{
			int jTemp = j >= _Aznum ? j - _Aznum : j;
			for (int k = 0; k < _Binnum; k++)
			{
				float velMax = velMaxList[k < in_out_index ? 0 : 1][_velLabel[jTemp] - 1];



				if (inVel[i][jTemp][k] == NanValue) continue;
				float velSum = 0;
				int velNum = 0;
				for (int o = 1; o < 100; o++)
				{
					for (int n = jTemp - 2; n < jTemp + 3; n++)
					{
						int nTemp = n < 0 ? n + _Aznum : n;
						nTemp = nTemp >= _Aznum ? nTemp - _Aznum : nTemp;
						for (int m = i; m <= i + 1; m++)
						{
							int oLeft = k - o;
							int oRight = k + o;
							if (oLeft < 0 || oRight >= _Binnum || m < 0 || m >= _Elnum) continue;
							if (velConfig[m][nTemp][oLeft] == 2 && inVel[m][nTemp][oLeft] != NanValue)
							{
								velSum += inVel[m][nTemp][oLeft];
								velNum++;
							}

							if (velNum >= 100) break;
						}
						if (velNum >= 100) break;
					}
					if (velNum >= 100) break;
				}
				int numTemp = velNum;
				if (numTemp < 10)
				{
					for (int o = 1; o < 300; o++)
					{
						for (int n = jTemp - 2; n < jTemp + 3; n++)
						{
							int nTemp = n < 0 ? n + _Aznum : n;
							nTemp = nTemp >= _Aznum ? nTemp - _Aznum : nTemp;
							for (int m = i; m <= i + 1; m++)
							{
								int oLeft = k - o;
								int oRight = k + o;
								if (oLeft < 0 || oRight >= _Binnum || m < 0 || m >= _Elnum) continue;

								if (velConfig[m][nTemp][oRight] == 2 && inVel[m][nTemp][oRight] != NanValue)
								{
									velSum += inVel[m][nTemp][oRight];
									velNum++;
								}

								if (velNum >= 100) break;
							}
							if (velNum >= 100) break;
						}
						if (velNum >= 100) break;
					}
				}

				if (velNum <= 0) continue;
				float twoVelMean = velSum * 1.0 / velNum;


				if (fabs(inVel[i][jTemp][k] - twoVelMean) > Th)
				{
					vector<float> varList;
					vector<float> mayVelList;
					//尝试退模糊
					for (int x = 0; x < 5; x++)
					{
						varList.push_back(fabs(inVel[i][jTemp][k] + 2 * x * velMax - twoVelMean));
						mayVelList.push_back(inVel[i][jTemp][k] + 2 * x * velMax);
						varList.push_back(fabs(inVel[i][jTemp][k] - 2 * x * velMax - twoVelMean));
						mayVelList.push_back(inVel[i][jTemp][k] - 2 * x * velMax);
					}
					int goodIndex = (int)(std::min_element(varList.begin(), varList.end()) - (varList.begin()));
					inVel[i][jTemp][k] = mayVelList[goodIndex];
					velConfig[i][jTemp][k] = 2;
				}
				else
				{
					velConfig[i][jTemp][k] = 2;
				}
			}
		}
	}
#endif
	return 0;
}

vector<vector<vector<float>>> DoublePRFVelDeal::VelSmooth(vector<vector<vector<float>>>& inVel)
{
	vector<vector<vector<float>>> outVel = inVel;
	int box_r = 3;
	int box_az = 1;
#pragma omp parallel for 
	for (int zi = 0; zi < _Elnum; zi++)
	{
		for (int yi = 0; yi < _Aznum; yi++)
		{
			for (int xi = 0; xi < _Binnum; xi++)
			{
				if (inVel[zi][yi][xi] == NanValue)
					continue;
				int count = 0;
				float vel_value = 0;
				for (int deltaX = -box_r; deltaX <= box_r; deltaX++)
				{
					int	dxi = xi + deltaX;
					if (dxi < 0 || dxi >= _Binnum)
					{
						continue;
					}
					for (int deltaY = -box_az; deltaY <= box_az; deltaY++)
					{
						int dyi = yi + deltaY;
						if (dyi < 0 || dyi >= _Aznum)
						{
							if (dyi < 0) dyi += _Aznum;
							else dyi -= _Aznum;;
						}
						if (inVel[zi][dyi][dxi] != NanValue)
						{
							count++;
							vel_value += inVel[zi][dyi][dxi];
						}
					}
				}
				if (count > 0)
				{
					outVel[zi][yi][xi] = vel_value / count * 1.0;;
				}
			}
		}
	}
	return outVel;
}
