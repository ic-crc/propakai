/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#include "ITURP_618_14.h"
#include "bivariatenormal.hpp"
#include "ITURP_837_8.h"
#include "ITURP_838_3.h"
#include "ITURP_839_4.h"
#include "ITURP_1057_7.h"
#include "ITURP_1511_3.h"
#include <cmath>


static constexpr double radians(double deg)
{
	return deg * (3.14159265358979323846 / 180.0);
}

static constexpr double degrees(double rad)
{
	return rad * (180.0 / 3.14159265358979323846);
}

double ITURP_618_14::RainAttenuation(double f_GHz, double theta_deg, double p_percent,
                                     double lat, double lon, double tau_deg,
                                     double hs_km, double R001_mmh)
{
	constexpr double Re = 8500.0;

	if (std::isnan(hs_km))
		hs_km = ITURP_1511_3::TopographicHeight(lat, lon) / 1000.0;
	const double hs = hs_km;

	if (std::isnan(R001_mmh))
		R001_mmh = ITURP_837_8::AnnualRainfallRate001(lat, lon);
	const double R001 = R001_mmh;
	const double p = p_percent;

	// Step 1
	const double hR = ITURP_839_4::MeanAnnualRainHeight(lat, lon);

	// Step 2
	if ((hR - hs) <= 0.0)
		return 0.0;

	const double theta_rad = radians(theta_deg);
	const double sin_t = std::sin(theta_rad);
	double Ls;
	if (theta_deg >= 5.0)
		Ls = (hR - hs) / sin_t;
	else
		Ls = (2.0 * (hR - hs)) / (std::sqrt((sin_t * sin_t) + (2.0 * (hR - hs) / Re)) + sin_t);

	// Step 3
	const double cos_t = std::cos(theta_rad);
	const double LG = Ls * cos_t;

	// Step 4
	if (R001 == 0.0)
		return 0.0;

	// Step 5
	const ITURP_838_3::Coeffs coeffs = ITURP_838_3::Coefficients(f_GHz, theta_deg, tau_deg);
	const double yR = coeffs.k * std::pow(R001, coeffs.alpha);

	// Step 6
	const double r001 = 1.0 / (1.0 + (0.78 * std::sqrt(LG * yR / f_GHz)) - (0.38 * (1.0 - std::exp(-2.0 * LG))));

	// Step 7
	const double sigma_deg = degrees(std::atan2(hR - hs, LG * r001));
	double LR;
	if (sigma_deg > theta_deg)
		LR = LG * r001 / cos_t;
	else
		LR = (hR - hs) / sin_t;

	const double abs_lat = std::abs(lat);
	double X;
	if (abs_lat < 36.0)
		X = 36.0 - abs_lat;
	else
		X = 0.0;

	const double a = 1.0 - std::exp(-(theta_deg / (1.0 + X)));
	const double b = std::sqrt(LR * yR) / (f_GHz * f_GHz);
	const double v001 = 1.0 / (1.0 + (std::sqrt(sin_t) * ((31.0 * a * b) - 0.45)));

	// Step 8
	const double LE = LR * v001;

	// Step 9
	const double A001 = yR * LE;

	// Step 10
	double Beta;
	if (p >= 1.0 || abs_lat >= 36.0)
		Beta = 0.0;
	else if (p < 1.0 && abs_lat < 36.0 && theta_deg >= 25.0)
		Beta = -0.005 * (abs_lat - 36.0);
	else
		Beta = (-0.005 * (abs_lat - 36.0)) + 1.8 - (4.25 * sin_t);

	const double Ap = A001 * std::pow(p / 0.01, -(0.655 + 0.033 * std::log(p) - 0.045 * std::log(A001) - Beta * (1.0 - p) * sin_t));
	return Ap;
}

// Integrates from x to infinity, and y to infinity
double ITURP_618_14::ComplementaryBivariateNormalDistribution(double x, double y, double rho)
{
	// use negative x and y to get the "complementary" bivariate normal distribution
	QuantLib::BivariateCumulativeNormalDistributionWe04DP bivNorm(rho);
	return bivNorm(-x, -y);
}

double ITURP_618_14::CB(double P0Annual_percent, double theta_deg, double Ls_km)
{
	const double alpha = ITURP_1057_7::Qinv(P0Annual_percent/100.0);
	const double d = Ls_km * cos(radians(theta_deg));
	const double abs_d = std::abs(d);
	const double rho = 0.59*std::exp(-abs_d/31.0) + 0.41*std::exp(-abs_d/800.0);
	return ComplementaryBivariateNormalDistribution(alpha, alpha, rho);
}

double ITURP_618_14::SlantPathNonZeroRainAttenuationProb(double lat, double lon, double theta_deg,
                                                         double Ls_km, double P0Annual_percent)
{
	if (std::isnan(P0Annual_percent))
		P0Annual_percent = ITURP_837_8::AnnualProbabilityOfRain(lat, lon);

	const double C_B = CB(P0Annual_percent, theta_deg, Ls_km);
	const double P0on100 = P0Annual_percent/100.0;
	const double _1mP0on100 = 1.0 - P0on100;
	const double base = (C_B - P0on100*P0on100) / (P0on100*_1mP0on100);
	const double P = 100.0*(1.0 - _1mP0on100*std::pow(base, P0on100));

	return P;
}

double ITURP_618_14::SiteDiversityRainAttenuationOutageProb(
	double a1_dB, double f1_GHz, double theta1_deg, double lat1, double lon1, double tau1_deg,
	double a2_dB, double f2_GHz, double theta2_deg, double lat2, double lon2, double tau2_deg,
	double Prain1_percent, double hs1_km, double R001_1_mmh,
	double Prain2_percent, double hs2_km, double R001_2_mmh)
{
	if (std::isnan(Prain1_percent))
		Prain1_percent = ITURP_837_8::AnnualProbabilityOfRain(lat1, lon1);
	if (std::isnan(Prain2_percent))
		Prain2_percent = ITURP_837_8::AnnualProbabilityOfRain(lat2, lon2);
	if (std::isnan(hs1_km))
		hs1_km = ITURP_1511_3::TopographicHeight(lat1, lon1) / 1000.0;
	if (std::isnan(hs2_km))
		hs2_km = ITURP_1511_3::TopographicHeight(lat2, lon2) / 1000.0;
	if (std::isnan(R001_1_mmh))
		R001_1_mmh = ITURP_837_8::AnnualRainfallRate001(lat1, lon1);
	if (std::isnan(R001_2_mmh))
		R001_2_mmh = ITURP_837_8::AnnualRainfallRate001(lat2, lon2);

	// ITU validation tables seem to use P.1511 to calculate the separation distance between sites
	const auto [a, v, d_km] = ITURP_1511_3::GeodeticToAer(lat1, lon1, hs1_km, lat2, lon2, hs2_km);

	const double rho_r = 0.7*std::exp(-d_km/60.0) + 0.3*std::exp(-(d_km/700.0)*(d_km/700.0));
	const double rho_a = 0.94*std::exp(-d_km/30.0) + 0.06*std::exp(-(d_km/500.0)*(d_km/500.0));

	const double R1 = ITURP_1057_7::Qinv(Prain1_percent/100.0);
	const double R2 = ITURP_1057_7::Qinv(Prain2_percent/100.0);
	const double Pr = ComplementaryBivariateNormalDistribution(R1, R2, rho_r);

	const LogNormalParams ln_A1 = FitRainAttenuation(f1_GHz, theta1_deg, Prain1_percent, lat1, lon1, tau1_deg, hs1_km, R001_1_mmh);
	const double x = (std::log(a1_dB) - ln_A1.m) / ln_A1.sigma;
	const LogNormalParams ln_A2 = FitRainAttenuation(f2_GHz, theta2_deg, Prain2_percent, lat2, lon2, tau2_deg, hs2_km, R001_2_mmh);
	const double y = (std::log(a2_dB) - ln_A2.m) / ln_A2.sigma;
	const double Pa = ComplementaryBivariateNormalDistribution(x, y, rho_a);
	
	const double Pr_joint = 100.0*Pr*Pa;

	return Pr_joint;
}

ITURP_618_14::LogNormalParams ITURP_618_14::FitRainAttenuation(double f_GHz, double theta_deg, double Prain_percent, double lat,
	                                                           double lon, double tau_deg, double hs_km, double R001_mmh)
{
	static constexpr std::array<double, 16> PArray = {
		0.001, 0.002, 0.003, 0.005, // Indices 0 to 3 (used only if Prain <= 0.03)
		0.01,  0.02,  0.03,  0.05,  // Start at index 4 to use proposed values (also used in ITU validation tables)
		0.1,   0.2,   0.3,   0.5, 
		1.0,   2.0,   3.0,   5.0
	};

	double sumX = 0.0, sumY = 0.0, sumXY = 0.0, sumX2 = 0.0;
	int N = 0;

	// Start at index 0 for very dry locations, otherwise start at index 4 (0.01%)
	const size_t startIndex = (Prain_percent <= 0.03) ? 0 : 4;

	for (size_t i = startIndex; i < PArray.size(); ++i)
	{
		const double P_i = PArray[i];
		
		if (P_i >= Prain_percent) // The fit is ONLY valid for probabilities less than Prain
			break; 

		const double A_i = RainAttenuation(f_GHz, theta_deg, P_i, lat, lon, tau_deg, hs_km, R001_mmh);
		if (A_i <= 0.0) // can happen when R001_mmh = 0, can't compute std::log(A_i)
			throw std::runtime_error("Cannot perform rain attenuation fitting (attenuation <= 0 dB).");
		const double X = ITURP_1057_7::Qinv(P_i / Prain_percent);
		const double Y = std::log(A_i); // Natural log: ln(A_i)

		sumX  += X;
		sumY  += Y;
		sumXY += X * Y;
		sumX2 += X * X;
		N++;
	}

	if (N < 2)
		throw std::runtime_error("Not enough points to perform rain attenuation fitting.");

	// Standard Least-Squares Linear Regression formulas:
	const double denominator = (N * sumX2) - (sumX * sumX);

	LogNormalParams result;
	// Slope = sigma
	result.sigma = ((N * sumXY) - (sumX * sumY)) / denominator;
	// Intercept = m
	result.m     = (sumY - (result.sigma * sumX)) / N;

	return result;
}
