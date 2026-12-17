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
			return Ortho(left, right, bottom, top, 0.0f, 1.0f);
		}

		static Eigen::Matrix<float, 4, 4, Eigen::RowMajor> YMirroredOrtho(float left, float right, float bottom, float top)
		{
			return YMirroredOrtho(left, right, bottom, top, 0.0f, 1.0f);
		}

		static Eigen::Matrix<float, 4, 4, Eigen::RowMajor> Ortho(float left, float right, float bottom, float top, float zNear, float zFar)
		{
			auto compareOrtho = glm::orthoRH_ZO(left, right, bottom, top, zNear, zFar);
			Eigen::Matrix<float, 4, 4, Eigen::RowMajor> result = Eigen::Matrix4f::Identity();

			result(0, 0) = 2.0f / (right - left);
			result(1, 1) = 2.0f / (top - bottom);
			result(2, 2) = 1.0f / (zFar - zNear);

			result(3, 0) = -(right + left) / (right - left);
			result(3, 1) = -(top + bottom) / (top - bottom);
			result(3, 2) = -zNear / (zFar - zNear);

			return result;
		}

		static Eigen::Matrix<float, 4, 4, Eigen::RowMajor> YMirroredOrtho(
			float left,
			float right,
			float bottom,
			float top,
			float zNear,
			float zFar)
		{
			Eigen::Matrix<float, 4, 4, Eigen::RowMajor> result =
				Eigen::Matrix4f::Identity();

			result(0, 0) = 2.0f / (right - left);
			result(1, 1) = -2.0f / (top - bottom);
			result(2, 2) = 1.0f / (zFar - zNear);

			result(3, 0) = -(right + left) / (right - left);
			result(3, 1) = (top + bottom) / (top - bottom);
			result(3, 2) = -zNear / (zFar - zNear);

			return result;
		}
	};
}