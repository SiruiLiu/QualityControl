#include "VelocityDealiasing.h"


int WrapAround(int value, int nbeam)
{
	// Ensure wrapping around for negative values
	return (value % nbeam + nbeam) % nbeam;
}


inline std::vector<float> CalculateAbsoluteDifferences(const std::vector<float>& inputVector)
{
	std::vector<float> result;

	for (size_t i = 1; i < inputVector.size(); ++i) {
		short diff = std::fabs(inputVector[i] - inputVector[i - 1]);
		result.push_back(diff);
	}

	return result;
}

inline double CalculateNanMean(const std::vector<float>& vec, size_t start, size_t end)
{
	double sum = 0.0;
	size_t count = 0;

	for (size_t i = start; i < end; ++i)
	{
		if (vec[i] != NanValue)
		{
			sum += vec[i];
			++count;
		}
	}

	return (count > 0) ? (sum / count) : 0;
}


inline float CalculateMedian(std::vector<float>& values) {
	const std::size_t size = values.size();

	if (size == 0) {
		return 0.0f;
	}

	const size_t middle = size / 2;

	if (size % 2 == 0) {
		std::nth_element(values.begin(), values.begin() + middle, values.end());
		const float upper_median = values[middle];
		const float lower_median = *std::max_element(values.begin(), values.begin() + middle);
		return (lower_median + upper_median) / 2.0f;
	}
	else {
		std::nth_element(values.begin(), values.begin() + middle, values.end());
		return values[middle];
	}
}



/*Constructor with para*/
VelocityDealiasing::VelocityDealiasing(const json& VelPara,
	bool diag,
	const vector<float>& nyquist_velocity, const int RadarMode) :
	_diag(diag),
	_RadarMode(RadarMode),
	_elnum(RadarData::get_iEl()),
	_aznum(RadarData::get_iAz()),
	_binnum(RadarData::get_iRange()),
	_connected_domain_size(VelPara["connected_domain_size"]),
	_validDistance(VelPara["IsolatedEchoes"]["valid_distance"]),
	_maxAngle(VelPara["IsolatedEchoes"]["max_angle"]),
	_angle_radial_diff_low(VelPara["IsolatedEchoes"]["angle_radial_diff_low"]),
	_angle_radial_diff_high(VelPara["IsolatedEchoes"]["angle_radial_diff_high"]),
	_validDistanceCounter(VelPara["IsolatedEchoes_CounterClockWise"]["valid_distance"]),
	_maxAngleCounter(VelPara["IsolatedEchoes_CounterClockWise"]["max_angle"]),
	_angle_radial_diff_low_counter(VelPara["IsolatedEchoes_CounterClockWise"]["angle_radial_diff_low"]),
	_angle_radial_diff_high_counter(VelPara["IsolatedEchoes_CounterClockWise"]["angle_radial_diff_high"]),
	_alpha_1(VelPara["IsolatedEchoes"]["alpha_1"]),
	_alpha_2(VelPara["IsolatedEchoes"]["alpha_2"]),
	_alpha_3(VelPara["IsolatedEchoes"]["alpha_3"]),
	_alpha_1_couter(VelPara["IsolatedEchoes_CounterClockWise"]["alpha_1"]),
	_alpha_2_couter(VelPara["IsolatedEchoes_CounterClockWise"]["alpha_2"]),
	_alpha_3_couter(VelPara["IsolatedEchoes_CounterClockWise"]["alpha_3"])
{

	/*获取所有仰角对应的人为参数*/
	if (VelPara["Subjectivity"]["isSubjectivity"] == 1)
	{
		_SubjectivityFlag = 1;
		vector<vector<string>> AzBinArea = VelPara["Subjectivity"]["AzRangeArea"].get<vector<vector<string>>>();
		_AzBinArea.resize(AzBinArea.size());
		_SubjectivityRef.resize(_elnum);
		_SubjectivityAz.resize(_elnum);
		_good_point_mask.resize(_elnum);
		_Subjectivity_Elindex.resize(AzBinArea.size());
		for (int i = 0; i < AzBinArea.size(); i++)
		{
			_AzBinArea[i].resize(AzBinArea[i].size());
			for (int j = 0; j < AzBinArea[i].size(); j++)
			{
				_AzBinArea[i][j]._elv = stof(StringOperation::SplitString(AzBinArea[i][j], "-")[0]);
				_AzBinArea[i][j]._azv = stof(StringOperation::SplitString(AzBinArea[i][j], "-")[1]);
				_AzBinArea[i][j]._begRange = stof(StringOperation::SplitString(AzBinArea[i][j], "-")[2]);
				_AzBinArea[i][j]._endRange = stof(StringOperation::SplitString(AzBinArea[i][j], "-")[3]);
				float radians = _AzBinArea[i][j]._elv * PI / 180.0f;
				float BegDisKm = _AzBinArea[i][j]._begRange / cosf(radians);
				float EndDisKm = _AzBinArea[i][j]._endRange / cosf(radians);
				_AzBinArea[i][j]._begindex = BegDisKm * 1000.0 / GlobalParam::LogResolution;
				_AzBinArea[i][j]._endindex = EndDisKm * 1000.0 / GlobalParam::LogResolution;
				if (_AzBinArea[i][j]._endindex >= _binnum)_AzBinArea[i][j]._endindex = _binnum - 1;
			}
		}
	}
	auto it = VelPara.find("VmaxVn");
	if (it != VelPara.end()) { this->_VmaxVn = VelPara["VmaxVn"]; }

	//初始化部分重要信息容器
	_finalFlag = std::vector<std::vector<std::vector<int>>>(_elnum, std::vector<std::vector<int>>(_aznum, std::vector<int>(_binnum, 255)));
	_processFlag = std::vector<int>(_elnum, 0);

	_vynq3D = std::vector<std::vector<std::vector<float>>>(_elnum, std::vector<std::vector<float>>(_aznum, std::vector<float>(_binnum, 0.0)));
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				_vynq3D[el][az][bin] = nyquist_velocity[el];
			}
		}
	}
	_radialInformation = std::vector<std::vector<int>>(_elnum);
	_nyquistVelocity = nyquist_velocity;
	/*对数组阈值信息进行解析*/
	JsonParse(VelPara);
}


void VelocityDealiasing::JsonParse(const json& VelPara)
{
	auto in = VelPara["IsolatedEchoes"]["first_layer_limits"];
	if (in.size() == 3 or in.empty())
		_first_layer_limits = std::vector<int>(in.begin(), in.end());
	else
	{
		std::cout << "Error: Need 3 Parameters, Please Check the Json File!!!";
		exit(-1);
	}

	in = VelPara["IsolatedEchoes"]["second_layer_limits"];
	if (in.size() == 4 or in.empty())
		_second_layer_limits = std::vector<int>(in.begin(), in.end());
	else
	{
		std::cout << "Error: Need 4 Parameters, Please Check the Json File!!!";
		exit(-1);
	}

	in = VelPara["IsolatedEchoes"]["third_layer_limits"];
	if (in.size() == 4 or in.empty())
		_third_layer_limits = std::vector<int>(in.begin(), in.end());
	else
	{
		std::cout << "Error: Need 4 Parameters, Please Check the Json File!!!";
		exit(-1);
	}

	in = VelPara["IsolatedEchoes"]["forth_layer_limits"];
	if (in.size() == 3 or in.empty())
		_forth_layer_limits = std::vector<int>(in.begin(), in.end());
	else
	{
		std::cout << "Error: Need 3 Parameters, Please Check the Json File!!!";
		exit(-1);
	}

	in = VelPara["IsolatedEchoes_CounterClockWise"]["first_layer_limits"];
	if (in.size() == 3 or in.empty())
		_first_layer_limits_counter = std::vector<int>(in.begin(), in.end());
	else
	{
		std::cout << "Error: Need 3 Parameters, Please Check the Json File!!!";
		exit(-1);
	}

	in = VelPara["IsolatedEchoes_CounterClockWise"]["second_layer_limits"];
	if (in.size() == 4 or in.empty())
		_second_layer_limits_counter = std::vector<int>(in.begin(), in.end());
	else
	{
		std::cout << "Error: Need 4 Parameters, Please Check the Json File!!!";
		exit(-1);
	}

	in = VelPara["IsolatedEchoes_CounterClockWise"]["third_layer_limits"];
	if (in.size() == 4 or in.empty())
		_third_layer_limits_counter = std::vector<int>(in.begin(), in.end());
	else
	{
		std::cout << "Error: Need 4 Parameters, Please Check the Json File!!!";
		exit(-1);
	}

	in = VelPara["IsolatedEchoes_CounterClockWise"]["forth_layer_limits"];
	if (in.size() == 3 or in.empty())
		_forth_layer_limits_counter = std::vector<int>(in.begin(), in.end());
	else
	{
		std::cout << "Error: Need 3 Parameters, Please Check the Json File!!!";
		exit(-1);
	}
}


template <typename T>
std::vector<int> VelocityDealiasing::ArgSort(const std::vector<T>& v)
{
	std::vector<int> idx(v.size());
	std::iota(idx.begin(), idx.end(), 0);
	std::sort(idx.begin(), idx.end(), [&v](int i1, int i2) { return v[i1] < v[i2]; });
	return idx;
}



// 对数据进行排序操作
void VelocityDealiasing::Impl_PreTreatment(SVariableData& radar_data)
{
	//auto& radar_data = RadarData::get_cite_data();

	for (int i = 0; i < _binnum; i++)
	{
		_radarRange.emplace_back(i * GlobalParam::LogResolution);
	}

	// azV_elV : 方位角
	// 将第一层的方位角进行排序操作，随之对应的v、vv速度进行排序
	std::vector<int> azimuth_sort = ArgSort(RadarData::get_cite_el_azList()[0]);
	std::vector<std::vector<std::vector<float>>> vel_sort = radar_data.arrVel;
	std::vector<std::vector<std::vector<float>>> raw_vv_sort = radar_data.arrVelV;
#pragma omp parallel for
	for (int i = 0; i < _elnum; ++i) {
		for (int j = 0; j < _aznum; ++j) {
			for (int k = 0; k < _binnum; ++k) {
				vel_sort[i][j][k] = radar_data.arrVel[i][azimuth_sort[j]][k];
				raw_vv_sort[i][j][k] = radar_data.arrVelV[i][azimuth_sort[j]][k];
			}
		}
	}
	_azimuthSort = azimuth_sort;
	std::vector<float> azm = RadarData::get_el_azList()[0];
	_azimuth = azm;
	std::sort(azm.begin(), azm.end());
	_sortedAzimuth = azm;
	_finalVelocity = vel_sort;
	_sortedVel = vel_sort;
	_rawVvSort = raw_vv_sort;

	if (_SubjectivityFlag == 1)
	{
		// 紧急处理方案：外部输入角度转下标操作
		ActualAzToSortAz();
		// 初始化参考速度
		MedianChangeBadVel();
	}
}

std::vector<std::vector<std::vector<float>>> VelocityDealiasing::Impl_PostProcess(
	const std::vector<std::vector<std::vector<float>>>& vel_result)
{
	std::vector<int> d_sort = ArgSort(_azimuthSort);
	auto final_result = DataResorted(vel_result, d_sort);
	return final_result;
}


std::vector<std::vector<std::vector<int>>> VelocityDealiasing::MakeVelVynqHv()
{
	// Initialize flag with 0
	std::vector<std::vector<std::vector<int>>> flag(_elnum, std::vector<std::vector<int>>(_aznum, std::vector<int>(_binnum, 0)));

	// Set values in flag where vhv is NaN to -3
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (_sortedVel[el][az][bin] == NanValue)
				{
					_vynq3D[el][az][bin] = NanValue;
					flag[el][az][bin] = -3;
					_rawVvSort[el][az][bin] = NanValue;
				}
			}
		}
	}

	// Return the tuple of vynq, vhv, and flag
	return flag;
}

std::vector<float> VelocityDealiasing::CaculateRadialParameter(const std::vector<std::vector<float>>& inRows)
{
	std::vector<float> vm2(_aznum);

	for (int i = 0; i < _aznum; ++i)
	{
		int valid_count = std::count_if(inRows[i].begin(), inRows[i].end(),
			[](short value) { return value != NanValue; });
		if (valid_count == 0)
		{
			vm2[i] = NanValue;
			continue;
		}
		float sum{};
		for (const auto& value : inRows[i])
		{
			sum += value == NanValue ? 0.0f : std::fabs(value);
		}
		vm2[i] = sum / valid_count;
	}

	return vm2;
}


std::vector<std::vector<float>> VelocityDealiasing::FlipudAzm(const std::vector<float>& arr, const std::vector<std::vector<float>>& vynq)
{
	// Reshape arr
	int rows = arr.size();
	int cols = 1;

	// Expand reshaped_azm
	std::vector<std::vector<float>> expanded_azm(rows, std::vector<float>(vynq[0].size()));
	for (int i = 0; i < rows; ++i)
	{
		std::vector<float> reshaped_azm(rows * cols);
		for (int j = 0; j < rows; ++j)
		{
			reshaped_azm[j] = arr[i];
		}
		expanded_azm[i] = reshaped_azm;
	}

	// Flip expanded_azm vertically
	std::reverse(expanded_azm.begin(), expanded_azm.end());


	return expanded_azm;
}

std::vector<std::pair<int, int>> VelocityDealiasing::ExtractContinuousOnesIndices(const std::vector<int>& list)
{
	int start_index = -1;
	int end_index = -1;
	std::vector<std::pair<int, int>> indices;

	for (int i = 0; i < list.size(); ++i)
	{
		if (list[i] == 0 && start_index == -1)
		{
			start_index = i;
		}
		else if (list[i] != 0 && start_index != -1)
		{
			end_index = i - 1;
			indices.emplace_back(start_index, end_index);
			start_index = -1;
		}
	}

	if (start_index != -1)
	{
		end_index = list.size() - 1;
		indices.emplace_back(start_index, end_index);
	}

	return indices;
}


std::vector<std::vector<float>> VelocityDealiasing::SelectGoodRadial(const std::vector<std::vector<float>>& inVel, float nyquist_velocity)
{

	std::vector<std::vector<float>> extracted_rows(_aznum, std::vector<float>(_binnum, NanValue));
	std::vector<int> orig_radial_valid_count;
	int sum_count = 0;
	for (const auto& row : inVel)
	{
		int count = std::count_if(row.begin(), row.end(), [](float value) { return value != NanValue; });
		sum_count += count;
		orig_radial_valid_count.push_back(count);
	}

	float average_valid_count = sum_count / _aznum;
	float threshold_low = SelectGoodRadial::alpha_low * average_valid_count;
	float threshold_high = SelectGoodRadial::alpha_high * average_valid_count;

	if (*std::min_element(orig_radial_valid_count.begin(), orig_radial_valid_count.end()) > threshold_high ||
		*std::max_element(orig_radial_valid_count.begin(), orig_radial_valid_count.end()) < threshold_low)
	{
		return inVel;
	}

	for (int i = 0; i < _aznum; ++i)
	{
		int count = 0;
		for (int j = 1; j < _binnum; ++j)
		{
			if (inVel[i][j] == NanValue)
			{
				continue;
			}
			if (std::fabs(inVel[i][j] - inVel[i][j - 1]) < 0.1 * nyquist_velocity)
			{
				++count;
			}
		}
		if (count > SelectGoodRadial::target_alpha_multiplier * average_valid_count)
		{
			extracted_rows[i] = inVel[i];
		}
	}

	return extracted_rows;
}

bool VelocityDealiasing::SecondSelectGoodRadial(const std::vector<std::vector<float>>& orig_vel, int indices)
{
	auto vel_second_radial1 = orig_vel[indices];
	std::vector<float> vel_second_radial;
	for (const auto& i : vel_second_radial1)
	{
		if (i != NanValue)
		{
			vel_second_radial.push_back(i);
		}
	}
	auto vel_second_radial_diff = CalculateAbsoluteDifferences(vel_second_radial);
	std::vector<float> result_list;
	std::vector<int> count_list;
	std::vector<std::pair<int, int>> Temp_Count;

	for (const auto& i : vel_second_radial_diff)
	{
		if (i > SelectGoodRadial::vel_diff)						/* 如果相邻两点的差值大于20，则将该标记为1*/
		{
			count_list.push_back(1);
		}
		else
		{
			count_list.push_back(0);
		}
	}
	//判断差值小于10的点的连续数量
	auto result = ExtractContinuousOnesIndices(count_list);
	if (result.size() > 0)
	{
		for (const auto& element : result)
		{
			if (element.second - element.first > SelectGoodRadial::vel_diff_2)
			{
				Temp_Count.push_back(element);
			}
		}
		for (const auto& i : Temp_Count)
		{
			int start_index = i.first + 1;
			int end_index = i.second + 1;

			if (start_index < vel_second_radial.size() && end_index <= vel_second_radial.size())
			{
				result_list.insert(result_list.end(), vel_second_radial.begin() + start_index, vel_second_radial.begin() + end_index);
			}
		}

		auto result_diff = CalculateAbsoluteDifferences(result_list);
		std::vector<int> diff_indices;
		for (int i = 0; i < result_diff.size(); i++)
		{
			if (result_diff[i] > SelectGoodRadial::vel_diff_3)
			{
				diff_indices.push_back(i);
			}
		}
		if (diff_indices.size() > 0)
		{
			for (const auto& current_index : diff_indices)
			{
				double forward_vel = CalculateNanMean(result_list, 0, current_index);
				double backward_vel = CalculateNanMean(result_list, current_index, result_list.size());
				if (std::fabs(forward_vel - backward_vel) > SelectGoodRadial::mean_diff)
				{
					return false;
				}
			}
			return true;
		}
		else
		{
			return true;
		}
	}
}

std::vector<int> VelocityDealiasing::PPI_SelectReferenceRadial(const std::vector<float>& vm2,
	const std::vector<std::vector<float>>& orig_vel)
{
	std::vector<int> valid_radials;
	std::vector<int> nonNanIndices;

	for (int i = 0; i < vm2.size(); ++i)
	{
		if (vm2[i] != NanValue)
		{
			nonNanIndices.push_back(i);
		}
	}

	if (nonNanIndices.size() > 0)
	{
		std::vector<float> valid_vm2;
		for (const auto& i : nonNanIndices)
		{
			valid_vm2.push_back(vm2[i]);
		}

		auto sorted_arr = ArgSort(valid_vm2); //对VM2的大小进行排序，并返回相应的径向排序

		auto min_indices = nonNanIndices[sorted_arr[0]];
		valid_radials.push_back(min_indices);


		std::vector<int> a;
		for (size_t i = 1; i < sorted_arr.size(); ++i)
		{
			int index1 = sorted_arr[i - 1];
			int index2 = sorted_arr[i];
			if (index1 < nonNanIndices.size() && index2 < nonNanIndices.size())
			{
				int diff = nonNanIndices[index2] - nonNanIndices[index1];
				a.push_back(diff);
			}
		}
		int indices_second;
		for (int i = 0; i < a.size(); i++)
		{
			if (std::abs(a[i]) > SelectGoodRadial::min_diff)
			{
				auto angle_diff = std::fabs(_sortedAzimuth[min_indices] - _sortedAzimuth[nonNanIndices[sorted_arr[i + 1]]]);
				float min_angle = (angle_diff <= 180) ? angle_diff : 360 - angle_diff;

				if (min_angle >= SelectGoodRadial::min_angle && SelectGoodRadial::max_angle <= 180)
				{
					indices_second = i + 1;
					auto next_min_indices = nonNanIndices[sorted_arr[indices_second]];
					if (SecondSelectGoodRadial(orig_vel, next_min_indices))
					{
						valid_radials.push_back(next_min_indices);
					}
					break;
				}
			}
		}

	}
	return valid_radials;
}



int VelocityDealiasing::SeedFilling(std::vector<std::vector<short>>& labelled, bool diag)
{

	std::vector<std::pair<int, int>> offsets;
	if (diag)
	{
		offsets =
		{
			{-1, -1}, {-1, 0}, {-1, 1}, {0, -1},
			{0, 1}, {1, -1}, {1, 0}, {1, 1}
		};
	}
	else
	{
		offsets = { {-1, 0}, {0, -1}, {0, 1}, {1, 0} };
	}

	short label = 1;

	for (int row = 0; row < _aznum; ++row)
	{
		for (int col = 0; col < _binnum; ++col)
		{
			/*跳过背景像素和已经标记过的特征像素.*/
			if (labelled[row][col] != -1)
			{
				continue;
			}
			/*标记当前位置和邻域内的特征像素.*/
			std::stack<std::pair<int, int>> current_indices;
			labelled[row][col] = label;
			auto neighbor_indices = GetNeighborIndices(row, col, offsets);
			for (const auto& neighbor_index : neighbor_indices)
			{
				if (labelled[neighbor_index.first][neighbor_index.second] == -1)
				{
					labelled[neighbor_index.first][neighbor_index.second] = label;
					current_indices.push(neighbor_index);
				}
			}
			while (!current_indices.empty())
			{
				//std::cout << "current index size: " << current_indices.size() << std::endl;
				std::pair<int, int> current_index = current_indices.top();
				current_indices.pop();
				labelled[current_index.first][current_index.second] = label;
				for (const auto& neighbor_index : GetNeighborIndices(current_index.first, current_index.second, offsets))
				{
					if (labelled[neighbor_index.first][neighbor_index.second] == -1)
					{
						labelled[neighbor_index.first][neighbor_index.second] = label;
						current_indices.push(neighbor_index);
					}
				}
			}
			label++;
		}
	}
	return label - 1;
}


std::vector<std::pair<int, int>> VelocityDealiasing::GetNeighborIndices(int row, int col, const std::vector<std::pair<int, int>>& offsets)
{
	std::vector<std::pair<int, int>> neighbors;

	for (const auto& offset : offsets)
	{
		int x = row + offset.first;
		int y = col + offset.second;

		if (x < 0)
		{
			x = (x + _aznum) % _aznum;
		}
		else
		{
			x = x % _aznum;
		}

		if (0 <= y && y < _binnum)
		{
			neighbors.emplace_back(x, y);
		}
	}

	return neighbors;
}



void VelocityDealiasing::AzimuthUnFold(int elindex, int current_pos, int pos_good, const std::vector<std::vector<float>>& vel,
	std::vector<std::vector<float>>& final_velocity, std::vector<std::vector<int>>& final_flag)
{
	auto myvel = vel[current_pos];
	auto myflag = final_flag[current_pos];

	for (int bin = 0; bin < _binnum; bin++)
	{
		auto current_vel = vel[current_pos][bin];
		if (final_flag[current_pos][bin])
			continue;
		auto reference_vel = final_velocity[pos_good][bin];
		auto reference_flag = final_flag[pos_good][bin];
		if (reference_flag <= 0)
			continue;

		auto decision = MakeDecision(reference_vel, current_vel, _nyquistVelocity[elindex], ReferenceRadial::alpha_1);
		if (decision == 1)
		{
			final_velocity[current_pos][bin] = current_vel;
			final_flag[current_pos][bin] = 1;
		}
		else if (decision == 2)
		{
			auto vtrue = UnFolding(reference_vel, current_vel, _nyquistVelocity[elindex]);
			if (std::abs(vtrue - reference_vel) < ReferenceRadial::alpha_2 * _nyquistVelocity[elindex])
			{
				final_velocity[current_pos][bin] = vtrue;
				final_flag[current_pos][bin] = 2;
			}
		}
	}
}


float VelocityDealiasing::UnFolding(float ref_vel, float current_vel, float vnyqVmax)
{
	std::vector<float> voff;
	for (int Vn = -_VmaxVn; Vn <= _VmaxVn; Vn++)
	{
		voff.push_back(current_vel - 2.0 * Vn * vnyqVmax);
	}

	auto pos = std::min_element(voff.begin(), voff.end(), [ref_vel](float a, float b) {
		return std::fabs(a - ref_vel) < std::fabs(b - ref_vel);
		});
	return *pos;
}

int VelocityDealiasing::MakeDecision(float velocity_reference, float velocity_to_check, float vnyq, float alpha)
{
	// Check if either velocity is NaN
	if (velocity_to_check == NanValue || velocity_reference == NanValue)
	{
		return (velocity_to_check == NanValue ? -3 : 0);
	}
	// Check if is_good_velocity condition is met and signs are the same
	int indicator_one;
	if (velocity_reference > 0)
	{
		indicator_one = 1;
	}
	else if (velocity_reference == 0)
	{
		indicator_one = 0;
	}
	else
	{
		indicator_one = -1;
	}

	int indicator_two;
	if (velocity_to_check > 0)
	{
		indicator_two = 1;
	}
	else if (velocity_to_check == 0)
	{
		indicator_two = 0;
	}
	else
	{
		indicator_two = -1;
	}


	if (std::fabs(velocity_to_check - velocity_reference) < alpha * vnyq and indicator_one == indicator_two)
	{
		return 1;
	}

	return 2;
}


void VelocityDealiasing::ReferenceRaidalUnFold(
	const std::vector<std::vector<int>>& valid_radial_list,
	const std::vector<std::vector<std::vector<int>>>& new_flag)
{

	std::vector<std::vector<int>> good_radial_list_all(_elnum);

#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		const auto& vel = _finalVelocity[el];
		const auto& valid_radial = valid_radial_list[el];

		//此vector表示boolean，1代表true，0代码false
		std::vector<std::vector<int>> good_point_mask_all;
		std::vector<float> ref_radial_vel_all;

		std::vector<int> valid_radial_list_tmp;

		if (valid_radial.size() == 0)
			continue;
		for (const auto& radial : valid_radial)
		{
			//此vector表示boolean，1代表true，0代码false
			std::vector<int> good_point_mask(_binnum, 0);
			for (int i = 0; i < _binnum; ++i)
			{
				if (std::fabs(vel[radial][i]) < ReferenceRadial::vel_threshold)
				{
					good_point_mask[i] = 1;
				}
			}

			// Store results
			good_point_mask_all.push_back(good_point_mask);

			float ref_radial_vel = 0.0;
			// Calculate ref_radial_vel using good_point_mask
			int valid_count = 0;
			for (int i = 0; i < _binnum; ++i)
			{
				if (good_point_mask[i] == 1)
				{
					ref_radial_vel += vel[radial][i];
					valid_count++;
				}
			}

			// Calculate mean ref_radial_vel
			if (valid_count > 0)
			{
				ref_radial_vel /= valid_count;
			}

			ref_radial_vel_all.push_back(ref_radial_vel);
			valid_radial_list_tmp.push_back(radial);
		}

		// add 紧急处理方案
		if (_Subjectivity_Elindex.size() != 0 and _SubjectivityFlag == 1)
		{
			auto iter = find(_Subjectivity_Elindex.begin(), _Subjectivity_Elindex.end(), el);
			if (iter != _Subjectivity_Elindex.end()) {
				ref_radial_vel_all.clear();
				valid_radial_list_tmp.clear();
				good_point_mask_all.clear();
				ref_radial_vel_all = _SubjectivityRef[el];
				valid_radial_list_tmp = _SubjectivityAz[el];
				good_point_mask_all = _good_point_mask[el];
			}
		}



		auto final_flag = new_flag[el];

		if (valid_radial_list_tmp.size() > 0)
		{
			_processFlag[el] = 1;
			auto& final_velocity = _finalVelocity[el];
			for (int nn = 0; nn < valid_radial_list_tmp.size(); ++nn)
			{
				auto pos_good = valid_radial_list_tmp[nn];
				auto myvel = vel[pos_good];
				auto myflag = final_flag[pos_good];
				for (int bin = 0; bin < _binnum; ++bin)
				{
					// 当前点未被处理掉并且他是满足条件的
					if (myflag[bin] == 0 and good_point_mask_all[nn][bin] == 1)
					{
						auto current_vel = myvel[bin];
						auto reference_vel = ref_radial_vel_all[nn];
						auto decision = MakeDecision(reference_vel, current_vel, _nyquistVelocity[el], ReferenceRadial::alpha_1);
						if (decision == 1)
						{
							final_velocity[pos_good][bin] = current_vel;
							final_flag[pos_good][bin] = 1;
						}
						else if (decision == 2)
						{
							auto vtrue = UnFolding(reference_vel, current_vel, _nyquistVelocity[el]);
							if (std::abs(vtrue - reference_vel) < ReferenceRadial::alpha_2 * _nyquistVelocity[el])
							{
								final_velocity[pos_good][bin] = vtrue;
								final_flag[pos_good][bin] = 2;
							}
						}
					}
				}
				/*新的左边的径向*/
				int pos_good_before = (pos_good - 1 + _aznum) % _aznum;
				/*新的右边的径向*/
				int pos_good_after = (pos_good + 1) % _aznum;
				/*对左边的径向进行处理*/
				AzimuthUnFold(el, pos_good_before, pos_good, vel, final_velocity, final_flag);
				/*对右边的径向进行处理*/
				AzimuthUnFold(el, pos_good_after, pos_good, vel, final_velocity, final_flag);
			}
		}
		_finalFlag[el] = final_flag;
		_radialInformation[el] = valid_radial_list_tmp;
	}
}


void VelocityDealiasing::ReferenceRaidalUnFold(const std::vector<std::vector<std::vector<float>>>& raw_vv_sort,
	const std::vector<std::vector<int>>& valid_radial_list,
	const std::vector<std::vector<std::vector<int>>>& new_flag)
{

	std::vector<std::vector<int>> good_radial_list_all(_elnum);

#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		const auto& vel = _finalVelocity[el];
		const auto& vv = raw_vv_sort[el];
		const auto& valid_radial = valid_radial_list[el];

		//此vector表示boolean，1代表true，0代码false
		std::vector<std::vector<int>> good_point_mask_all;
		std::vector<float> ref_radial_vel_all;

		std::vector<int> valid_radial_list_tmp;

		if (valid_radial.size() == 0)
			continue;
		for (const auto& radial : valid_radial)
		{
			std::vector<float> diff_vv_hv(_binnum);
			std::transform(vv[radial].begin(), vv[radial].end(),
				vel[radial].begin(), diff_vv_hv.begin(),
				[](float a, float b) {
					if (a != NanValue and b != NanValue)
					{
						return std::fabs(a - b);
					}
					else
					{
						return NanValue;
					}
				});

			//此vector表示boolean，1代表true，0代码false
			std::vector<int> good_point_mask(_binnum, 0);

			// Calculate good_point_mask based on the conditions
			for (int i = 0; i < _binnum; ++i)
			{
				if (diff_vv_hv[i] < ReferenceRadial::vel_diff_threshold && std::fabs(vv[radial][i]) < ReferenceRadial::vv_threshold && std::fabs(vel[radial][i]) < ReferenceRadial::vel_threshold)
				{
					good_point_mask[i] = 1;
				}
			}

			// Store results
			good_point_mask_all.push_back(good_point_mask);

			float ref_radial_vel = 0.0;
			// Calculate ref_radial_vel using good_point_mask
			int valid_count = 0;
			for (int i = 0; i < _binnum; ++i)
			{
				if (good_point_mask[i] == 1)
				{
					ref_radial_vel += vel[radial][i];
					valid_count++;
				}
			}

			// Calculate mean ref_radial_vel
			if (valid_count > 0)
			{
				ref_radial_vel /= valid_count;
			}

			ref_radial_vel_all.push_back(ref_radial_vel);
			valid_radial_list_tmp.push_back(radial);
		}

		// add 紧急处理方案
		if (_Subjectivity_Elindex.size() != 0 and _SubjectivityFlag == 1)
		{
			auto iter = find(_Subjectivity_Elindex.begin(), _Subjectivity_Elindex.end(), el);
			if (iter != _Subjectivity_Elindex.end()) {
				ref_radial_vel_all.clear();
				valid_radial_list_tmp.clear();
				good_point_mask_all.clear();
				ref_radial_vel_all = _SubjectivityRef[el];
				valid_radial_list_tmp = _SubjectivityAz[el];
				good_point_mask_all = _good_point_mask[el];
			}
		}



		auto final_flag = new_flag[el];

		if (valid_radial_list_tmp.size() > 0)
		{
			_processFlag[el] = 1;
			auto& final_velocity = _finalVelocity[el];
			for (int nn = 0; nn < valid_radial_list_tmp.size(); ++nn)
			{
				auto pos_good = valid_radial_list_tmp[nn];
				auto myvel = vel[pos_good];
				auto myflag = final_flag[pos_good];
				for (int bin = 0; bin < _binnum; ++bin)
				{
					// 当前点未被处理掉并且他是满足条件的
					if (myflag[bin] == 0 and good_point_mask_all[nn][bin] == 1)
					{
						auto current_vel = myvel[bin];
						auto reference_vel = ref_radial_vel_all[nn];
						auto decision = MakeDecision(reference_vel, current_vel, _nyquistVelocity[el], ReferenceRadial::alpha_1);
						if (decision == 1)
						{
							final_velocity[pos_good][bin] = current_vel;
							final_flag[pos_good][bin] = 1;
						}
						else if (decision == 2)
						{
							auto vtrue = UnFolding(reference_vel, current_vel, _nyquistVelocity[el]);
							if (std::abs(vtrue - reference_vel) < ReferenceRadial::alpha_2 * _nyquistVelocity[el])
							{
								final_velocity[pos_good][bin] = vtrue;
								final_flag[pos_good][bin] = 2;
							}
						}
					}
				}
				/*新的左边的径向*/
				int pos_good_before = (pos_good - 1 + _aznum) % _aznum;
				/*新的右边的径向*/
				int pos_good_after = (pos_good + 1) % _aznum;
				/*对左边的径向进行处理*/
				AzimuthUnFold(el, pos_good_before, pos_good, vel, final_velocity, final_flag);
				/*对右边的径向进行处理*/
				AzimuthUnFold(el, pos_good_after, pos_good, vel, final_velocity, final_flag);
			}
		}
		_finalFlag[el] = final_flag;
		_radialInformation[el] = valid_radial_list_tmp;
	}
}


void VelocityDealiasing::FisrtDealiasing(const std::vector<std::vector<int>>& valid_radial_list)
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		if (_processFlag[el] == 0)
			continue;
		auto& final_vel = _finalVelocity[el];
		auto& final_flag = _finalFlag[el];
		const auto& valid_radial = valid_radial_list[el];
		auto nyquist_velocity = _vynq3D[el];

		if (valid_radial.size() != 0)
		{
			for (int mypass = 0; mypass < 2; mypass++)
			{
				auto azi_start_pos = valid_radial[0];
				if (mypass == 1)
				{
					std::reverse(final_vel.begin(), final_vel.end());
					std::reverse(final_flag.begin(), final_flag.end());
					std::reverse(nyquist_velocity.begin(), nyquist_velocity.end());
					azi_start_pos = _aznum - azi_start_pos - 1;
				}
				for (int nbeam = azi_start_pos; nbeam < azi_start_pos + _aznum / 2; ++nbeam)
				{
					auto select_beam = nbeam + 1;
					select_beam = select_beam >= _aznum ? select_beam - _aznum : select_beam;
					for (int bin = 0; bin < _binnum; ++bin)
					{
						auto select_flag = final_flag[select_beam][bin];
						if (select_flag == 0)
						{
							float select_vel = final_vel[select_beam][bin];
							int st_pos = bin - FirstDealiase::bin_window < 0 ? 0 : bin - FirstDealiase::bin_window;
							std::vector<float> select_preprocess_data{};
							//if (bin != 0)
							{
								for (int j = 1; j < 1 + FirstDealiase::az_window; j++)
								{
									int na1 = nbeam - j;
									if (na1 < 0)
									{
										na1 += _aznum;
									}
									else if (na1 >= _aznum)
									{
										na1 -= _aznum;
									}

									for (int i = st_pos; i < bin - 1; ++i)
									{
										int final_flag_value = final_flag[na1][i];
										if (final_flag_value > 0)
										{
											float select_preprocess_value = final_vel[na1][i];
											select_preprocess_data.emplace_back(select_preprocess_value);
										}
									}
								}
								//std::cout << "size: " << select_preprocess_data.size() <<std::endl;
								if (select_preprocess_data.size() > FirstDealiase::target_size)
								{
									float vref = CalculateMedian(select_preprocess_data);
									float dv1 = std::fabs(select_vel - vref);
									if (dv1 < FirstDealiase::alpha * nyquist_velocity[select_beam][bin])
									{
										final_vel[select_beam][bin] = select_vel;
										final_flag[select_beam][bin] = 1;
									}
									else
									{
										auto vk_unfld = UnFolding(vref, select_vel, nyquist_velocity[select_beam][bin]);
										float dvk = std::fabs(vk_unfld - vref);
										if (dvk < FirstDealiase::alpha * nyquist_velocity[select_beam][bin])
										{
											final_vel[select_beam][bin] = vk_unfld;
											final_flag[select_beam][bin] = 2;
										}
										else
										{
											final_vel[select_beam][bin] = select_vel;
											final_flag[select_beam][bin] = -1;
										}
									}
								}
							}
						}
					}
				}
			}
			std::reverse(final_vel.begin(), final_vel.end());
			std::reverse(final_flag.begin(), final_flag.end());
		}
	}
}

void VelocityDealiasing::CorrectVelocity_AwayFromRadar()
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		//传引用，直接修改原始数组
		auto& final_vel = _finalVelocity[el];
		auto& final_flag = _finalFlag[el];
		auto nyquist_velocity = _vynq3D[el];

		if (_processFlag[el] == 0)
			continue;
		std::vector<float> temp_reference(3, NanValue);
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (final_flag[az][bin] == 0 or final_flag[az][bin] == -1)
				{
					float current_vel = final_vel[az][bin];
					float vnyq_value = nyquist_velocity[az][bin];
					std::vector<float> select_preprocess_data{};
					int st_pos = bin - CorrectVelAway::bin_window < 0 ? 0 : bin - CorrectVelAway::bin_window;

					if (bin != 0)
					{
						for (int j = -CorrectVelAway::az_window / 2; j < CorrectVelAway::az_window / 2; j++)
						{
							int na1 = az + j;
							if (na1 < 0)
							{
								na1 += _aznum;
							}
							else if (na1 >= _aznum)
							{
								na1 -= _aznum;
							}
							for (int i = st_pos; i < bin - 1; ++i)
							{
								int final_flag_value = final_flag[na1][i];
								if (final_flag_value > 0)
								{
									float select_preprocess_value = final_vel[na1][i];
									select_preprocess_data.push_back(select_preprocess_value);
								}
							}
						}
						if (select_preprocess_data.size() > CorrectVelAway::target_size)
						{
							float reference_vel = CalculateMedian(select_preprocess_data);
							temp_reference[0] = reference_vel;
							temp_reference[1] = bin;
							temp_reference[2] = az;
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, CorrectVelAway::alpha);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < CorrectVelAway::alpha * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = current_vel;
									final_flag[az][bin] = -1;
								}
							}
						}
						else if (std::abs(temp_reference[1] - bin) < CorrectVelAway::target_size and az == temp_reference[2])
						{
							float reference_vel = temp_reference[0];
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, CorrectVelAway::alpha);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < CorrectVelAway::alpha * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = current_vel;
									final_flag[az][bin] = -1;
								}
							}
						}
					}
				}
			}
		}
	}

}


void VelocityDealiasing::CorrectVelocity_TowardsRadar()
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		//传引用，直接修改原始数组
		auto& final_vel = _finalVelocity[el];
		auto& final_flag = _finalFlag[el];
		auto nyquist_velocity = _vynq3D[el];


		if (_processFlag[el] == 0)
			continue;
		for (auto& row : final_vel)
		{
			std::reverse(row.begin(), row.end());
		}
		for (auto& row : final_flag)
		{
			std::reverse(row.begin(), row.end());
		}
		for (auto& row : nyquist_velocity)
		{
			std::reverse(row.begin(), row.end());
		}

		std::vector<float> temp_reference(3, NanValue);
		for (int az = 0; az < _aznum; az++)
		{
			//for (int bin = 0; bin < _binnum; bin++)
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (final_flag[az][bin] == 0 or final_flag[az][bin] == -1)
				{
					float current_vel = final_vel[az][bin];
					float vnyq_value = nyquist_velocity[az][bin];
					std::vector<float> select_preprocess_data{};

					int st_pos = bin - CorrectVelTowards::bin_window < 0 ? 0 : bin - CorrectVelTowards::bin_window;

					if (bin != 0)
					{
						for (int j = -CorrectVelTowards::az_window / 2; j < CorrectVelTowards::az_window / 2; j++)
						{
							int na1 = az + j;
							if (na1 < 0)
							{
								na1 += _aznum;
							}
							else if (na1 >= _aznum)
							{
								na1 -= _aznum;
							}
							for (int i = st_pos; i < bin - 1; ++i)
							{
								int final_flag_value = final_flag[na1][i];
								if (final_flag_value > 0)
								{
									float select_preprocess_value = final_vel[na1][i];
									select_preprocess_data.push_back(select_preprocess_value);
								}
							}
						}
						if (select_preprocess_data.size() > CorrectVelTowards::target_size)
						{
							float reference_vel = CalculateMedian(select_preprocess_data);
							temp_reference[0] = reference_vel;
							temp_reference[1] = bin;
							temp_reference[2] = az;
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, CorrectVelTowards::alpha);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < CorrectVelTowards::alpha * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = current_vel;
									final_flag[az][bin] = -1;
								}
							}
						}
						else if (std::abs(temp_reference[1] - bin) < CorrectVelTowards::target_size and az == temp_reference[2])
						{
							float reference_vel = temp_reference[0];
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, CorrectVelTowards::alpha);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < CorrectVelTowards::alpha * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = current_vel;
									final_flag[az][bin] = -1;
								}
							}
						}
					}

				}
			}
		}
		for (auto& row : final_vel)
		{
			std::reverse(row.begin(), row.end());
		}
		for (auto& row : final_flag)
		{
			std::reverse(row.begin(), row.end());
		}
	}
}


void VelocityDealiasing::CorrectVelocity_CounterClockWise()
{

#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{

		//传引用，直接修改原始数组
		auto& final_vel = _finalVelocity[el];
		auto& final_flag = _finalFlag[el];
		auto nyquist_velocity = _vynq3D[el];

		if (_processFlag[el] == 0)
			continue;
		std::reverse(final_vel.begin(), final_vel.end());
		std::reverse(final_flag.begin(), final_flag.end());
		std::reverse(nyquist_velocity.begin(), nyquist_velocity.end());
		std::vector<float> temp_reference(3, NanValue);
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (final_flag[az][bin] == 0 or final_flag[az][bin] == -1)
				{
					float current_vel = final_vel[az][bin];
					float vnyq_value = nyquist_velocity[az][bin];
					std::vector<float> select_preprocess_data{};
					int st_pos = bin - CorrectVelCounter::bin_window < 0 ? 0 : bin - CorrectVelCounter::bin_window;
					//int ed_pos = bin + correct_vel_counter_bin_window >= _binnum ? _binnum :bin + correct_vel_counter_bin_window;

					if (bin != 0)
					{
						for (int j = -CorrectVelCounter::az_window / 2; j < CorrectVelCounter::az_window / 2; j++)
						{
							int na1 = az + j;
							if (na1 < 0)
							{
								na1 += _aznum;
							}
							else if (na1 >= _aznum)
							{
								na1 -= _aznum;
							}
							for (int i = st_pos; i < bin - 1; ++i)
							{
								int final_flag_value = final_flag[na1][i];
								if (final_flag_value > 0)
								{
									float select_preprocess_value = final_vel[na1][i];
									select_preprocess_data.push_back(select_preprocess_value);
								}
							}
						}
						if (select_preprocess_data.size() > CorrectVelCounter::target_size)
						{
							float reference_vel = CalculateMedian(select_preprocess_data);
							temp_reference[0] = reference_vel;
							temp_reference[1] = bin;
							temp_reference[2] = az;
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, CorrectVelCounter::alpha);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < CorrectVelCounter::alpha * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = current_vel;
									final_flag[az][bin] = -1;
								}
							}
						}
						else if (std::abs(temp_reference[1] - bin) < CorrectVelCounter::target_size and az == temp_reference[2])
						{
							float reference_vel = temp_reference[0];
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, CorrectVelCounter::alpha);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < CorrectVelCounter::alpha * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = current_vel;
									final_flag[az][bin] = -1;
								}
							}
						}

					}

				}
			}
		}
		std::reverse(final_vel.begin(), final_vel.end());
		std::reverse(final_flag.begin(), final_flag.end());
	}
}

void VelocityDealiasing::HandleIsolatedEchoes()
{
	int distance_one_A = _first_layer_limits[0];
	int distance_one_B = _first_layer_limits[1];
	int distance_one_C = _first_layer_limits[2];
	int distance_two_A = _second_layer_limits[0];
	int distance_two_B = _second_layer_limits[1];
	int distance_two_C = _second_layer_limits[2];
	int distance_two_D = _second_layer_limits[3];
	int distance_third_A = _third_layer_limits[0];
	int distance_third_B = _third_layer_limits[1];
	int distance_third_C = _third_layer_limits[2];
	int distance_third_D = _third_layer_limits[3];
	int distance_forth_A = _forth_layer_limits[0];
	int distance_forth_B = _forth_layer_limits[1];
	int distance_forth_C = _forth_layer_limits[2];

	std::vector<float>& elList = RadarData::get_cite_elList();
	const float PI_OVER_180 = M_PI / 180;

	// 预计算三角函数值
	std::vector<std::vector<float>> cos_ele_az(_elnum, std::vector<float>(_aznum));
	std::vector<std::vector<float>> sin_ele_az(_elnum, std::vector<float>(_aznum));
#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		float ele = elList[el];
		float cos_ele = std::cos(ele * PI_OVER_180);
		for (int az = 0; az < _aznum; ++az)
		{
			cos_ele_az[el][az] = cos_ele * std::cos(_sortedAzimuth[az] * PI_OVER_180);
			sin_ele_az[el][az] = cos_ele * std::sin(_sortedAzimuth[az] * PI_OVER_180);
		}
	}

	const int binWindowHalf = Isolate::bin_window * 0.5f;
	const int azWindowHalf = Isolate::az_window * 0.5f;

	const int binWindowHalf_2 = Isolate::bin_window_2 * 0.5f;
	const int azWindowHalf_2 = Isolate::az_window_2 * 0.5f;
#pragma omp parallel
	{
		// 线程私有变量
		std::vector<float> valid_x;
		std::vector<float> valid_y;
		std::vector<std::pair<int, int>> valid_x_indices;
		std::vector<float> distance;
		std::vector<float> valid_yy;
		std::vector<std::pair<int, int>> selected_valid_yy_indices;
		std::vector<float> vel_ref_vec;

		// 关键修复：每个线程独立初始化select_preprocess_data
		std::vector<std::vector<float>> select_preprocess_data;
		//#pragma omp parallel for private(valid_x, valid_y, valid_x_indices, distance, valid_yy, selected_valid_yy_indices, vel_ref_vec, select_preprocess_data)
#pragma omp for schedule(dynamic)
		for (int el = 0; el < _elnum; ++el)
		{
			if (_processFlag[el] == 0)
				continue;
			// 确保select_preprocess_data在每个线程中正确初始化
			if (select_preprocess_data.empty()) {
				select_preprocess_data.resize(_aznum, std::vector<float>(_binnum, NanValue));
			}
			auto& final_vel = _finalVelocity[el];
			auto& final_flag = _finalFlag[el];
			auto nyquist_velocity = _vynq3D[el];
			float ele = elList[el];

			valid_x.clear();
			valid_y.clear();
			valid_x_indices.clear();

			// Fill tmp_x and tmp_y with calculations
			for (int i = 0; i < _aznum; ++i)
			{
				for (int j = 0; j < _binnum; ++j)
				{
					if (final_flag[i][j] > 0)
					{
						valid_x.push_back(_radarRange[j] * sin_ele_az[el][i]);
						valid_y.push_back(_radarRange[j] * cos_ele_az[el][i]);
						valid_x_indices.emplace_back(i, j);
					}
				}
			}

			// 第一个参考雷达
			auto azi_begin_pos = _radialInformation[el][0];
			for (int az = azi_begin_pos; az < azi_begin_pos + _aznum; az += Isolate::az_step)
			{
				int cur_az = az >= _aznum ? az - _aznum : az;
				for (int bin = 0; bin < _binnum; bin += Isolate::bin_step)
				{
					if (!(final_flag[cur_az][bin] == 0))
						continue;

					int st_pos = bin - binWindowHalf < 0 ? 0 : bin - binWindowHalf;
					int end_pos = bin + binWindowHalf >= _binnum ? _binnum : bin + binWindowHalf;

					int sum = 0;

					for (int j = -azWindowHalf; j < azWindowHalf; j++)
					{
						int na1 = cur_az + j;
						if (na1 < 0)
						{
							na1 += _aznum;
						}
						else if (na1 >= _aznum)
						{
							na1 -= _aznum;
						}

						for (int col = st_pos; col < end_pos - 1; ++col)
						{
							select_preprocess_data[na1][col] = final_vel[na1][col];
							if (select_preprocess_data[na1][col] != NanValue)
							{
								if (final_flag[na1][col] == 0)
								{
									sum += 1;
								}
							}
						}
					}

					if (sum == 0)
						continue;

					distance.clear();
					valid_yy.clear();
					selected_valid_yy_indices.clear();
					auto current_x = _radarRange[bin] * sin_ele_az[el][cur_az];
					auto current_y = _radarRange[bin] * cos_ele_az[el][cur_az];

					for (int i = 0; i < valid_y.size(); ++i)
					{
						float dist = ((valid_y[i] - current_y) * (valid_y[i] - current_y) + (valid_x[i] - current_x) * (valid_x[i] - current_x));
						//float dist = std::sqrt((valid_y[i] - current_y) * (valid_y[i] - current_y) + (valid_x[i] - current_x) * (valid_x[i] - current_x));
						if (dist < _validDistance * _validDistance)
						{
							distance.push_back(std::sqrt(dist));
							valid_yy.emplace_back(valid_y[i]);
							selected_valid_yy_indices.emplace_back(valid_x_indices[i]);
						}
					}

					auto soreted_indices = ArgSort(distance);

					int flag_find = 0;
					float referrnce_point_process_point;
					float velref = 0.0f;

					for (int k = 0; k < soreted_indices.size(); k += Isolate::search_step)
					{
						flag_find = 0;
						int closest_index = soreted_indices[k];
						auto distance_control = distance[closest_index];
						auto nbeam_close1 = valid_yy[closest_index];
						if (nbeam_close1 == 0.0f)
							continue;

						auto xx = selected_valid_yy_indices[closest_index];
						int az_close = xx.first;
						int bin_close = xx.second;

						referrnce_point_process_point = std::fabs(_sortedAzimuth[az_close] - _sortedAzimuth[cur_az]);
						referrnce_point_process_point = referrnce_point_process_point > 180 ? 360 - referrnce_point_process_point : referrnce_point_process_point;
						if (referrnce_point_process_point > _maxAngle)
							continue;
						float vel_point_distance = (current_x * current_x + current_y * current_y);
						//float vel_point_distance = std::sqrt(current_x * current_x + current_y * current_y);

						if (vel_point_distance < distance_one_A * distance_one_A && referrnce_point_process_point < distance_one_B && distance_control < distance_one_C)
						{
							vel_ref_vec.clear();
							int st_pos = bin_close - binWindowHalf_2 < 0 ? 0 : bin_close - binWindowHalf_2;
							int end_pos = bin_close + binWindowHalf_2 >= _binnum ? _binnum : bin_close + binWindowHalf_2;
							if (bin != 0)
							{
								for (int j = -azWindowHalf_2; j < azWindowHalf_2; j++)
								{
									int na1 = az_close + j;
									if (na1 < 0)
									{
										na1 += _aznum;
									}
									else if (na1 >= _aznum)
									{
										na1 -= _aznum;
									}
									for (int col = st_pos; col < end_pos - 1; ++col)
									{
										int final_flag_value = final_flag[na1][col];
										if (final_flag_value > 0)
										{
											float select_preprocess_value = final_vel[na1][col];
											vel_ref_vec.push_back(select_preprocess_value);
										}
									}
								}
							}
							if (vel_ref_vec.size() <= Isolate::target_size)
								continue;
							flag_find = 1;
							velref = CalculateMedian(vel_ref_vec);
							break;
						}
						else if (vel_point_distance >= distance_two_A * distance_two_A && vel_point_distance < distance_two_B * distance_two_B && referrnce_point_process_point < distance_two_C && distance_control < distance_two_D)
						{
							vel_ref_vec.clear();
							int st_pos = bin_close - binWindowHalf_2 < 0 ? 0 : bin_close - binWindowHalf_2;
							int end_pos = bin_close + binWindowHalf_2 >= _binnum ? _binnum : bin_close + binWindowHalf_2;
							if (bin != 0)
							{
								for (int j = -azWindowHalf_2; j < azWindowHalf_2; j++)
								{
									int na1 = az_close + j;
									if (na1 < 0)
									{
										na1 += _aznum;
									}
									else if (na1 >= _aznum)
									{
										na1 -= _aznum;
									}
									for (int col = st_pos; col < end_pos - 1; ++col)
									{
										int final_flag_value = final_flag[na1][col];
										if (final_flag_value > 0)
										{
											float select_preprocess_value = final_vel[na1][col];
											vel_ref_vec.push_back(select_preprocess_value);
										}
									}
								}
							}
							if (vel_ref_vec.size() <= Isolate::target_size)
								continue;
							flag_find = 1;
							velref = CalculateMedian(vel_ref_vec);
							break;
						}
						else if (vel_point_distance >= distance_third_A * distance_third_A && vel_point_distance < distance_third_B * distance_third_B && referrnce_point_process_point < distance_third_C && distance_control < distance_third_D)
						{
							vel_ref_vec.clear();
							int st_pos = bin_close - binWindowHalf_2 < 0 ? 0 : bin_close - binWindowHalf_2;
							int end_pos = bin_close + binWindowHalf_2 >= _binnum ? _binnum : bin_close + binWindowHalf_2;
							if (bin != 0)
							{
								for (int j = -azWindowHalf_2; j < azWindowHalf_2; j++)
								{
									int na1 = az_close + j;
									if (na1 < 0)
									{
										na1 += _aznum;
									}
									else if (na1 >= _aznum)
									{
										na1 -= _aznum;
									}
									for (int col = st_pos; col < end_pos - 1; ++col)
									{
										int final_flag_value = final_flag[na1][col];
										if (final_flag_value > 0)
										{
											float select_preprocess_value = final_vel[na1][col];
											vel_ref_vec.push_back(select_preprocess_value);
										}
									}
								}
							}
							if (vel_ref_vec.size() <= Isolate::target_size)
								continue;
							flag_find = 1;
							velref = CalculateMedian(vel_ref_vec);
							break;
						}
						else if (vel_point_distance >= distance_forth_A * distance_forth_A && referrnce_point_process_point < distance_forth_B && distance_control < distance_forth_C)
						{
							vel_ref_vec.clear();
							int st_pos = bin_close - binWindowHalf_2 < 0 ? 0 : bin_close - binWindowHalf_2;
							int end_pos = bin_close + binWindowHalf_2 >= _binnum ? _binnum : bin_close + binWindowHalf_2;
							if (bin != 0)
							{
								for (int j = -azWindowHalf_2; j < azWindowHalf_2; j++)
								{
									int na1 = az_close + j;
									if (na1 < 0)
									{
										na1 += _aznum;
									}
									else if (na1 >= _aznum)
									{
										na1 -= _aznum;
									}
									for (int col = st_pos; col < end_pos - 1; ++col)
									{
										int final_flag_value = final_flag[na1][col];
										if (final_flag_value > 0)
										{
											float select_preprocess_value = final_vel[na1][col];
											vel_ref_vec.push_back(select_preprocess_value);
										}
									}
								}
							}
							if (vel_ref_vec.size() <= Isolate::target_size)
								continue;
							flag_find = 1;
							velref = CalculateMedian(vel_ref_vec);
							break;
						}
					}

					if (flag_find != 0)
					{
						for (int j = -azWindowHalf; j < azWindowHalf; j++)
						{
							int na1 = cur_az + j;
							if (na1 < 0)
							{
								na1 += _aznum;
							}
							else if (na1 >= _aznum)
							{
								na1 -= _aznum;
							}

							for (int col = st_pos; col < end_pos; ++col)
							{
								if (final_flag[na1][col] == 0 /*or final_flag[na1][col] == -1*/)
								{
									float vnyq_value = nyquist_velocity[na1][col];
									auto current_vel = select_preprocess_data[na1][col];
									auto diff_angle_radial = referrnce_point_process_point;
									float alpha;
									if (diff_angle_radial < _angle_radial_diff_low)
									{
										alpha = _alpha_1;
									}
									else if (diff_angle_radial < _angle_radial_diff_high)
									{
										alpha = _alpha_2;
									}
									else
									{
										alpha = _alpha_3;
									}

									auto decision = MakeDecision(velref, current_vel, vnyq_value, alpha);
									if (decision == 1)
									{
										final_vel[na1][col] = current_vel;
										final_flag[na1][col] = 1;
										valid_x.push_back(_radarRange[col] * sin_ele_az[el][na1]);
										valid_y.push_back(_radarRange[col] * cos_ele_az[el][na1]);
										valid_x_indices.emplace_back(na1, col);
									}
									else if (decision == 2)
									{
										auto vtrue = UnFolding(velref, current_vel, vnyq_value);
										if (std::fabs(vtrue - velref) < alpha * vnyq_value)
										{
											final_vel[na1][col] = vtrue;
											final_flag[na1][col] = 2;
											valid_x.push_back(_radarRange[col] * sin_ele_az[el][na1]);
											valid_y.push_back(_radarRange[col] * cos_ele_az[el][na1]);
											valid_x_indices.emplace_back(na1, col);
										}
										else
										{
											final_vel[na1][col] = current_vel;
											final_flag[na1][col] = -1;
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
}


void VelocityDealiasing::HandleIsolatedEchoes_old()
{
	int distance_one_A = _first_layer_limits[0];
	int distance_one_B = _first_layer_limits[1];
	int distance_one_C = _first_layer_limits[2];
	int distance_two_A = _second_layer_limits[0];
	int distance_two_B = _second_layer_limits[1];
	int distance_two_C = _second_layer_limits[2];
	int distance_two_D = _second_layer_limits[3];
	int distance_third_A = _third_layer_limits[0];
	int distance_third_B = _third_layer_limits[1];
	int distance_third_C = _third_layer_limits[2];
	int distance_third_D = _third_layer_limits[3];
	int distance_forth_A = _forth_layer_limits[0];
	int distance_forth_B = _forth_layer_limits[1];
	int distance_forth_C = _forth_layer_limits[2];

#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		auto& final_vel = _finalVelocity[el];
		auto& final_flag = _finalFlag[el];
		auto nyquist_velocity = _vynq3D[el];
		if (_processFlag[el] == 0)
			continue;
		float ele = RadarData::get_cite_elList()[el];

		std::vector<std::vector<float>> Temp_X(_aznum, std::vector<float>(_binnum, NanValue));
		std::vector<std::vector<float>> Temp_Y(_aznum, std::vector<float>(_binnum, NanValue));

		std::vector<float> valid_x;
		std::vector<float> valid_y;
		std::vector<std::pair<int, int>> valid_x_indices;

		// Fill tmp_x and tmp_y with calculations
		for (int i = 0; i < _aznum; ++i)
		{
			for (int j = 0; j < _binnum; ++j)
			{
				Temp_X[i][j] = _radarRange[j] * std::cos(ele * M_PI / 180) * std::sin(_sortedAzimuth[i] * M_PI / 180);
				Temp_Y[i][j] = _radarRange[j] * std::cos(ele * M_PI / 180) * std::cos(_sortedAzimuth[i] * M_PI / 180);
				if (final_flag[i][j] > 0)
				{
					valid_x.push_back(Temp_X[i][j]);
					valid_y.push_back(Temp_Y[i][j]);
					valid_x_indices.emplace_back(i, j);
				}
			}
		}

		//第一根参考径向
		auto azi_begin_pos = _radialInformation[el][0];
		for (int az = azi_begin_pos; az < azi_begin_pos + _aznum; az += Isolate::az_step)
		{
			int cur_az = az >= _aznum ? az - _aznum : az;
			for (int bin = 0; bin < _binnum; bin += Isolate::bin_step)
			{
				if (!(final_flag[cur_az][bin] == 0))
					continue;

				std::vector<std::vector<float>> select_preprocess_data(_aznum, std::vector<float>(_binnum, NanValue));
				int flag_find = 0;
				float referrnce_point_process_point;
				float velref = 0.0f;

				int st_pos = bin - Isolate::bin_window / 2 < 0 ? 0 : bin - Isolate::bin_window / 2;
				int end_pos = bin + Isolate::bin_window / 2 >= _binnum ? _binnum : bin + Isolate::bin_window / 2;

				int sum = 0;

				for (int j = -Isolate::az_window / 2; j < Isolate::az_window / 2; j++)
				{
					int na1 = cur_az + j;
					if (na1 < 0)
					{
						na1 += _aznum;
					}
					else if (na1 >= _aznum)
					{
						na1 -= _aznum;
					}
					for (int col = st_pos; col < end_pos - 1; ++col)
					{
						select_preprocess_data[na1][col] = final_vel[na1][col];
						if (select_preprocess_data[na1][col] != NanValue)
						{
							if (final_flag[na1][col] == 0)
							{
								sum += 1;
							}
						}
					}
				}

				if (sum == 0)
					continue;
				std::vector<float> distance;
				std::vector<float> valid_yy;
				std::vector<std::pair<int, int>> selected_valid_yy_indices;
				auto current_x = Temp_X[cur_az][bin];
				auto current_y = Temp_Y[cur_az][bin];

				for (int i = 0; i < valid_y.size(); ++i)
				{
					//float dist = std::sqrt((valid_y[i] - current_y) * (valid_y[i] - current_y) + (valid_x[i] - current_x) * (valid_x[i] - current_x));
					float dist = ((valid_y[i] - current_y) * (valid_y[i] - current_y) + (valid_x[i] - current_x) * (valid_x[i] - current_x));
					if (dist < _validDistance * _validDistance)
					{
						distance.push_back(std::sqrt(dist));
						valid_yy.emplace_back(valid_y[i]);
						selected_valid_yy_indices.emplace_back(valid_x_indices[i]);
					}
				}
				auto soreted_indices = ArgSort(distance);

				for (int k = 0; k < soreted_indices.size(); k += Isolate::search_step)
				{
					flag_find = 0;
					int closest_index = soreted_indices[k];									//[300, 340, 1000, ...900]
					auto distance_control = distance[closest_index];						 /*寻找到的距离最近的数据点*/
					auto nbeam_close1 = valid_yy[closest_index];
					if (nbeam_close1 == 0.0f)
						continue;

					auto xx = selected_valid_yy_indices[closest_index];
					int az_close = xx.first;
					int bin_close = xx.second;

					referrnce_point_process_point = std::fabs(_sortedAzimuth[az_close] - _sortedAzimuth[cur_az]);
					referrnce_point_process_point = referrnce_point_process_point > 180 ? 360 - referrnce_point_process_point : referrnce_point_process_point;
					if (referrnce_point_process_point > _maxAngle)
						continue;
					float vel_point_distance = (Temp_X[cur_az][bin] * Temp_X[cur_az][bin] + Temp_Y[cur_az][bin] * Temp_Y[cur_az][bin]);
					//float vel_point_distance = std::sqrt(Temp_X[cur_az][bin] * Temp_X[cur_az][bin] + Temp_Y[cur_az][bin] * Temp_Y[cur_az][bin]);
					if (vel_point_distance < distance_one_A * distance_one_A and referrnce_point_process_point < distance_one_B and distance_control < distance_one_C)
					{
						std::vector<float> vel_ref_vec;
						int st_pos = bin_close - Isolate::bin_window_2 / 2 < 0 ? 0 : bin_close - Isolate::bin_window_2 / 2;
						int end_pos = bin_close + Isolate::bin_window_2 / 2 >= _binnum ? _binnum : bin_close + Isolate::bin_window_2 / 2;
						if (bin != 0)
						{
							for (int j = -Isolate::az_window_2 / 2; j < Isolate::az_window_2 / 2; j++)
							{
								int na1 = az_close + j;
								if (na1 < 0)
								{
									na1 += _aznum;
								}
								else if (na1 >= _aznum)
								{
									na1 -= _aznum;
								}
								for (int col = st_pos; col < end_pos - 1; ++col)
								{
									int final_flag_value = final_flag[na1][col];
									if (final_flag_value > 0)
									{
										float select_preprocess_value = final_vel[na1][col];
										vel_ref_vec.push_back(select_preprocess_value);
									}
								}
							}
						}
						if (vel_ref_vec.size() <= Isolate::target_size)
							continue;
						flag_find = 1;
						velref = CalculateMedian(vel_ref_vec);
						break;
					}
					else if (vel_point_distance >= distance_two_A * distance_two_A and vel_point_distance < distance_two_B * distance_two_B and referrnce_point_process_point < distance_two_C and distance_control < distance_two_D)
					{

						std::vector<float> vel_ref_vec;
						int st_pos = bin_close - Isolate::bin_window_2 / 2 < 0 ? 0 : bin_close - Isolate::bin_window_2 / 2;
						int end_pos = bin_close + Isolate::bin_window_2 / 2 >= _binnum ? _binnum : bin_close + Isolate::bin_window_2 / 2;
						if (bin != 0)
						{
							for (int j = -Isolate::az_window_2 / 2; j < Isolate::az_window_2 / 2; j++)
							{
								int na1 = az_close + j;
								if (na1 < 0)
								{
									na1 += _aznum;
								}
								else if (na1 >= _aznum)
								{
									na1 -= _aznum;
								}
								for (int col = st_pos; col < end_pos - 1; ++col)
								{
									int final_flag_value = final_flag[na1][col];
									if (final_flag_value > 0)
									{
										float select_preprocess_value = final_vel[na1][col];
										vel_ref_vec.push_back(select_preprocess_value);
									}
								}
							}
						}
						if (vel_ref_vec.size() <= Isolate::target_size)
							continue;
						flag_find = 1;
						velref = CalculateMedian(vel_ref_vec);
						break;
					}
					else if (vel_point_distance >= distance_third_A * distance_third_A and vel_point_distance < distance_third_B * distance_third_B and referrnce_point_process_point < distance_third_C and distance_control < distance_third_D)
					{

						std::vector<float> vel_ref_vec;
						int st_pos = bin_close - Isolate::bin_window_2 / 2 < 0 ? 0 : bin_close - Isolate::bin_window_2 / 2;
						int end_pos = bin_close + Isolate::bin_window_2 / 2 >= _binnum ? _binnum : bin_close + Isolate::bin_window_2 / 2;
						if (bin != 0)
						{
							for (int j = -Isolate::az_window_2 / 2; j < Isolate::az_window_2 / 2; j++)
							{
								int na1 = az_close + j;
								if (na1 < 0)
								{
									na1 += _aznum;
								}
								else if (na1 >= _aznum)
								{
									na1 -= _aznum;
								}
								for (int col = st_pos; col < end_pos - 1; ++col)
								{
									int final_flag_value = final_flag[na1][col];
									if (final_flag_value > 0)
									{
										float select_preprocess_value = final_vel[na1][col];
										vel_ref_vec.push_back(select_preprocess_value);
									}
								}
							}
						}
						if (vel_ref_vec.size() <= Isolate::target_size)
							continue;
						flag_find = 1;
						velref = CalculateMedian(vel_ref_vec);
						break;
					}
					else if (vel_point_distance >= distance_forth_A * distance_forth_A and referrnce_point_process_point < distance_forth_B and distance_control < distance_forth_C)
					{
						std::vector<float> vel_ref_vec;
						int st_pos = bin_close - Isolate::bin_window_2 / 2 < 0 ? 0 : bin_close - Isolate::bin_window_2 / 2;
						int end_pos = bin_close + Isolate::bin_window_2 / 2 >= _binnum ? _binnum : bin_close + Isolate::bin_window_2 / 2;
						if (bin != 0)
						{
							for (int j = -Isolate::az_window_2 / 2; j < Isolate::az_window_2 / 2; j++)
							{
								int na1 = az_close + j;
								if (na1 < 0)
								{
									na1 += _aznum;
								}
								else if (na1 >= _aznum)
								{
									na1 -= _aznum;
								}
								for (int col = st_pos; col < end_pos - 1; ++col)
								{
									int final_flag_value = final_flag[na1][col];
									if (final_flag_value > 0)
									{
										float select_preprocess_value = final_vel[na1][col];
										vel_ref_vec.push_back(select_preprocess_value);
									}
								}
							}
						}
						if (vel_ref_vec.size() <= Isolate::target_size)
							continue;
						flag_find = 1;
						velref = CalculateMedian(vel_ref_vec);
						break;
					}
				}

				if (flag_find != 0)
				{
					for (int j = -Isolate::az_window / 2; j < Isolate::az_window / 2; j++)
					{
						int na1 = cur_az + j;
						if (na1 < 0)
						{
							na1 += _aznum;
						}
						else if (na1 >= _aznum)
						{
							na1 -= _aznum;
						}
						for (int col = st_pos; col < end_pos; ++col)
						{
							if (final_flag[na1][col] == 0 /*or final_flag[na1][col] == -1*/)
							{
								float vnyq_value = nyquist_velocity[na1][col];
								auto current_vel = select_preprocess_data[na1][col];
								auto diff_angle_radial = referrnce_point_process_point;
								if (diff_angle_radial < _angle_radial_diff_low)
								{
									auto decision = MakeDecision(velref, current_vel, vnyq_value, _alpha_1);
									if (decision == 1)
									{
										final_vel[na1][col] = current_vel;
										final_flag[na1][col] = 1;
										valid_x.push_back(Temp_X[na1][col]);
										valid_y.push_back(Temp_Y[na1][col]);
										valid_x_indices.emplace_back(na1, col);
									}
									else if (decision == 2)
									{
										auto vtrue = UnFolding(velref, current_vel, vnyq_value);
										if (std::fabs(vtrue - velref) < _alpha_1 * vnyq_value)
										{
											final_vel[na1][col] = vtrue;
											final_flag[na1][col] = 2;
											valid_x.push_back(Temp_X[na1][col]);
											valid_y.push_back(Temp_Y[na1][col]);
											valid_x_indices.emplace_back(na1, col);
										}
										else
										{
											final_vel[na1][col] = current_vel;
											final_flag[na1][col] = -1;
										}
									}
								}
								else if (diff_angle_radial >= _angle_radial_diff_low and diff_angle_radial < _angle_radial_diff_high)
								{
									auto decision = MakeDecision(velref, current_vel, vnyq_value, _alpha_2);
									if (decision == 1)
									{
										final_vel[na1][col] = current_vel;
										final_flag[na1][col] = 1;
										valid_x.push_back(Temp_X[na1][col]);
										valid_y.push_back(Temp_Y[na1][col]);
										valid_x_indices.emplace_back(na1, col);
									}
									else if (decision == 2)
									{
										auto vtrue = UnFolding(velref, current_vel, vnyq_value);
										if (std::fabs(vtrue - velref) < _alpha_2 * vnyq_value)
										{
											final_vel[na1][col] = vtrue;
											final_flag[na1][col] = 2;
											valid_x.push_back(Temp_X[na1][col]);
											valid_y.push_back(Temp_Y[na1][col]);
											valid_x_indices.emplace_back(na1, col);
										}
										else
										{
											final_vel[na1][col] = current_vel;
											final_flag[na1][col] = -1;
										}
									}
								}
								else if (diff_angle_radial > _angle_radial_diff_high)
								{
									auto decision = MakeDecision(velref, current_vel, vnyq_value, _alpha_3);
									if (decision == 1)
									{
										final_vel[na1][col] = current_vel;
										final_flag[na1][col] = 1;
										valid_x.push_back(Temp_X[na1][col]);
										valid_y.push_back(Temp_Y[na1][col]);
										valid_x_indices.emplace_back(na1, col);
									}
									else if (decision == 2)
									{
										auto vtrue = UnFolding(velref, current_vel, vnyq_value);
										if (std::fabs(vtrue - velref) < _alpha_3 * vnyq_value)
										{
											final_vel[na1][col] = vtrue;
											final_flag[na1][col] = 2;
											valid_x.push_back(Temp_X[na1][col]);
											valid_y.push_back(Temp_Y[na1][col]);
											valid_x_indices.emplace_back(na1, col);
										}
										else
										{
											final_vel[na1][col] = current_vel;
											final_flag[na1][col] = -1;
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
}

void VelocityDealiasing::HandleIsolatedEchoes_CounterClockWise()
{
	int distance_one_A = _first_layer_limits_counter[0];
	int distance_one_B = _first_layer_limits_counter[1];
	int distance_one_C = _first_layer_limits_counter[2];
	int distance_two_A = _second_layer_limits_counter[0];
	int distance_two_B = _second_layer_limits_counter[1];
	int distance_two_C = _second_layer_limits_counter[2];
	int distance_two_D = _second_layer_limits_counter[3];
	int distance_third_A = _third_layer_limits_counter[0];
	int distance_third_B = _third_layer_limits_counter[1];
	int distance_third_C = _third_layer_limits_counter[2];
	int distance_third_D = _third_layer_limits_counter[3];
	int distance_forth_A = _forth_layer_limits_counter[0];
	int distance_forth_B = _forth_layer_limits_counter[1];
	int distance_forth_C = _forth_layer_limits_counter[2];


#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		auto& final_vel = _finalVelocity[el];
		auto& final_flag = _finalFlag[el];
		auto nyquist_velocity = _vynq3D[el];
		if (_processFlag[el] == 0)
			continue;
		float ele = RadarData::get_cite_elList()[el];
		auto azi_begin_pos = _aznum - _radialInformation[el][0] - 1;

		std::reverse(final_vel.begin(), final_vel.end());
		std::reverse(final_flag.begin(), final_flag.end());
		std::reverse(nyquist_velocity.begin(), nyquist_velocity.end());

		std::vector<std::vector<float>> Temp_X(_aznum, std::vector<float>(_binnum, NanValue));
		std::vector<std::vector<float>> Temp_Y(_aznum, std::vector<float>(_binnum, NanValue));

		std::vector<float> valid_x;
		std::vector<float> valid_y;
		std::vector<std::pair<int, int>> valid_x_indices;

		auto azm_tmp1 = FlipudAzm(_sortedAzimuth, nyquist_velocity);

		std::vector<float> azm_tmp;
		for (int i = 0; i < _aznum; i++)
		{
			azm_tmp.push_back(azm_tmp1[i][0]);
		}

		// Fill tmp_x and tmp_y with calculations
		for (int i = 0; i < _aznum; ++i)
		{
			for (int j = 0; j < _binnum; ++j)
			{
				Temp_X[i][j] = _radarRange[j] * std::cos(ele * M_PI / 180) * std::sin(_sortedAzimuth[i] * M_PI / 180);
				Temp_Y[i][j] = _radarRange[j] * std::cos(ele * M_PI / 180) * std::cos(_sortedAzimuth[i] * M_PI / 180);
				if (final_flag[i][j] > 0)
				{
					valid_x.push_back(Temp_X[i][j]);
					valid_y.push_back(Temp_Y[i][j]);
					valid_x_indices.emplace_back(i, j);
				}
			}
		}

		//第一根参考径向

		for (int az = azi_begin_pos; az < azi_begin_pos + _aznum; az += CounterIsolate::az_step)
		{
			int cur_az = az >= _aznum ? az - _aznum : az;
			for (int bin = 0; bin < _binnum; bin += CounterIsolate::bin_step)
			{
				if (!(final_flag[cur_az][bin] == 0))
					continue;

				std::vector<std::vector<float>> select_preprocess_data(_aznum, std::vector<float>(_binnum, NanValue));
				int flag_find{ 0 };
				float referrnce_point_process_point;
				float velref = 0.0f;

				int st_pos = bin - CounterIsolate::bin_window / 2 < 0 ? 0 : bin - CounterIsolate::bin_window / 2;
				int end_pos = bin + CounterIsolate::bin_window / 2 >= _binnum ? _binnum : bin + CounterIsolate::bin_window / 2;

				int sum = 0;

				for (int j = -CounterIsolate::az_window / 2; j < CounterIsolate::az_window / 2; j++)
				{
					int na1 = cur_az + j;
					if (na1 < 0)
					{
						na1 += _aznum;
					}
					else if (na1 >= _aznum)
					{
						na1 -= _aznum;
					}
					for (int col = st_pos; col < end_pos - 1; ++col)
					{
						select_preprocess_data[na1][col] = final_vel[na1][col];
						if (select_preprocess_data[na1][col] != NanValue)
						{
							if (final_flag[na1][col] == 0)
							{
								sum += 1;
							}
						}
					}
				}


				if (sum == 0)
					continue;
				std::vector<float> distance;
				std::vector<float> valid_yy;
				std::vector<std::pair<int, int>> selected_valid_yy_indices;
				auto current_x = Temp_X[cur_az][bin];
				auto current_y = Temp_Y[cur_az][bin];

				for (int i = 0; i < valid_y.size(); ++i)
				{
					float dist = ((valid_y[i] - current_y) * (valid_y[i] - current_y) + (valid_x[i] - current_x) * (valid_x[i] - current_x));
					//float dist = std::sqrt((valid_y[i] - current_y) * (valid_y[i] - current_y) + (valid_x[i] - current_x) * (valid_x[i] - current_x));
					if (dist < _validDistanceCounter)
					{
						distance.push_back(std::sqrt(dist));
						valid_yy.emplace_back(valid_y[i]);
						selected_valid_yy_indices.emplace_back(valid_x_indices[i]);
					}
				}

				auto soreted_indices = ArgSort(distance);

				for (int k = 0; k < soreted_indices.size(); k += CounterIsolate::search_step)
				{
					flag_find = 0;
					int closest_index = soreted_indices[k]; //[300, 340, 1000, ...900]
					auto distance_control = distance[closest_index]; /*寻找到的距离最近的数据点*/
					auto nbeam_close1 = valid_yy[closest_index];
					if (nbeam_close1 == 0.0f)
						continue;

					auto xx = selected_valid_yy_indices[closest_index];
					int az_close = xx.first;
					int bin_close = xx.second;

					referrnce_point_process_point = std::fabs(azm_tmp[az_close] - azm_tmp[cur_az]);
					referrnce_point_process_point = referrnce_point_process_point > 180 ? 360 - referrnce_point_process_point : referrnce_point_process_point;
					if (referrnce_point_process_point > _maxAngleCounter)
						continue;
					//float vel_point_distance = std::sqrt(Temp_X[cur_az][bin] * Temp_X[cur_az][bin] + Temp_Y[cur_az][bin] * Temp_Y[cur_az][bin]);
					float vel_point_distance = (Temp_X[cur_az][bin] * Temp_X[cur_az][bin] + Temp_Y[cur_az][bin] * Temp_Y[cur_az][bin]);
					if (vel_point_distance < distance_one_A * distance_one_A and referrnce_point_process_point < distance_one_B and distance_control < distance_one_C)
					{
						std::vector<float> vel_ref_vec;
						int st_pos = bin_close - CounterIsolate::bin_window_2 / 2 < 0 ? 0 : bin_close - CounterIsolate::bin_window_2 / 2;
						int end_pos = bin_close + CounterIsolate::bin_window_2 / 2 >= _binnum ? _binnum : bin_close + CounterIsolate::bin_window_2 / 2;
						if (bin != 0)
						{
							for (int j = -CounterIsolate::az_window_2 / 2; j < CounterIsolate::az_window_2 / 2; j++)
							{
								int na1 = az_close + j;
								if (na1 < 0)
								{
									na1 += _aznum;
								}
								else if (na1 >= _aznum)
								{
									na1 -= _aznum;
								}
								for (int col = st_pos; col < end_pos - 1; ++col)
								{
									int final_flag_value = final_flag[na1][col];
									if (final_flag_value > 0)
									{
										float select_preprocess_value = final_vel[na1][col];
										vel_ref_vec.push_back(select_preprocess_value);
									}
								}
							}
						}
						if (vel_ref_vec.size() <= CounterIsolate::target_size)
							continue;
						flag_find = 1;
						velref = CalculateMedian(vel_ref_vec);
						break;
					}
					else if (vel_point_distance >= distance_two_A * distance_two_A and vel_point_distance < distance_two_B * distance_two_B and referrnce_point_process_point < distance_two_C and distance_control < distance_two_D)
					{

						std::vector<float> vel_ref_vec;
						int st_pos = bin_close - CounterIsolate::bin_window_2 / 2 < 0 ? 0 : bin_close - CounterIsolate::bin_window_2 / 2;
						int end_pos = bin_close + CounterIsolate::bin_window_2 / 2 >= _binnum ? _binnum : bin_close + CounterIsolate::bin_window_2 / 2;
						if (bin != 0)
						{
							for (int j = -CounterIsolate::az_window_2 / 2; j < CounterIsolate::az_window_2 / 2; j++)
							{
								int na1 = az_close + j;
								if (na1 < 0)
								{
									na1 += _aznum;
								}
								else if (na1 >= _aznum)
								{
									na1 -= _aznum;
								}
								for (int col = st_pos; col < end_pos - 1; ++col)
								{
									int final_flag_value = final_flag[na1][col];
									if (final_flag_value > 0)
									{
										float select_preprocess_value = final_vel[na1][col];
										vel_ref_vec.push_back(select_preprocess_value);
									}
								}
							}
						}
						if (vel_ref_vec.size() <= CounterIsolate::target_size)
							continue;
						flag_find = 1;
						velref = CalculateMedian(vel_ref_vec);
						break;
					}
					else if (vel_point_distance >= distance_third_A * distance_third_A and vel_point_distance < distance_third_B * distance_third_B and referrnce_point_process_point < distance_third_C and distance_control < distance_third_D)
					{

						std::vector<float> vel_ref_vec;
						int st_pos = bin_close - CounterIsolate::bin_window_2 / 2 < 0 ? 0 : bin_close - CounterIsolate::bin_window_2 / 2;
						int end_pos = bin_close + CounterIsolate::bin_window_2 / 2 >= _binnum ? _binnum : bin_close + CounterIsolate::bin_window_2 / 2;
						if (bin != 0)
						{
							for (int j = -CounterIsolate::az_window_2 / 2; j < CounterIsolate::az_window_2 / 2; j++)
							{
								int na1 = az_close + j;
								if (na1 < 0)
								{
									na1 += _aznum;
								}
								else if (na1 >= _aznum)
								{
									na1 -= _aznum;
								}
								for (int col = st_pos; col < end_pos - 1; ++col)
								{
									int final_flag_value = final_flag[na1][col];
									if (final_flag_value > 0)
									{
										float select_preprocess_value = final_vel[na1][col];
										vel_ref_vec.push_back(select_preprocess_value);
									}
								}
							}
						}
						if (vel_ref_vec.size() <= CounterIsolate::target_size)
							continue;
						flag_find = 1;
						velref = CalculateMedian(vel_ref_vec);
						break;
					}
					else if (vel_point_distance >= distance_forth_A * distance_forth_A and referrnce_point_process_point < distance_forth_B and distance_control < distance_forth_C)
					{
						std::vector<float> vel_ref_vec;
						int st_pos = bin_close - CounterIsolate::bin_window_2 / 2 < 0 ? 0 : bin_close - CounterIsolate::bin_window_2 / 2;
						int end_pos = bin_close + CounterIsolate::bin_window_2 / 2 >= _binnum ? _binnum : bin_close + CounterIsolate::bin_window_2 / 2;
						if (bin != 0)
						{
							for (int j = -CounterIsolate::az_window_2 / 2; j < CounterIsolate::az_window_2 / 2; j++)
							{
								int na1 = az_close + j;
								if (na1 < 0)
								{
									na1 += _aznum;
								}
								else if (na1 >= _aznum)
								{
									na1 -= _aznum;
								}
								for (int col = st_pos; col < end_pos - 1; ++col)
								{
									int final_flag_value = final_flag[na1][col];
									if (final_flag_value > 0)
									{
										float select_preprocess_value = final_vel[na1][col];
										vel_ref_vec.push_back(select_preprocess_value);
									}
								}
							}
						}
						if (vel_ref_vec.size() <= CounterIsolate::target_size)
							continue;
						flag_find = 1;
						velref = CalculateMedian(vel_ref_vec);
						break;
					}
				}

				if (flag_find != 0)
				{
					for (int j = -CounterIsolate::az_window / 2; j < CounterIsolate::az_window / 2; j++)
					{
						int na1 = cur_az + j;
						if (na1 < 0)
						{
							na1 += _aznum;
						}
						else if (na1 >= _aznum)
						{
							na1 -= _aznum;
						}
						for (int col = st_pos; col < end_pos; ++col)
						{
							if (final_flag[na1][col] == 0)
							{
								float vnyq_value = nyquist_velocity[na1][col];
								auto current_vel = select_preprocess_data[na1][col];
								auto diff_angle_radial = referrnce_point_process_point;
								if (diff_angle_radial < _angle_radial_diff_low_counter)
								{
									auto decision = MakeDecision(velref, current_vel, vnyq_value, _alpha_1_couter);
									if (decision == 1)
									{
										final_vel[na1][col] = current_vel;
										final_flag[na1][col] = 1;
										valid_x.push_back(Temp_X[na1][col]);
										valid_y.push_back(Temp_Y[na1][col]);
										valid_x_indices.emplace_back(na1, col);
									}
									else if (decision == 2)
									{
										auto vtrue = UnFolding(velref, current_vel, vnyq_value);
										if (std::fabs(vtrue - velref) < _alpha_1_couter * vnyq_value)
										{
											final_vel[na1][col] = vtrue;
											final_flag[na1][col] = 2;
											valid_x.push_back(Temp_X[na1][col]);
											valid_y.push_back(Temp_Y[na1][col]);
											valid_x_indices.emplace_back(na1, col);
										}
										else
										{
											final_vel[na1][col] = current_vel;
											final_flag[na1][col] = -1;
										}
									}
								}
								else if (diff_angle_radial >= _angle_radial_diff_low_counter and diff_angle_radial < _angle_radial_diff_high_counter)
								{
									auto decision = MakeDecision(velref, current_vel, vnyq_value, _alpha_2_couter);
									if (decision == 1)
									{
										final_vel[na1][col] = current_vel;
										final_flag[na1][col] = 1;
										valid_x.push_back(Temp_X[na1][col]);
										valid_y.push_back(Temp_Y[na1][col]);
										valid_x_indices.emplace_back(na1, col);
									}
									else if (decision == 2)
									{
										auto vtrue = UnFolding(velref, current_vel, vnyq_value);
										if (std::fabs(vtrue - velref) < _alpha_2_couter * vnyq_value)
										{
											final_vel[na1][col] = vtrue;
											final_flag[na1][col] = 2;
											valid_x.push_back(Temp_X[na1][col]);
											valid_y.push_back(Temp_Y[na1][col]);
											valid_x_indices.emplace_back(na1, col);
										}
										else
										{
											final_vel[na1][col] = current_vel;
											final_flag[na1][col] = -1;
										}
									}
								}
								else if (diff_angle_radial > _angle_radial_diff_high_counter)
								{
									auto decision = MakeDecision(velref, current_vel, vnyq_value, _alpha_3_couter);
									if (decision == 1)
									{
										final_vel[na1][col] = current_vel;
										final_flag[na1][col] = 1;
										valid_x.push_back(Temp_X[na1][col]);
										valid_y.push_back(Temp_Y[na1][col]);
										valid_x_indices.emplace_back(na1, col);
									}
									else if (decision == 2)
									{
										auto vtrue = UnFolding(velref, current_vel, vnyq_value);
										if (std::fabs(vtrue - velref) < _alpha_3_couter * vnyq_value)
										{
											final_vel[na1][col] = vtrue;
											final_flag[na1][col] = 2;
											valid_x.push_back(Temp_X[na1][col]);
											valid_y.push_back(Temp_Y[na1][col]);
											valid_x_indices.emplace_back(na1, col);
										}
										else
										{
											final_vel[na1][col] = current_vel;
											final_flag[na1][col] = -1;
										}
									}
								}
							}
						}
					}
				}

			}
		}
		std::reverse(final_vel.begin(), final_vel.end());
		std::reverse(final_flag.begin(), final_flag.end());
	}
}




void VelocityDealiasing::CorrectVelocity_AwayFromRadar_Loop()
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		//传引用，直接修改原始数组
		auto& final_vel = _finalVelocity[el];
		auto& final_flag = _finalFlag[el];
		auto nyquist_velocity = _vynq3D[el];

		if (_processFlag[el] == 0)
			continue;
		std::vector<float> temp_reference(3, NanValue);
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (final_flag[az][bin] == 0 or final_flag[az][bin] == -1)
				{
					float current_vel = final_vel[az][bin];
					float vnyq_value = nyquist_velocity[az][bin];
					std::vector<float> select_preprocess_data{};

					int st_pos = bin - CorrectVelAwayLoop::bin_window < 0 ? 0 : bin - CorrectVelAwayLoop::bin_window;
					if (bin != 0)
					{
						for (int j = -CorrectVelAwayLoop::az_window / 2; j < CorrectVelAwayLoop::az_window / 2; j++)
						{
							int na1 = az + j;
							if (na1 < 0)
							{
								na1 += _aznum;
							}
							else if (na1 >= _aznum)
							{
								na1 -= _aznum;
							}
							for (int i = st_pos; i < bin - 1; ++i)
							{
								int final_flag_value = final_flag[na1][i];
								if (final_flag_value > 0)
								{
									float select_preprocess_value = final_vel[na1][i];
									select_preprocess_data.push_back(select_preprocess_value);
								}
							}
						}

						if (select_preprocess_data.size() > CorrectVelAwayLoop::target_size_1)
						{
							float reference_vel = CalculateMedian(select_preprocess_data);
							temp_reference[0] = reference_vel;
							temp_reference[1] = bin;
							temp_reference[2] = az;
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, CorrectVelAwayLoop::alpha_1);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < CorrectVelAwayLoop::alpha_1 * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = current_vel;
									final_flag[az][bin] = -1;
								}
							}
						}
						else if (std::abs(temp_reference[1] - bin) < CorrectVelAwayLoop::target_size_2 and az == temp_reference[2])
						{
							float reference_vel = temp_reference[0];
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, CorrectVelAwayLoop::alpha_2);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < CorrectVelAwayLoop::alpha_2 * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = current_vel;
									final_flag[az][bin] = -1;
								}
							}
						}
					}
				}
			}
		}
	}
}

void VelocityDealiasing::CorrectVelocity_TowardsRadar_Loop()
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		//传引用，直接修改原始数组
		auto& final_vel = _finalVelocity[el];
		auto& final_flag = _finalFlag[el];
		auto nyquist_velocity = _vynq3D[el];

		if (_processFlag[el] == 0)
			continue;
		for (auto& row : final_vel)
		{
			std::reverse(row.begin(), row.end());
		}
		for (auto& row : final_flag)
		{
			std::reverse(row.begin(), row.end());
		}
		for (auto& row : nyquist_velocity)
		{
			std::reverse(row.begin(), row.end());
		}
		std::reverse(final_vel.begin(), final_vel.end());
		std::reverse(final_flag.begin(), final_flag.end());
		std::reverse(nyquist_velocity.begin(), nyquist_velocity.end());

		std::vector<float> temp_reference(3, NanValue);
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (final_flag[az][bin] == 0 or final_flag[az][bin] == -1)
				{
					float current_vel = final_vel[az][bin];
					float vnyq_value = nyquist_velocity[az][bin];
					std::vector<float> select_preprocess_data{};
					int st_pos = bin - CorrectVelTowardsLoop::bin_window / 2 < 0 ? 0 : bin - CorrectVelTowardsLoop::bin_window / 2;
					if (bin != 0)
					{
						for (int j = -CorrectVelTowardsLoop::az_window / 2; j < CorrectVelTowardsLoop::az_window / 2; j++)
						{
							int na1 = az + j;
							if (na1 < 0)
							{
								na1 += _aznum;
							}
							else if (na1 >= _aznum)
							{
								na1 -= _aznum;
							}
							for (int i = st_pos; i < bin - 1; ++i)
							{
								int final_flag_value = final_flag[na1][i];
								if (final_flag_value > 0)
								{
									float select_preprocess_value = final_vel[na1][i];
									select_preprocess_data.push_back(select_preprocess_value);
								}
							}
						}
						if (select_preprocess_data.size() > CorrectVelTowardsLoop::target_size_1)
						{
							float reference_vel = CalculateMedian(select_preprocess_data);
							temp_reference[0] = reference_vel;
							temp_reference[1] = bin;
							temp_reference[2] = az;
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, CorrectVelTowardsLoop::alpha_1);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < CorrectVelTowardsLoop::alpha_1 * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = current_vel;
									final_flag[az][bin] = -1;
								}
							}
						}
						else if (std::abs(temp_reference[1] - bin) < CorrectVelTowardsLoop::target_size_2 and az == temp_reference[2])
						{
							float reference_vel = temp_reference[0];
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, CorrectVelTowardsLoop::alpha_2);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < CorrectVelTowardsLoop::alpha_2 * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = current_vel;
									final_flag[az][bin] = -1;
								}
							}
						}
					}
				}
			}
		}
		for (auto& row : final_vel)
		{
			std::reverse(row.begin(), row.end());
		}
		for (auto& row : final_flag)
		{
			std::reverse(row.begin(), row.end());
		}
		std::reverse(final_vel.begin(), final_vel.end());
		std::reverse(final_flag.begin(), final_flag.end());
	}
}



void VelocityDealiasing::ProcessFlag01_ClockWise()
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		//传引用，直接修改原始数组
		auto& final_vel = _finalVelocity[el];
		auto& final_flag = _finalFlag[el];
		auto nyquist_velocity = _vynq3D[el];

		if (_processFlag[el] == 0)
			continue;

		std::vector<float> temp_reference(3, NanValue);
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (final_flag[az][bin] == 0 or final_flag[az][bin] == -1)
				{
					float current_vel = final_vel[az][bin];
					float vnyq_value = nyquist_velocity[az][bin];
					std::vector<float> select_preprocess_data{};
					int st_pos = bin - ProcessFlag::bin_window / 2 < 0 ? 0 : bin - ProcessFlag::bin_window / 2;
					int end_pos = bin + ProcessFlag::bin_window / 2 >= _binnum ? _binnum : bin + ProcessFlag::bin_window / 2;
					if (bin != 0)
					{
						for (int j = -ProcessFlag::az_window / 2; j < ProcessFlag::az_window / 2; j++)
						{
							int na1 = az + j;
							if (na1 < 0)
							{
								na1 += _aznum;
							}
							else if (na1 >= _aznum)
							{
								na1 -= _aznum;
							}
							for (int i = st_pos; i < end_pos - 1; ++i)
							{
								int final_flag_value = final_flag[na1][i];
								if (final_flag_value > 0)
								{
									float select_preprocess_value = final_vel[na1][i];
									select_preprocess_data.push_back(select_preprocess_value);
								}
							}
						}
						if (select_preprocess_data.size() > ProcessFlag::target_size_1)
						{
							float reference_vel = CalculateMedian(select_preprocess_data);
							temp_reference[0] = reference_vel;
							temp_reference[1] = bin;
							temp_reference[2] = az;
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, ProcessFlag::alpha_1);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < ProcessFlag::alpha_1 * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = reference_vel;
									final_flag[az][bin] = -2;
								}
							}
						}
						else if (std::abs(temp_reference[1] - bin) < ProcessFlag::target_size_2 and az == temp_reference[2])
						{
							float reference_vel = temp_reference[0];
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, ProcessFlag::alpha_2);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < ProcessFlag::alpha_2 * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = reference_vel;
									final_flag[az][bin] = -2;
								}
							}
						}
					}
				}
			}
		}
	}

}


void VelocityDealiasing::ProcessFlag01_CounterClockWise()
{
#pragma omp parallel for
	for (int el = 0; el < _elnum; el++)
	{
		//传引用，直接修改原始数组
		auto& final_vel = _finalVelocity[el];
		auto& final_flag = _finalFlag[el];
		auto nyquist_velocity = _vynq3D[el];

		if (_processFlag[el] == 0)
			continue;

		std::reverse(final_vel.begin(), final_vel.end());
		std::reverse(final_flag.begin(), final_flag.end());
		std::reverse(nyquist_velocity.begin(), nyquist_velocity.end());

		std::vector<float> temp_reference(3, NanValue);
		for (int az = 0; az < _aznum; az++)
		{
			for (int bin = 0; bin < _binnum; bin++)
			{
				if (final_flag[az][bin] == 0 or final_flag[az][bin] == -1)
				{
					float current_vel = final_vel[az][bin];
					float vnyq_value = nyquist_velocity[az][bin];
					std::vector<float> select_preprocess_data{};
					int st_pos = bin - CounterFlag::bin_window / 2 < 0 ? 0 : bin - CounterFlag::bin_window / 2;
					int end_pos = bin + CounterFlag::bin_window / 2 >= _binnum ? _binnum : bin + CounterFlag::bin_window / 2;
					if (bin != 0)
					{
						for (int j = -CounterFlag::az_window / 2; j < CounterFlag::az_window / 2; j++)
						{
							int na1 = az + j;
							if (na1 < 0)
							{
								na1 += _aznum;
							}
							else if (na1 >= _aznum)
							{
								na1 -= _aznum;
							}
							for (int i = st_pos; i < end_pos - 1; ++i)
							{
								int final_flag_value = final_flag[na1][i];
								if (final_flag_value > 0)
								{
									float select_preprocess_value = final_vel[na1][i];
									select_preprocess_data.push_back(select_preprocess_value);
								}
							}
						}
						if (select_preprocess_data.size() > CounterFlag::target_size_1)
						{
							float reference_vel = CalculateMedian(select_preprocess_data);
							temp_reference[0] = reference_vel;
							temp_reference[1] = bin;
							temp_reference[2] = az;
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, CounterFlag::alpha_1);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < CounterFlag::alpha_1 * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = reference_vel;
									final_flag[az][bin] = -2;
								}
							}
						}
						else if (std::abs(temp_reference[1] - bin) < CounterFlag::target_size_2 and az == temp_reference[2])
						{
							float reference_vel = temp_reference[0];
							int decision = MakeDecision(reference_vel, current_vel, vnyq_value, CounterFlag::alpha_2);
							if (decision == 1)
							{
								final_vel[az][bin] = current_vel;
								final_flag[az][bin] = 1;
							}
							else if (decision == 2)
							{
								auto vtrue = UnFolding(reference_vel, current_vel, vnyq_value);
								if (std::fabs(vtrue - reference_vel) < CounterFlag::alpha_2 * vnyq_value)
								{
									final_vel[az][bin] = vtrue;
									final_flag[az][bin] = 2;
								}
								else
								{
									final_vel[az][bin] = reference_vel;
									final_flag[az][bin] = -2;
								}
							}
						}
					}
				}
			}
		}
		std::reverse(final_vel.begin(), final_vel.end());
		std::reverse(final_flag.begin(), final_flag.end());
	}
}

int VelocityDealiasing::ActualAzToSortAz()
{
	std::vector<float > Ellist = RadarData::get_cite_elList();
	/*在实际的方位角中寻找最邻近的角度信息 - 先不考虑过0°问题*/
	for (int i = 0; i < _AzBinArea.size(); ++i) // 仰角层
	{
		for (int j = 0; j < _AzBinArea[i].size(); j++)
		{
			float actualaz = _AzBinArea[i][j]._azv;
			float actualel = _AzBinArea[i][j]._elv;
			// 现在原始数据里寻找与真正的方位角度相近的下标 actualazindex
			auto pos = std::min_element(_sortedAzimuth.begin(), _sortedAzimuth.end(), [actualaz](float a, float b) {
				return std::fabs(a - actualaz) < std::fabs(b - actualaz); });

			auto posel = std::min_element(Ellist.begin(), Ellist.end(), [actualel](float a, float b) {
				return std::fabs(a - actualel) < std::fabs(b - actualel); });

			int actualazindex = std::distance(_sortedAzimuth.begin(), pos);
			int actualelindex = std::distance(Ellist.begin(), posel);
			_AzBinArea[i][j]._elindex = actualelindex;
			/*在排序之后的数组里面寻找对应的方位下标，_azimuthSort里面存储的是排序后的方位下标*/
			_AzBinArea[i][j]._azindex = actualazindex;
			/*到这里我已经获取到了他对应的角度方位信息*/
			_Subjectivity_Elindex[i] = actualelindex;
		}
	}
	return 0;
}

int VelocityDealiasing::MedianChangeBadVel()
{
	// 我现在获取到了仰角下标、方位下标、距离信息，统计信息，计算中位数
	for (int n1 = 0; n1 < _AzBinArea.size(); n1++)
	{
		for (int n2 = 0; n2 < _AzBinArea[n1].size(); n2++)
		{
			int elindex = _AzBinArea[n1][n2]._elindex;
			int azindex = _AzBinArea[n1][n2]._azindex;
			int Sbinindex = _AzBinArea[n1][n2]._begindex;
			int Ebinindex = _AzBinArea[n1][n2]._endindex;


			std::vector<int> good_point_mask(_binnum, 0);

			for (int i = Sbinindex; i < Ebinindex; i++)
			{
				good_point_mask[i] = _finalVelocity[elindex][azindex][i] != NanValue ? 1 : 0;
			}
			_good_point_mask[elindex].push_back(good_point_mask);

			// 数据的拷贝
			vector<float> Tmepvel;
			// 数据的起始位置
			auto begiter = _finalVelocity[elindex][azindex].begin() + Sbinindex;
			auto enditer = _finalVelocity[elindex][azindex].begin() + Ebinindex;
			std::copy(begiter, enditer, std::back_inserter(Tmepvel));
			// 排序求取中位数
			sort(Tmepvel.begin(), Tmepvel.end());
			// 删除其中的无效值
			Tmepvel.erase(find(Tmepvel.begin(), Tmepvel.end(), NanValue), Tmepvel.end());
			_AzBinArea[n1][n2].reference_vel = Tmepvel[Tmepvel.size() / 2];
			_SubjectivityRef[elindex].push_back(_AzBinArea[n1][n2].reference_vel);
			_SubjectivityAz[elindex].push_back(_AzBinArea[n1][n2]._azindex);



		}
	}
	return 0;
}


std::vector<std::vector<std::vector<float>>> VelocityDealiasing::DataResorted(
	const std::vector<std::vector<std::vector<float>>>& data1,
	const std::vector<int>& azimuth_sort)
{
	std::vector<std::vector<std::vector<float>>> data(data1);

#pragma omp parallel for
	for (int i = 0; i < _elnum; i++)
	{
		for (int j = 0; j < _aznum; ++j)
		{
			for (int k = 0; k < _binnum; ++k)
			{
				data[i][j][k] = data1[i][azimuth_sort[j]][k];
			}
		}
	}

	return data;
}

std::vector<std::vector<int>> VelocityDealiasing::FindReferenceRadial(const std::vector<std::vector<std::vector<int>>>& newFlag, bool diag)
{
	std::vector<std::vector<int>> valid_radial_list(_elnum);

#pragma omp parallel for
	for (int el = 0; el < _elnum; ++el)
	{
		std::vector<std::vector<short>> Temp_Label(_aznum, std::vector<short>(_binnum, 0));
		std::vector<std::vector<short>> labelled(_aznum, std::vector<short>(_binnum, -1));
		for (int az = 0; az < _aznum; ++az)
		{
			for (int bin = 0; bin < _binnum; ++bin)
			{
				if (_sortedVel[el][az][bin] == NanValue)
				{
					labelled[az][bin] = 0;
				}
			}
		}
		auto category = SeedFilling(labelled, diag);

		for (int label = 1; label <= category; label++)
		{
			std::vector<std::vector<int>> labeled_data(labelled.size(), std::vector<int>(labelled[0].size(), 0));

			int sum_point = 0;
			for (int i = 0; i < _aznum; ++i)
			{
				for (int j = 0; j < _binnum; ++j)
				{
					if (labelled[i][j] == label && newFlag[el][i][j] == 0)
					{
						++sum_point;
					}
				}
			}
			if (sum_point > _connected_domain_size)
			{
				for (int i = 0; i < _aznum; ++i)
				{
					for (int j = 0; j < _binnum; ++j)
					{
						Temp_Label[i][j] = labelled[i][j] == label && newFlag[el][i][j] > -3 ? 1 : Temp_Label[i][j];
					}
				}
			}
		}

		auto tmp_vel = _sortedVel[el];
		for (int i = 0; i < _aznum; ++i)
		{
			for (int j = 0; j < _binnum; ++j)
			{
				if (Temp_Label[i][j] == 0)
				{
					tmp_vel[i][j] = NanValue;
				}
			}
		}

		auto velocity_extracted_rows = SelectGoodRadial(tmp_vel, _nyquistVelocity[el]);

		auto Vm2 = CaculateRadialParameter(velocity_extracted_rows);

		auto valid_radial = PPI_SelectReferenceRadial(Vm2, tmp_vel);
		valid_radial_list[el] = valid_radial;
	}

	return valid_radial_list;
}


std::vector<std::vector<std::vector<float>>> VelocityDealiasing::Impl_DealiasingProcess(bool useNew)
{
	auto startTime = std::chrono::steady_clock::now();

	auto new_flag = MakeVelVynqHv();
	//auto timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel MakeVelVynqHv, Running Time is {:s}s", timeStr);

	/*寻找参考径向*/
	auto valid_radial_list = FindReferenceRadial(new_flag, _diag);
	//timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel FindReferenceRadial, Running Time is {:s}s", timeStr);

	/*"第一步：参考径向退模糊"*/

	if (_RadarMode == 1)
	{
		cout << "同时" << endl;
		ReferenceRaidalUnFold(valid_radial_list, new_flag);
	}
	else
	{
		cout << "分时" << endl;
		ReferenceRaidalUnFold(_rawVvSort, valid_radial_list, new_flag);
	}


	//timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel ReferenceRaidalUnFold, Running Time is {:s}s", timeStr);


	/*第二步：第一轮速度退模糊*/
	FisrtDealiasing(valid_radial_list);
	//timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel FisrtDealiasing, Running Time is {:s}s", timeStr);


	/*第三步: 沿径向远离雷达退模糊"*/
	CorrectVelocity_AwayFromRadar();
	//timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel CorrectVelocity_AwayFromRadar, Running Time is {:s}s", timeStr);

	/*第四步: 沿径向朝向雷达退模糊*/
	CorrectVelocity_TowardsRadar();
	//timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel CorrectVelocity_TowardsRadar, Running Time is {:s}s", timeStr);

	/*第五步: 顺时针退模糊 (沿用第三步方法)*/
	CorrectVelocity_AwayFromRadar();
	//timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel CorrectVelocity_AwayFromRadar, Running Time is {:s}s", timeStr);

	/*第六步: 逆时针退模糊 (沿用第四步方法)*/
	CorrectVelocity_CounterClockWise();
	//timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel CorrectVelocity_CounterClockWise, Running Time is {:s}s", timeStr);

	/*第七步: 孤立回波处理 - 顺时针*/

	//HandleIsolatedEchoes();
	if (!useNew)
		HandleIsolatedEchoes_old();
	else
		HandleIsolatedEchoes();
	//timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel HandleIsolatedEchoes, Running Time is {:s}s", timeStr);

	/*第八步: 孤立回波处理 - 逆时针*/
	HandleIsolatedEchoes_CounterClockWise();
	//timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel HandleIsolatedEchoes_CounterClockWise, Running Time is {:s}s", timeStr);

	/*第九步: 再次沿径向退模糊*/
	CorrectVelocity_AwayFromRadar_Loop();
	//timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel CorrectVelocity_AwayFromRadar_Loop, Running Time is {:s}s", timeStr);

	/*第十步: 再次沿雷达退模糊*/
	CorrectVelocity_TowardsRadar_Loop();
	//timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel CorrectVelocity_TowardsRadar_Loop, Running Time is {:s}s", timeStr);

	/*第十一步: 再次顺时针处理标志为-1和0的数据*/
	ProcessFlag01_ClockWise();
	//timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel ProcessFlag01_ClockWise, Running Time is {:s}s", timeStr);

	/*第十二步: 再次逆时针处理标志为-1和0的数据*/
	ProcessFlag01_CounterClockWise();
	//timeStr = RunTime::ELAPSEDTIME(startTime);
	//LOGINFO("[Process] --  vel ProcessFlag01_CounterClockWise, Running Time is {:s}s", timeStr);

	return _finalVelocity;
}