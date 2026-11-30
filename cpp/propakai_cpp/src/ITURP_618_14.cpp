/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#include "ITURP_618_14.h"
#include "ITURP_1057_7.h"
#include "bivariatenormal.hpp"
#include "ITURP_837_8.h"
#include <cmath>


static constexpr double radians(double deg)
{
	return deg * (3.14159265358979323846 / 180.0);
}

double ITURP_618_14::CB(double P0Annual_percent, double theta_deg, double Ls_km)
{
	const double alpha = ITURP_1057_7::Qinv(P0Annual_percent/100.0);
	const double d = Ls_km * cos(radians(theta_deg));
	const double abs_d = std::abs(d);
	const double rho = 0.59*std::exp(-abs_d/31.0) + 0.41*std::exp(-abs_d/800.0);

	// use negative alphas to get the "complementary" bivariate normal distribution
	QuantLib::BivariateCumulativeNormalDistributionWe04DP bivNorm(rho);
	return bivNorm(-alpha, -alpha);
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
