#pragma once

#include <Eigen/Eigen>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace Lupin
{
	//LH_ZO for D3D11
	class EigenMatrices
	{
	public:
		static Eigen::Matrix<float, 4, 4, Eigen::RowMajor> Ortho(float left, float right, float bottom, float top)
		{
			auto compareOrtho = glm::orthoLH_ZO(left, right, bottom, top, 1.0f, 0.0f);
			/*Eigen::Matrix<float, 4, 4, Eigen::RowMajor> result = Eigen::Matrix4f::Identity();

			result(0, 0) = 2.0f / (right - left);
			result(1, 1) = 2.0f / (top - bottom);
			result(2, 2) = 1.0f;

			result(3, 0) = -(right + left) / (right - left);
			result(3, 1) = -(top + bottom) / (top - bottom);
			result(3, 2) = 0.0f;*/
			Eigen::Matrix<float, 4, 4, Eigen::RowMajor> result;

			for (size_t i = 0; i < 4; ++i)
				for (size_t j = 0; j < 4; ++j)
					result(i, j) = compareOrtho[i][j];

			return result;
		}
	};
}