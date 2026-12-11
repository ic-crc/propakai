/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#include "ITURP_2108_2.h"
#include "ITURP_1057_7.h"
#include <tuple>
#include <cmath>
#include <algorithm>
#include <stdexcept>


std::tuple<double, double> ITURP_2108_2::EarthSpaceClutterLoss(double f_GHz, double theta_deg, double p_percent,
                                                               double h_m, double hm_m)
{
	static constexpr double TABLE_7[3][7] = {
		{4.9, 6.7, 2.6, 0.19, 0.0, 1.4, 74.0},    // low-rise
		{-2.6, 6.6, 2.0, 0.42, -6.7, 0.15, 97.0}, // mid-rise
		{2.4, 7.0, 1.0, 0.19, -2.7, 0.15, 98.0}   // high-rise
	};

	static constexpr double TABLE_8[3][10] = {
		{6.0, 0.07, 0.15, 5.4, -0.3, 3.2, 0.07, -27.0, 1.6, -17.0},      // low-rise
		{3.6, 0.05, 0.17, 13.0, -0.2, 3.7, 0.05, -41.0, 1.0, -21.0},     // mid-rise
		{5.0, 0.003, 0.17, 32.6, 0.012, -23.9, -0.07, -41.0, 1.0, -18.0} // high-rise
	};

	int row;
	if (hm_m <= 8.0)
		row = 0;
	else if (hm_m <= 20.0)
		row = 1;
	else
		row = 2;

	const auto& [ak, bk, ck, ac, bc, av, bv] = TABLE_7[row];
	const auto& [apk, bpk, apc, bpc1, bpc2, bpc3, bpc4, cpc, apv, bpv] = TABLE_8[row];

	const double k = std::pow((h_m + ak)/bk, ck);
	const double Ce = ac*h_m + bc;
	const double Vmax = std::min(av*h_m + bv, 100.0);
	double numerator = 1.0 - std::exp(-k*(theta_deg + Ce)/90.0);
	double denominator = 1.0 - std::exp(-k*(90.0 + Ce)/90.0);
	const double pLoS = std::max(0.0, Vmax*(numerator/denominator));

	const double kp = apk*std::exp(bpk*h_m);
	const double Cpe = std::pow(f_GHz*1.0E9, apc) + bpc1*std::exp(bpc2*h_m) + bpc3*std::exp(bpc4*h_m) + cpc;
	const double Vpmax = std::min(apv*h_m + bpv, 0.0)*std::pow(f_GHz, -0.55) + 100.0;
	numerator = 1.0 - std::exp(-kp*(theta_deg + Cpe)/90.0);
	denominator = 1.0 - std::exp(-kp*(90.0 + Cpe)/90.0);
	const double pFcLoS_given_LoS = std::max(0.0, Vpmax*(numerator/denominator));

	const double pFcLoS = pLoS*pFcLoS_given_LoS/100.0;

	double Lces;
	if (0.0 < p_percent && p_percent <= pFcLoS)
		Lces = -3.542*std::exp(-155.1*p_percent/pFcLoS) - 1.06*std::exp(-6.342*p_percent/pFcLoS);
	else if (pFcLoS < p_percent && p_percent <= pLoS)
		Lces = (6.0/(pLoS - pFcLoS))*(p_percent - pFcLoS);
	else if (pLoS < p_percent && p_percent < 100.0)
	{
		const double ln_th = std::log(1.0 + ((90.0 - theta_deg)/90.0));
		const double mu = 8.54 + 17.57*ln_th + std::pow(f_GHz, 0.63);
		const double sigma = 0.056 + 6.32*ln_th + std::pow(f_GHz, 0.19);
		const double P = (p_percent - pLoS)/(100.0 - pLoS);
		Lces = std::max(mu + sigma*ITURP_1057_7::Qinv(1.0 - P), 6.0);
	}
	else
		throw std::invalid_argument("p_percent is out of range.");

	return {Lces, pFcLoS};
}
