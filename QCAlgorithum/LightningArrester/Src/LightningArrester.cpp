#include "LightningArrester.h"

LightArrester::LightArrester(json Qcjson)
{
	//cout << "come in LightArrester" << endl;
	this->_leftvec = Qcjson["isLightningArrester"]["isLightningArrester_01"]["left"].get<std::vector<float>>();
	this->_rightvec = Qcjson["isLightningArrester"]["isLightningArrester_01"]["right"].get<std::vector<float>>();
}

LightArrester::~LightArrester()
{
	//cout << "get out LightArrester" << endl;
}

int LightArrester::Impl_LightArrester_Func(const vector<float>& azV, vector<vector<vector<float>>>& arrDbz, vector<vector<vector<float>>>& arrZdr, vector<vector<vector<float>>>& arrCc)
{
	for (int i = 0; i < _leftvec.size(); i++)
	{
		_indexs.clear();
		_left_indexs.clear();
		_right_indexs.clear();	
		_handleWidth = 0;			
		_sampleWidth = 0;
		InitazMessage(azV, _leftvec[i], _rightvec[i]);
		hander(arrDbz);
		hander(arrCc);
		hander(arrZdr);
	}	
	return 0;
}


int LightArrester::InitazMessage(const vector<float> &azV,float az1,float az2)
{
	int index = 0;
	/*获取处理域的方位下标*/
	vector<int> temp_indexs;
	while (index < azV.size())
	{
		//cout << index << " " << this->azV[index] << endl;
		if (azV[index] >= az1 && azV[index] <= az2)
		{
			/*如果获取的下标发生跳跃，说明处理域下标是由方位角数组的首尾组成的*/
			if (_indexs.size() != 0 && index - _indexs[_indexs.size() - 1] != 1)
			{
				temp_indexs = _indexs;
				_indexs.clear();
			}
			this->_indexs.push_back(index);
		}
		index++;
	}
	for (int i = 0; i < temp_indexs.size(); i++)
	{
		this->_indexs.push_back(temp_indexs[i]);
	}


	this->_handleWidth = this->_indexs.size();  /*处理区域的方位方向宽度*/
	this->_sampleWidth = this->_handleWidth;    /*样本区域的宽度*/

	/*获取左侧样本域的方位下标*/
	index = this->_indexs[0] - 1;
	while (this->_left_indexs.size() != this->_sampleWidth)
	{
		if (index == -1)
		{
			index = azV.size() - 1;
		}
		this->_left_indexs.push_back(index);

		index--;
	}

	/*获取右侧样本域的方位下标*/
	index = _indexs[_indexs.size() - 1] + 1;
	while (this->_right_indexs.size() != this->_sampleWidth)
	{
		if (index == azV.size())
		{
			index = 0;
		}
		this->_right_indexs.push_back(index);
		index++;
	}
	return 0;
}


/// <summary>
/// 镜像权重处理
/// </summary>
/// <param name="arr"></param>
/// <returns></returns>
bool LightArrester::hander(vector<vector<vector<float>>>&arr)
{
	float handle_data;		/*当前选中的处理数据*/
	float left_data = 0;	/*左侧样本域当前选中数据*/
	float right_data = 0;	/*右侧样本域当前选中数据*/
	int left_indexs_index;				/*左侧样本域下标数组的下标*/
	int right_indexs_index;				/*右侧样本域下标数组的下标*/
	/*数据的处理*/
	for (int i = 0; i < arr.size(); i++)
	{
		/*沿着方位角方向对处理区域进行处理*/
		for (int k = 0; k < arr[i][0].size(); k++)
		{
			left_indexs_index = 0;	/*左侧样本域下标数组的下标*/
			right_indexs_index = this->_sampleWidth - 1;	/*右侧样本域下标数组的下标*/

			for (int j = 0; j < _indexs.size(); j++)
			{
				handle_data = arr[i][_indexs[j]][k];						/*当前选中的处理数据*/
				left_data = arr[i][_left_indexs[left_indexs_index]][k];		/*左侧样本域当前选中数据*/
				right_data = arr[i][_right_indexs[right_indexs_index]][k];	/*右侧样本域当前选中数据*/

				/*处理域当前位置数据为无效值，或者两侧对应的样本域数据均为无效值时，不做处理*/
				if (handle_data == NanValue || (left_data == NanValue && right_data == NanValue))
				{

				}
				/*对应的左侧样本域为无效值， 右侧为有效值，则选用右侧样本域当前位置数据填充处理域当前位置数据 */
				else if (left_data == NanValue && right_data != NanValue)
				{
					handle_data = right_data;
				}
				/*对应的右侧样本域为无效值， 左侧为有效值，则选用左侧样本域当前位置数据填充处理域当前位置数据 */
				else if (left_data != NanValue && right_data == NanValue)
				{
					handle_data = left_data;
				}
				/*如果左右两侧对应样本域数据以及当前处理域原数据均为有效值， 则进行镜像权重处理*/
				else
				{
					
					handle_data = (left_data * (this->_handleWidth - 1 - j) + right_data * j) * 1.0 / (this->_handleWidth - 1);

				}

				left_indexs_index++;
				right_indexs_index--;

			}
		}
	}
	return true;
}




