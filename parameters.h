#pragma once

#include <cmath>

enum class OptimizerType : int;

constexpr float default_eta = 0.001f;
constexpr float default_epsilon_mantisa = 1;
constexpr float default_epsilon_exp = -8;
constexpr float default_beta = 0.9f;
constexpr float default_beta1 = 0.9f;
constexpr float default_beta2 = 0.99f;

struct OptimizerParams {
	float eta = default_eta;
	float epsilon_mantisa = default_epsilon_mantisa;
	float epsilon_exp = default_epsilon_exp;
	float beta = default_beta;
	float beta1 = default_beta1;
	float beta2 = default_beta2;

	float epsilon() const {
		return epsilon_mantisa * std::pow(10.f, epsilon_exp);
	}

	bool operator==(const OptimizerParams& other) const {
		return eta == other.eta &&
			epsilon_mantisa == other.epsilon_mantisa &&
			epsilon_exp == other.epsilon_exp &&
			beta == other.beta &&
			beta1 == other.beta1 &&
			beta2 == other.beta2;
	}
};
