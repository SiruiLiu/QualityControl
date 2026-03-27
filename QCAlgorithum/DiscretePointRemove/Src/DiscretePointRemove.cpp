#include "DiscretePointRemove.h"

DiscretePointRemove::DiscretePointRemove(json Qcjson)
{
	_elnum = RadarData::get_iEl();
	_aznum = RadarData::get_iAz();
	_discrete_area = Qcjson["isProcessDiscretePt"]["isProcessDiscretePt_01"]["discrtArea"];
	//cout << "_discrete_area == " << _discrete_area << endl;
}

void DiscretePointRemove::SmallRegionPointsRemove(cv::Mat& Src, cv::Mat& Dst, int AreaLimit, int CheckMode, int NeihborMode)
{
	int RemoveCount = 0;
	//新建一幅标签图像初始化为0像素点，为了记录每个像素点检验状态的标签，0代表未检查，1代表正在检查,2代表检查不合格（需要反转颜色），3代表检查合格或不需检查   
	//初始化的图像全部为0，未检查  
	cv::Mat PointLabel = cv::Mat::zeros(Src.size(), CV_8UC1);
	if (CheckMode == 1)//去除小连通区域的白色点  
	{
		for (int i = 0; i < Src.rows; i++)
		{
			for (int j = 0; j < Src.cols; j++)
			{
				if (Src.at<uchar>(i, j) < 10)
				{
					PointLabel.at<uchar>(i, j) = 3;//将背景黑色点标记为合格，像素为3  
				}
			}
		}
	}
	else//去除孔洞，黑色点像素  
	{
		for (int i = 0; i < Src.rows; i++)
		{
			for (int j = 0; j < Src.cols; j++)
			{
				if (Src.at<uchar>(i, j) > 10)
				{
					PointLabel.at<uchar>(i, j) = 3;//如果原图是白色区域，标记为合格，像素为3  
				}
			}
		}
	}


	vector<cv::Point2i>NeihborPos;//将邻域压进容器  
	NeihborPos.push_back(cv::Point2i(-1, 0));
	NeihborPos.push_back(cv::Point2i(1, 0));
	NeihborPos.push_back(cv::Point2i(0, -1));
	NeihborPos.push_back(cv::Point2i(0, 1));
	if (NeihborMode == 1)
	{
		NeihborPos.push_back(cv::Point2i(-1, -1));
		NeihborPos.push_back(cv::Point2i(-1, 1));
		NeihborPos.push_back(cv::Point2i(1, -1));
		NeihborPos.push_back(cv::Point2i(1, 1));
	}
	else int a = 0;
	int NeihborCount = 4 + 4 * NeihborMode;
	int CurrX = 0, CurrY = 0;
	int count = 0;

#if 1
	//开始检测  
	for (int i = 0; i < Src.rows; i++)
	{
		for (int j = 0; j < Src.cols; j++)
		{
			if (PointLabel.at<uchar>(i, j) == 0)//标签图像像素点为0，表示还未检查的不合格点  
			{   //开始检查  
				vector<cv::Point2i>GrowBuffer;//记录检查像素点的个数  
				GrowBuffer.emplace_back(cv::Point2i(j, i));
				PointLabel.at<uchar>(i, j) = 1;//标记为正在检查  
				int CheckResult = 0;

				for (int z = 0; z < GrowBuffer.size(); z++)
				{
					for (int q = 0; q < NeihborCount; q++)
					{
						CurrX = GrowBuffer.at(z).x + NeihborPos.at(q).x;
						CurrY = GrowBuffer.at(z).y + NeihborPos.at(q).y;
						if (CurrX >= 0 && CurrX < Src.cols && CurrY >= 0 && CurrY < Src.rows)  //防止越界    
						{
							if (PointLabel.at<uchar>(CurrY, CurrX) == 0)
							{
								GrowBuffer.emplace_back(cv::Point2i(CurrX, CurrY));  //邻域点加入buffer    
								PointLabel.at<uchar>(CurrY, CurrX) = 1;           //更新邻域点的检查标签，避免重复检查    
							}
						}
					}
				}
				if (GrowBuffer.size() > AreaLimit) //判断结果（是否超出限定的大小），1为未超出，2为超出    
					CheckResult = 2;
				else
				{
					CheckResult = 1;
					RemoveCount++;//记录有多少区域被去除  
				}

				for (int z = 0; z < GrowBuffer.size(); z++)
				{
					CurrX = GrowBuffer.at(z).x;
					CurrY = GrowBuffer.at(z).y;
					PointLabel.at<uchar>(CurrY, CurrX) += CheckResult;//标记不合格的像素点，像素值为2  
				}
				//********结束该点处的检查**********    
			}
		}
	}

#endif

	CheckMode = 255 * (1 - CheckMode);
	//开始反转面积过小的区域    
	for (int i = 0; i < Src.rows; ++i)
	{
		for (int j = 0; j < Src.cols; ++j)
		{
			if (PointLabel.at<uchar>(i, j) == 2)						//如果标记为2，表示不合格，反转成白色
			{
				Dst.at<uchar>(i, j) = CheckMode;
			}
			else if (PointLabel.at<uchar>(i, j) == 3)
			{
				Dst.at<uchar>(i, j) = Src.at<uchar>(i, j);
			}
		}
	}
}

void DiscretePointRemove::Impl_RemoveAll(SVariableData& radarData)
{
	auto& inDbz = radarData.arrDbz;
#pragma omp parallel for 
	for (int el = 0; el < _elnum; ++el)
	{
		cv::Mat src(_aznum, radarData.arrDbz[el][0].size(), CV_8UC1);
		unsigned char* ptmp = NULL;
		for (int az = 0; az < _aznum; ++az)
		{
			ptmp = src.ptr<uchar>(az);
			for (int bin = 0; bin < radarData.arrDbz[el][0].size(); ++bin)
			{
				if (inDbz[el][az][bin] != NanValue) { ptmp[bin] = 255; }
				else { ptmp[bin] = 0; }
			}
		}

		cv::threshold(src, src, 128, 255, CV_THRESH_BINARY_INV);
		//黑色是有效的点，白色是无效的点，被噪声滤除过的点
		SmallRegionPointsRemove(src, src, _discrete_area, 0, 1);

		ptmp = NULL;
		for (int az = 0; az < _aznum; ++az)
		{
			ptmp = src.ptr<uchar>(az);
			for (int bin = 0; bin < radarData.arrDbz[el][0].size(); ++bin)
			{
				if (ptmp[bin] == 255)//TODO：连等
				{
					radarData.arrDbz[el][az][bin] = NanValue;
					radarData.arrVelV[el][az][bin] = NanValue;
					radarData.arrSnr[el][az][bin] = NanValue;
					radarData.arrVel[el][az][bin] = NanValue;
					radarData.arrWid[el][az][bin] = NanValue;
					radarData.arrCc[el][az][bin] = NanValue;
					radarData.arrZdr[el][az][bin] = NanValue;
					radarData.arrDp[el][az][bin] = NanValue;
					radarData.arrKdp[el][az][bin] = NanValue;
					/*	radarData.arrDbt[el][az][bin] = NanValue;*/
				}
			}
		}
	}
}


std::vector<std::vector<std::vector<float>>> DiscretePointRemove::Impl_RemoveDp(vector<vector<vector<float>>>& inDp)
{
	std::vector<std::vector<vector<float>>> outdp = inDp;
#pragma omp parallel for 
	for (int el = 0; el < _elnum; el++)
	{
		cv::Mat src(_aznum, outdp[el][0].size(), CV_8UC1);
		unsigned char* ptmp = NULL;
		for (int az = 0; az < _aznum; az++)
		{
			ptmp = src.ptr<uchar>(az);
			for (int bin = 0; bin < outdp[el][0].size(); bin++)
			{
				if (inDp[el][az][bin] != NanValue) { ptmp[bin] = 255; }
				else { ptmp[bin] = 0; }
			}
		}
		cv::threshold(src, src, 128, 255, CV_THRESH_BINARY_INV);
		SmallRegionPointsRemove(src, src, _discrete_area, 0, 1);
		ptmp = NULL;
		for (int az = 0; az < _aznum; ++az)
		{
			ptmp = src.ptr<uchar>(az);
			for (int bin = 0; bin < outdp[el][0].size(); ++bin)
			{
				if (ptmp[bin] == 255)//TODO：连等
				{
					outdp[el][az][bin] = NanValue;
				}
			}
		}
	}
	return outdp;
}


int DiscretePointRemove::Impl_RemoveAll_AzEl(SVariableData& radarData)
{
	auto& inDbz = radarData.arrDbz;
	int _binnum = inDbz[0][0].size();
#pragma omp parallel for 
	for (int i = 0; i < _aznum; i++)
	{
		Mat src(_elnum, _binnum, CV_8UC1);
		unsigned char* ptmp = NULL;
		for (int j = 0; j < _elnum; j++)
		{
			ptmp = src.ptr<uchar>(j);
			for (int k = 0; k < _binnum; k++)
			{
				if (inDbz[j][i][k] != NanValue) { ptmp[k] = 255; }
				else { ptmp[k] = 0; }
			}
		}
		threshold(src, src, 128, 255, CV_THRESH_BINARY_INV);
		SmallRegionPointsRemove(src, src, _discrete_area, 0, 1);
		ptmp = NULL;
		for (int j = 0; j < _elnum; j++)
		{
			ptmp = src.ptr<uchar>(j);
			for (int k = 0; k < _binnum; k++)
			{
				if (ptmp[k] == 255)
				{
					radarData.arrDbz[j][i][k] = NanValue;
					radarData.arrVelV[j][i][k] = NanValue;
					radarData.arrSnr[j][i][k] = NanValue;
					radarData.arrVel[j][i][k] = NanValue;
					radarData.arrWid[j][i][k] = NanValue;
					radarData.arrCc[j][i][k] = NanValue;
					radarData.arrZdr[j][i][k] = NanValue;
					radarData.arrDp[j][i][k] = NanValue;
					radarData.arrKdp[j][i][k] = NanValue;
				}
			}
		}
	}
	return 0;
}