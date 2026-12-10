/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#include "ITURP_2001_6.h"
#include "ITURP_838_3.h"
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <cstddef>
#include <limits>
#include <iostream>


const DigitalMap ITURP_2001_6::s_DN_Median_map("p2001_6/DN_Median.txt",             90.0,  -1.5,   121,    0.0,  +1.5, 241,   InterpolationType::Bilinear);
const DigitalMap ITURP_2001_6::s_DN_SupSlope_map("p2001_6/DN_SupSlope.txt",         90.0,  -1.5,   121,    0.0,  +1.5, 241,   InterpolationType::Bilinear);
const DigitalMap ITURP_2001_6::s_DN_SubSlope_map("p2001_6/DN_SubSlope.txt",         90.0,  -1.5,   121,    0.0,  +1.5, 241,   InterpolationType::Bilinear);
const DigitalMap ITURP_2001_6::s_dndz_01_map("p2001_6/dndz_01.txt",                 90.0,  -1.5,   121,    0.0,  +1.5, 241,   InterpolationType::Bilinear);
const DigitalMap ITURP_2001_6::s_Esarain_Pr6_v5_map("p2001_6/Esarain_Pr6_v5.txt",   90.0,  -1.125, 161,    0.0,  +1.125, 321, InterpolationType::Bilinear);
const DigitalMap ITURP_2001_6::s_Esarain_Mt_v5_map("p2001_6/Esarain_Mt_v5.txt",     90.0,  -1.125, 161,    0.0,  +1.125, 321, InterpolationType::Bilinear);
const DigitalMap ITURP_2001_6::s_Esarain_Beta_v5_map("p2001_6/Esarain_Beta_v5.txt", 90.0,  -1.125, 161,    0.0,  +1.125, 321, InterpolationType::Bilinear);
const DigitalMap ITURP_2001_6::s_h0_map("p2001_6/h0.txt",                           90.0,  -1.5,   121,    0.0,  +1.5, 241,   InterpolationType::Bilinear);
const DigitalMap ITURP_2001_6::s_Surfwv_50_fixed_map("p2001_6/surfwv_50_fixed.txt", 90.0,  -1.5,   121,    0.0,  +1.5, 241,   InterpolationType::Bilinear);
const DigitalMap ITURP_2001_6::s_FoEs50_map("p2001_6/FoEs50.txt",                   90.0,  -1.5,   121,    0.0,  +1.5, 241,   InterpolationType::Bilinear);
const DigitalMap ITURP_2001_6::s_FoEs10_map("p2001_6/FoEs10.txt",                   90.0,  -1.5,   121,    0.0,  +1.5, 241,   InterpolationType::Bilinear);
const DigitalMap ITURP_2001_6::s_FoEs01_map("p2001_6/FoEs01.txt",                   90.0,  -1.5,   121,    0.0,  +1.5, 241,   InterpolationType::Bilinear);
const DigitalMap ITURP_2001_6::s_FoEs0dot1_map("p2001_6/FoEs0.1.txt",               90.0,  -1.5,   121,    0.0,  +1.5, 241,   InterpolationType::Bilinear);
const DigitalMap ITURP_2001_6::s_TropoClim_map("p2001_6/TropoClim.txt",             89.75, -0.5,   360, -179.75, +0.5, 720,   InterpolationType::NearestNeighbor);


static constexpr double pi = 3.14159265358979323846;

static constexpr double radians(double deg)
{
	return deg * (pi / 180.0);
}

static constexpr double degrees(double rad)
{
	return rad * (180.0 / pi);
}

static constexpr inline double pow2(double x)
{
    return x*x;
}

std::tuple<double, double, double, double, double> ITURP_2001_6::BasicTransmissionLoss(
	double f_GHz, double Tpc_percent, double latt, double lont, double latr, double lonr,
	double htg_m, double hrg_m, double Gt_dBi, double Gr_dBi, bool vpol,
	unsigned int n, const double* d_km, const double* h_mamsl, const int* z)
{
	InputValidation(f_GHz, Tpc_percent, htg_m, hrg_m, n, d_km, h_mamsl);

	const std::vector<double> lops_vec = LengthOfPathSectionsProfile(n, d_km);
	const double* lops = lops_vec.data();

	// START of Preliminary Calculations (TABLE 4)

	Table4 t4{}; // to store values from TABLE 4

	// Section 3.1
	std::tie(t4.p, t4.q) = LimitedPercentageTime(Tpc_percent);

	// Section 3.2
	t4.d = d_km[n - 1]; // path length (km)
	std::tie(t4.phi_mn, t4.phi_me) = IntermediatePathPoint(latt, lont, latr, lonr, t4.d*0.5);
	t4.hmid = MidPointGroundHeight(n, h_mamsl);
	t4.omega = FractionOfPathOverSea(t4.d, n, z, lops);

	// Section 3.3
	t4.hts = h_mamsl[0] + htg_m; // transmitter height (masl)
	t4.hrs = h_mamsl[n - 1] + hrg_m; // receiver height (masl)
	t4.hhi = std::max(t4.hts, t4.hrs); // higher antenna height (masl)
	t4.hlo = std::min(t4.hts, t4.hrs); // lower antenna height (masl)
	t4.eps_p = (t4.hhi - t4.hlo)/t4.d; // positive value of path inclination (mrad)

	// Section 3.4.1
	t4.Nd1km50 = Nd1km50(t4.phi_mn, t4.phi_me);
	t4.Nd1kmp = Nd1kmp(t4.phi_mn, t4.phi_me, t4.Nd1km50, t4.p, t4.q);

	// Section 3.4.2
	t4.Nd65m1 = Nd65m1(t4.phi_mn, t4.phi_me);

	// Section 3.5
	t4.ae = (157.0*s_RE_KM)/(157.0 + t4.Nd1km50); // median effective Earth radius (km)
	t4.cp = (157.0 + t4.Nd1kmp)/(157.0*s_RE_KM); // effective Earth curvature (1/km)
	t4.ap = 1.0/std::max(t4.cp, 1.0E-6); // effective Earth radius exceeded for p% time limited not to become infinite (km)
	t4.theta_e = t4.d/t4.ae; // Angle subtended by d km at centre of spherical Earth (rad)

	// Section 3.6
	t4.lmbda = Wavelength(f_GHz); // wavelength (m)

	// Section 3.7
	bool is_los;
	std::tie(is_los, t4.dlt, t4.dlr, t4.ilt, t4.ilr, t4.theta_t, t4.theta_r, t4.theta_tpos, t4.theta_rpos) =
		PathAndHorizonParameters(n, d_km, h_mamsl, t4.hts, t4.hrs, t4.ae, t4.lmbda);

	// Section 3.8
	std::tie(t4.hm, t4.htea, t4.hrea, t4.htep, t4.hrep) =
		EffHeightsAndRoughnessParameters(n, d_km, h_mamsl, t4.hts, t4.hrs, t4.ilt, t4.ilr);

	// Section 3.9
	std::tie(t4.dtcv, t4.drcv, t4.hcv, t4.phi_cve, t4.phi_cvn, t4.phi_tcve, t4.phi_tcvn, t4.phi_rcve, t4.phi_rcvn) =
		TroposcatterParameters(t4.d, latt, lont, latr, lonr, t4.hts, t4.hrs, t4.theta_e, t4.theta_tpos, t4.theta_rpos, t4.ae);

	// Section 3.10
	t4.gamma_o = GammaO(f_GHz);
	double Aosur;
	std::tie(Aosur, t4.Awsur, t4.Awrsur) =
		GaseousAbsorptionForSurfacePath(f_GHz, t4.d, t4.phi_mn, t4.phi_me, t4.hmid, t4.hts, t4.hrs, t4.gamma_o);
	t4.Agsur = Aosur + t4.Awsur;

	// Section 3.11
	t4.Lbfs = FreeSpaceBasicTransmissionLoss(f_GHz, t4.d, t4.hts, t4.hrs);

	// Section 4.1
	t4.Lbm1 = SubModel1(t4, f_GHz, vpol, n, d_km, h_mamsl, is_los);

	// Section 4.2
	t4.Lbm2 = SubModel2(t4, f_GHz, n, z, lops);

	// Section 4.3
	t4.Lbm3 = SubModel3(t4, f_GHz, latt, lont, latr, lonr, Gt_dBi, Gr_dBi, vpol, n, h_mamsl);

	// Section 4.4
	t4.Lbm4 = SubModel4(t4, f_GHz, latt, lont, latr, lonr);

	// END of Preliminary Calculations

	const double Lb = CombineSubModels(t4.Lbm1, t4.Lbm2, t4.Lbm3, t4.Lbm4);

	return {Lb, t4.Lbm1, t4.Lbm2, t4.Lbm3, t4.Lbm4};
}

// Parameters:
//   f_GHz       - Frequency (GHz).
//   tpc_percent - Time percentage (%).
//   htg_m       - Transmit antenna height above ground (m).
//   hrg_m       - Receive antenna height above ground (m).
//   n           - Number of points in the profiles.
//   d_km        - Distance from transmitter profile of n points (km).
//   h_mamsl     - Terrain height profile of n points (m above mean sea level).
//
// Throws:
//   std::invalid_argument if any input parameter is out of range or invalid.
void ITURP_2001_6::InputValidation(double f_GHz, double tpc_percent, double htg_m, double hrg_m,
                                   unsigned int n, const double* d_km, const double* h_mamsl)
{
	if (f_GHz < 0.03 || f_GHz > 50.0)
	{
		// warning to allow experimental use of out of range frequencies
		std::cerr << "Warning: f_GHz is out of range.\n";
	}
	if (tpc_percent < 0.0 || tpc_percent > 100.0)
		throw std::invalid_argument("Parameter 'tpc_percent' is out of range.");
	if (htg_m <= 0.0 || htg_m > 8000.0)
		throw std::invalid_argument("Parameter 'htg_m' is out of range.");
	if (hrg_m <= 0.0 || hrg_m > 8000.0)
		throw std::invalid_argument("Parameter 'hrg_m' is out of range.");
	constexpr int MAX_ALLOWED_N = 1'000'000; // sanity limit
	if (n < 3 || n > MAX_ALLOWED_N)
		throw std::invalid_argument("Invalid value for parameter 'n' (number of profile points).");
	if (d_km == nullptr)
		throw std::invalid_argument("Parameter 'd_km' (distance profile) cannot be nullptr.");
	if (h_mamsl == nullptr)
		throw std::invalid_argument("Parameter 'h_mamsl' (terrain height profile) cannot be nullptr.");
}

// Parameters:
//   n    - Number of points in the distance profile.
//   d_km - Distance from transmitter profile of n points (km).
//
// Returns:
//   Length of path sections of n points lops (km).
std::vector<double> ITURP_2001_6::LengthOfPathSectionsProfile(unsigned int n, const double* d_km)
{
	std::vector<double> lops(n);
	lops[0] = (d_km[1] - d_km[0])/2.0;
	for (unsigned int i = 1; i < n - 1; ++i)
		lops[i] = (d_km[i] - d_km[i - 1])/2.0 + (d_km[i + 1] - d_km[i])/2.0;
	lops[n - 1] = (d_km[n - 1] - d_km[n - 2])/2.0;

	return lops;
}

// ITU-R P.2001-6, Annex, Section 3.1.
//
// Parameters:
//   tpc_percent - Time percentage (%).
//
// Returns:
//   A tuple containing:
//     - p: Limited percentage of average year for which predicted basic transmission loss
//          is not exceeded (%).
//     - q: Percentage of average year for which predicted basic transmission loss is
//          exceeded, given by 100 - p (%).
std::tuple<double, double> ITURP_2001_6::LimitedPercentageTime(double tpc_percent)
{
	const double p = tpc_percent + 0.00001*((50.0 - tpc_percent)/50.0);
	const double q = 100.0 - p;

	return {p, q};
}

// ITU-R P.2001-6, Annex, Section 3.2.
//
// Parameters:
//   n       - Number of points in the terrain height profile.
//   h_mamsl - Terrain height profile of n points (m above mean sea level).
//
// Returns:
//   Ground height at mid point of path hmid (mamsl).
double ITURP_2001_6::MidPointGroundHeight(unsigned int n, const double* h_mamsl)
{
	double hmid;
	if (n % 2 == 1) // if n is odd
		// extra -1 to account for zero-based array while the rec. is 1-based
		hmid = h_mamsl[((n + 1)/2) - 1];
	else // n is even
		// extra -1 as well for same reason
		hmid = 0.5*(h_mamsl[(n/2) - 1] + h_mamsl[n/2]);

	return hmid;
}

// ITU-R P.2001-6, Annex, Section 3.2.
//
// Parameters:
//   d    - Great-circle path distance between transmit and receive antennas (km).
//   n    - Number of points in the profiles.
//   z    - Radio climatic zone profile of n points (1=Sea, 3=Coastal Land, 4=Inland).
//          Inland is assumed everywhere when z is set to nullptr.
//   lops - Length of path sections profile of n points (km).
//
// Returns:
//   Fraction of the total path over sea, omega, from 0 to 1.
double ITURP_2001_6::FractionOfPathOverSea(double d, unsigned int n, const int* z, const double* lops)
{
	double d_total_sea_km = 0.0; // aggregate length of the path sections over sea (km)
	unsigned int water_section_count = 0;

	if (z != nullptr)
	{
		for (unsigned int i = 0; i < n; ++i)
		{
			if (z[i] == 1) // 1 = Sea
			{
				d_total_sea_km += lops[i];
				water_section_count += 1;
			}
		}
	}

	double omega;
	if (water_section_count == n)
		omega = 1.0; // to make sure omega is set to exactly 1.0
	else
		omega = d_total_sea_km/d;

	return omega;
}

// ITU-R P.2001-6, Annex, Section 3.4.1.
// The median value of average refractivity gradient in the lowest 1 km of the atmosphere
// (N-Units). Numerically equal to delta N as defined in ITU-R P.452 but with opposite sign.
//
// Parameters:
//   lat - Latitude of interest (degrees).
//   lon - Longitude of interest (degrees).
//
// Returns:
//   Median average refractivity gradient Nd1km50 (N-Units).
double ITURP_2001_6::Nd1km50(double lat, double lon)
{
	const double delta_N = s_DN_Median_map.GetValue(lat, lon);
	return -delta_N;
}

// ITU-R P.2001-6, Annex, Section 3.4.1.
// Average refractivity gradient in the lowest 1 km of the atmosphere exceeded for p% of an
// average year (N-Units). Normally negative but can be zero or positive.
//
// Parameters:
//   lat     - Latitude of interest (degrees).
//   lon     - Longitude of interest (degrees).
//   nd1km50 - Median average refractivity gradient in the lowest 1 km of the atmosphere (N-Units).
//   p       - Percentage of average year for which predicted basic transmission loss is not
//             exceeded (%).
//   q       - Percentage of average year for which predicted basic transmission loss is
//             exceeded, given by 100 - p (%).
//
// Returns:
//   Average refractivity gradient Ndkmp (N-Units).
double ITURP_2001_6::Nd1kmp(double lat, double lon, double nd1km50, double p, double q)
{
	double Ndkmp;
	if (p < 50.0)
	{
		const double SdNsup = s_DN_SupSlope_map.GetValue(lat, lon);
		Ndkmp = nd1km50 + SdNsup*std::log10(0.02*p);
	}
	else
	{
		const double SdNsub = s_DN_SubSlope_map.GetValue(lat, lon);
		Ndkmp = nd1km50 - SdNsub*std::log10(0.02*q);
	}

	return Ndkmp;
}

// ITU-R P.2001-6, Annex, Section 3.4.2.
// Refractivity gradient in the lowest 65 m of the atmosphere exceeded for 1% of an average year
// (N-Units).
//
// Parameters:
//   lat - Latitude of interest (degrees).
//   lon - Longitude of interest (degrees).
//
// Returns:
//   Refractivity gradient Nd65m1 (N-Units).
double ITURP_2001_6::Nd65m1(double lat, double lon)
{
	return s_dndz_01_map.GetValue(lat, lon);
}

double ITURP_2001_6::Wavelength(double f_GHz)
{
	return 1.0E-9*s_C_MS/f_GHz;
}

// ITU-R P.2001-6, Annex, Section 3.7.
// Path classification and terminal horizon parameters.
//
// Parameters:
//   n       - Number of points in the profiles.
//   d_km    - Distance from transmitter profile of n points along the great-
//             circle radio path (km), with 3 <= n. The profile points must be spaced at equal
//             intervals of distance.
//   h_mamsl - Terrain height profile of n points (m above mean sea level).
//   hts     - Transmitter height (mamsl).
//   hrs     - Receiver height (mamsl).
//   ae      - Median effective Earth radius (km).
//   lmbda   - Wavelength (m).
//
// Returns:
//   A tuple containing:
//     - is_los:     Whether the path is LoS or NLoS.
//     - dlt:        Transmitter to horizon distance (km). For LoS paths, set to distance to
//                   point with largest knife-edge loss.
//     - dlr:        Receiver to horizon distance (km). For LoS paths, set to distance to
//                   point with largest knife-edge loss.
//     - ilt:        Profile index of transmitter horizon (zero-based).
//     - ilr:        Profile index of receiver horizon (zero-based).
//     - theta_t:    Horizon elevation angle relative to the local horizontal as viewed from
//                   transmitter (mrad).
//     - theta_r:    Horizon elevation angle relative to the local horizontal as viewed from
//                   receiver (mrad).
//     - theta_tpos: theta_t limited to be positive (not less than zero) (mrad).
//     - theta_rpos: theta_r limited to be positive (not less than zero) (mrad).
std::tuple<bool, double, double, unsigned int, unsigned int, double, double, double, double>
ITURP_2001_6::PathAndHorizonParameters(unsigned int n, const double* d_km, const double* h_mamsl,
                                       double hts, double hrs, double ae, double lmbda)
{
	const double d = d_km[n - 1];
	unsigned int im = 0;
	double dim = 0.0;

	double theta_tim = -std::numeric_limits<double>::infinity();
	for (unsigned int i = 1; i < n - 1; ++i) // excludes transmit and receive locations
	{
		const double hi = h_mamsl[i];
		const double di = d_km[i];
		const double theta_ti = (hi - hts)/di - 500.0*di/ae;
		if (theta_ti > theta_tim)
		{
			theta_tim = theta_ti;
			im = i;
			dim = di;
		}
	}

	const double theta_tr = (hrs - hts)/d - 500.0*d/ae;

	bool is_los;
	double dlt;
	double dlr;
	unsigned int ilt;
	unsigned int ilr;
	double theta_t;
	double theta_r;

	if (theta_tim < theta_tr)
	{
		// Case 1. Path is LoS
		is_los = true;
		double vmax = -std::numeric_limits<double>::infinity();
		im = 0;
		dim = 0.0;
		for (unsigned int i = 1; i < n - 1; ++i) // excludes transmit and receive locations
		{
			const double hi = h_mamsl[i];
			const double di = d_km[i];
			const double vi = (hi + 500.0*di*(d - di)/ae - (hts*(d - di) + hrs*di)/d)*std::sqrt(0.002*d/(lmbda*di*(d - di)));
			if (vi > vmax)
			{
				vmax = vi;
				im = i;
				dim = di;
			}
		}
		dlt = dim;
		dlr = d - dim;
		ilt = im;
		ilr = im;
		theta_t = theta_tr;
		theta_r = -theta_tr - 1000.0*d/ae;
	}
	else
	{
		// Case 2. Path is NLoS
		is_los = false;
		dlt = dim;
		ilt = im;
		theta_t = theta_tim;
		double theta_rim = -std::numeric_limits<double>::infinity();
		for (unsigned int i = 1; i < n - 1; ++i) // excludes transmit and receive locations
		{
			const double hi = h_mamsl[i];
			const double di = d_km[i];
			const double theta_ri = (hi - hrs)/(d - di) - 500.0*(d - di)/ae;
			if (theta_ri > theta_rim)
			{
				theta_rim = theta_ri;
				im = i;
				dim = di;
			}
		}
		dlr = d - dim;
		ilr = im;
		theta_r = theta_rim;
	}

	const double theta_tpos = std::max(theta_t, 0.0);
	const double theta_rpos = std::max(theta_r, 0.0);

	return {is_los, dlt, dlr, ilt, ilr, theta_t, theta_r, theta_tpos, theta_rpos};
}

// ITU-R P.2001-6, Annex, Section 3.8.
// Effective heights and path roughness parameter.
//
// Parameters:
//   n       - Number of points in the profiles.
//   d_km    - Distance from transmitter profile of n points along the great-
//             circle radio path (km), with 3 <= n. The profile points must be spaced at equal
//             intervals of distance.
//   h_mamsl - Terrain height profile of n points (m above mean sea level).
//   hts     - Transmitter height (mamsl).
//   hrs     - Receiver height (mamsl).
//   ilt     - Profile index of transmitter horizon (zero-based).
//   ilr     - Profile index of receiver horizon (zero-based).
//
// Returns:
//   A tuple containing:
//     - hm:   Path roughness parameter (m).
//     - htea: Effective transmitter height above smooth surface for anomalous (ducting/
//             layer-reflection) model (m).
//     - hrea: Effective receiver height above smooth surface for anomalous (ducting/
//             layer-reflection) model (m).
//     - htep: Effective transmitter height above smooth surface for diffraction model (m).
//     - hrep: Effective receiver height above smooth surface for diffraction model (m).
std::tuple<double, double, double, double, double>
ITURP_2001_6::EffHeightsAndRoughnessParameters(unsigned int n, const double* d_km, const double* h_mamsl,
                                               double hts, double hrs, unsigned int ilt, unsigned int ilr)
{
	const double d = d_km[n - 1];
	double v1 = 0.0;
	double v2 = 0.0;
	for (unsigned int i = 1; i < n; ++i)
	{
		const double di = d_km[i];
		const double dim1 = d_km[i - 1];
		const double hi = h_mamsl[i];
		const double him1 = h_mamsl[i - 1];
		v1 += (di - dim1)*(hi + him1);
		v2 += (di - dim1)*(hi*(2.0*di + dim1) + him1*(di + 2.0*dim1));
	}
	const double h_stip = (2.0*v1*d - v2)/(d*d);
	const double h_srip = (v2 - v1*d)/(d*d);

	const double h1 = h_mamsl[0];
	const double hn = h_mamsl[n - 1];
	const double h_stipa = std::min(h_stip, h1);
	const double h_sripa = std::min(h_srip, hn);
	const double m_ses = (h_sripa - h_stipa)/d;
	const double h_tea = hts - h_stipa;
	const double h_rea = hrs - h_sripa;

	double hm = -std::numeric_limits<double>::infinity();
	for (unsigned int i = ilt; i <= ilr; ++i)
	{
		const double hi = h_mamsl[i];
		const double di = d_km[i];
		const double hmi = hi - (h_stipa + m_ses*di);
		hm = std::max(hm, hmi);
	}

	double h_obs = -std::numeric_limits<double>::infinity();
	double alpha_obt = -std::numeric_limits<double>::infinity();
	double alpha_obr = -std::numeric_limits<double>::infinity();
	for (unsigned int i = 1; i < n - 1; ++i)
	{
		const double di = d_km[i];
		const double hi = h_mamsl[i];
		const double Hi = hi - (hts*(d - di) + hrs*di)/d;
		h_obs = std::max(h_obs, Hi);
		alpha_obt = std::max(alpha_obt, Hi/di);
		alpha_obr = std::max(alpha_obr, Hi/(d - di));
	}

	double h_st;
	double h_sr;
	if (h_obs <= 0.0)
	{
		h_st = h_stip;
		h_sr = h_srip;
	}
	else
	{
		const double gt = alpha_obt/(alpha_obt + alpha_obr);
		const double gr = alpha_obr/(alpha_obt + alpha_obr);
		h_st = h_stip - h_obs*gt;
		h_sr = h_srip - h_obs*gr;
	}

	if (h_st > h1)
		h_st = h1;
	if (h_sr > hn)
		h_sr = hn;

	const double h_tep = hts - h_st;
	const double h_rep = hrs - h_sr;

	return {hm, h_tea, h_rea, h_tep, h_rep};
}

// ITU-R P.2001-6, Annex, Section 3.9.
// Tropospheric-scatter path segments.
//
// Parameters:
//   d          - Path length (km).
//   latt       - Latitude of transmitter (degrees), with -90 <= latt <= 90.
//   lont       - Longitude of transmitter (degrees), with -180 <= lont <= 180.
//   latr       - Latitude of receiver (degrees), with -90 <= latr <= 90.
//   lonr       - Longitude of receiver (degrees), with -180 <= lonr <= 180.
//   hts        - Transmitter height (mamsl).
//   hrs        - Receiver height (mamsl).
//   theta_e    - Angle subtended by d km at centre of spherical Earth (rad).
//   theta_tpos - Horizon elevation angle relative to the local horizontal as viewed from
//                transmitter and limited to be positive (mrad).
//   theta_rpos - Horizon elevation angle relative to the local horizontal as viewed from
//                receiver and limited to be positive (mrad).
//   ae         - Median effective Earth radius (km).
//
// Returns:
//   A tuple containing:
//     - dtcv:     Transmitter to troposcatter common volume distance (km).
//     - drcv:     Receiver to troposcatter common volume distance (km).
//     - hcv:      Height of troposcatter common volume (mamsl).
//     - phi_cve:  Troposcatter common volume longitude (degrees).
//     - phi_cvn:  Troposcatter common volume latitude (degrees).
//     - phi_tcve: Longitude of mid-point of path segment from transmitter to the
//                 troposcatter common volume (degrees).
//     - phi_tcvn: Latitude of mid-point of path segment from transmitter to the
//                 troposcatter common volume (degrees).
//     - phi_rcve: Longitude of mid-point of path segment from receiver to the troposcatter
//                 common volume (degrees).
//     - phi_rcvn: Latitude of mid-point of path segment from receiver to the troposcatter
//                 common volume (degrees).
std::tuple<double, double, double, double, double, double, double, double, double>
ITURP_2001_6::TroposcatterParameters(double d, double latt, double lont, double latr, double lonr,
                                     double hts, double hrs, double theta_e, double theta_tpos,
                                     double theta_rpos, double ae)
{
	const double tan_rpos = std::tan(0.001*theta_rpos + 0.5*theta_e);
	const double num = d*tan_rpos - 0.001*(hts - hrs);
	const double denom = std::tan(0.001*theta_tpos + 0.5*theta_e) + tan_rpos;
	double d_tcv = num/denom;
	d_tcv = std::max(d_tcv, 0.0);
	d_tcv = std::min(d_tcv, d);
	const double d_rcv = d - d_tcv;

	const auto [phi_cvn, phi_cve] = IntermediatePathPoint(latt, lont, latr, lonr, d_tcv);
	const double h_cv = hts + 1000.0*d_tcv*std::tan(0.001*theta_tpos) + 1000.0*d_tcv*d_tcv/(2.0*ae);
	const auto [phi_tcvn, phi_tcve] = IntermediatePathPoint(latt, lont, latr, lonr, 0.5*d_tcv);
	const auto [phi_rcvn, phi_rcve] = IntermediatePathPoint(latt, lont, latr, lonr, d - 0.5*d_rcv);

	return {d_tcv, d_rcv, h_cv, phi_cve, phi_cvn, phi_tcve, phi_tcvn, phi_rcve, phi_rcvn};
}

// ITU-R P.2001-6, Annex, Section 3.11.
//
// Parameters:
//   f   - Frequency (GHz).
//   d   - Path length (km).
//   hts - Transmitter height (mamsl).
//   hrs - Receiver height (mamsl).
//
// Returns:
//   Free-space basic transmission loss Lbfs (dB).
double ITURP_2001_6::FreeSpaceBasicTransmissionLoss(double f, double d, double hts, double hrs)
{
	const double delta_h = (hts - hrs)/1000.0;
	const double dfs = std::sqrt(d*d + delta_h*delta_h);
	const double Lbfs = 92.4 + 20.0*std::log10(f) + 20.0*std::log10(dfs);

	return Lbfs;
}

// ITU-R P.2001-6, Annex, Section 3.12.
// Knife-edge diffraction loss (dB).
//
// Parameters:
//   v - Diffraction parameter.
//
// Returns:
//   Knife-edge diffraction loss (dB).
double ITURP_2001_6::J(double v)
{
	double Jv = 0.0;
	if (v > -0.78)
		Jv = 6.9 + 20.0*std::log10(std::sqrt(pow2(v - 0.1) + 1.0) + v - 0.1);

	return Jv;
}

// ITU-R P.2001-6, Annex, Section 4.1.
// Sub-model 1. Propagation close to the surface of the Earth, consisting of diffraction,
// non-ducting clear-air effects and precipitation fading.
//
// Parameters:
//   t4      - Computed values from the recommendation's TABLE 4.
//   f       - Frequency (GHz).
//   vpol    - true to indicate vertical polarization, false to indicate horizontal
//             polarization.
//   n       - Number of points in the profiles.
//   d_km    - Distance from transmitter profile of n points along the great-
//             circle radio path (km), with 3 <= n. The profile points must be spaced at equal
//             intervals of distance.
//   h_mamsl - Terrain height profile of n points (m above mean sea level).
//   is_los  - Whether the path is LoS or NLoS for median time, as determined by section 3.7.
//
// Returns:
//   Sub-model 1 basic transmission loss not exceeded for p% time Lbm1 (dB).
double ITURP_2001_6::SubModel1(const Table4& t4, double f, bool vpol, unsigned int n, const double* d_km,
                               const double* h_mamsl, bool is_los)
{
	const double Ld = DiffractionLoss(f, t4.lmbda, vpol, n, d_km, h_mamsl, t4.ap, t4.cp, t4.omega, t4.hts,
	                                  t4.hrs, t4.htep, t4.hrep);

	const double Q0ca_val = Q0ca(is_los, f, t4.d, t4.hlo, t4.eps_p, t4.Nd65m1, t4.phi_mn, t4.dlt, t4.dlr, t4.hts,
	                             t4.hrs, h_mamsl, t4.ilt, t4.ilr, t4.theta_t, t4.theta_r);

	const auto [is_rain_path, a, b, c, dr, Q0ra, kmod, alpha_mod, G, P, Fwvr] =
		PrecipitationFadingPreliminaryCalculations(f, t4.q, t4.phi_mn, t4.phi_me, t4.hlo, t4.hhi, t4.d, vpol);

	auto Qiter = [&](double A) -> double
	{
		const double q_caf = Qcaf(A, Q0ca_val);
		const double q_rain = Qrain(A, is_rain_path, a, b, c, dr, kmod, alpha_mod, G, P);
		return q_rain*(Q0ra/100.0) + q_caf*(1.0 - Q0ra/100.0);
	};

	const double A1 = Aiter(t4.q, Qiter);

	const double Lbm1 = t4.Lbfs + Ld + A1 + Fwvr*(t4.Awrsur - t4.Awsur) + t4.Agsur;

	return Lbm1;
}

// ITU-R P.2001-6, Annex, Section 4.2.
// Sub-model 2. Anomalous propagation due to stratified atmosphere, consisting of ducting and
// layer reflection.
//
// Parameters:
//   t4   - Computed values from the recommendation's TABLE 4.
//   f    - Frequency (GHz).
//   n    - Number of points in the profiles.
//   z    - Radio climatic zone profile of n points (1=Sea, 3=Coastal Land, 4=Inland).
//          Inland is assumed everywhere when z is set to nullptr.
//   lops - Length of path sections profile of n points (km).
//
// Returns:
//   Basic transmission loss not exceeded for p% time due to anomalous propagation Lbm2 (dB).
double ITURP_2001_6::SubModel2(const Table4& t4, double f, unsigned int n, const int* z, const double* lops)
{
	const auto [beta0, tau] = PointIncidenceOfDucting(t4.d, t4.phi_mn, n, z, lops); // D.2
	const auto [Ast, Asr] = SiteShieldingLosses(f, t4.dlt, t4.dlr, t4.theta_t, t4.theta_r); // D.3
	const auto [Act, Acr] = OverSeaSurfaceDuctCouplingCorrections(t4.d, n, z, lops, t4.omega, t4.dlt, t4.dlr,
	                                                              t4.hts, t4.hrs); // D.4
	const double Aac = TotalCouplingLoss(f, t4.dlt, t4.dlr, t4.omega, Ast, Asr, Act, Acr); // D.5
	const double Aad = AngularDistanceDependentLoss(f, t4.d, t4.ae, t4.dlt, t4.dlr, t4.theta_t,
	                                                t4.theta_r); // D.6
	const double Aat = DistanceAndTimeDependentLoss(t4.p, t4.q, t4.d, beta0, tau, t4.hm, t4.htea, t4.hrea,
	                                                t4.ae, t4.dlt, t4.dlr); // D.7
	const double Lba = Aac + Aad + Aat; // D.8
	const double Lbm2 = Lba + t4.Agsur;

	return Lbm2;
}

// ITU-R P.2001-6, Annex, Section 4.3.
// Sub-model 3. Propagation via atmospheric turbulence, consisting of troposcatter and
// precipitation fading for the troposcatter path.
//
// Parameters:
//   t4      - Computed values from the recommendation's TABLE 4.
//   f       - Frequency (GHz).
//   latt    - Latitude of transmitter (degrees).
//   lont    - Longitude of transmitter (degrees).
//   latr    - Latitude of receiver (degrees).
//   lonr    - Longitude of receiver (degrees).
//   gt      - Gain of transmitting antenna in the azimuthal direction of the path towards
//             the other antenna, and at the elevation angle above the local horizontal of the other
//             antenna in the case of a line-of-sight (LoS) path, otherwise of the antenna's radio
//             horizon, for median effective Earth radius (dBi).
//   gr      - Gain of receiving antenna in the azimuthal direction of the path towards
//             the other antenna, and at the elevation angle above the local horizontal of the other
//             antenna in the case of a line-of-sight (LoS) path, otherwise of the antenna's radio
//             horizon, for median effective Earth radius (dBi).
//   vpol    - true to indicate vertical polarization, false to indicate horizontal
//             polarization.
//   n       - Number of points in the terrain height profile.
//   h_mamsl - Terrain height profile of n points (m above mean sea level).
//
// Returns:
//   The sub-model 3 basic transmission loss not exceeded for p% time Lbm3 (dB).
double ITURP_2001_6::SubModel3(const Table4& t4, double f, double latt, double lont, double latr, double lonr,
                               double gt, double gr, bool vpol, unsigned int n, const double* h_mamsl)
{
	const double Lbs = TroposcatterBasicTransmissionLoss(f, t4.d, t4.p, latt, lont, latr, lonr, t4.phi_cvn,
	                                                     t4.phi_cve, t4.ae, t4.theta_e, t4.theta_t,
	                                                     t4.theta_r, gt, gr, t4.Lbfs);

	auto [is_rain_path, a, b, c, dr, Q0ra, kmod, alpha_mod, G, P, Fwvrtx] =
		PrecipitationFadingPreliminaryCalculations(f, t4.q, t4.phi_tcvn, t4.phi_tcve, t4.hts, t4.hcv, t4.dtcv, vpol);

	auto Qiter_tx = [&](double A) -> double
	{
		const double q_rain = Qrain(A, is_rain_path, a, b, c, dr, kmod, alpha_mod, G, P);
		const double q_caftropo = Qcaftropo(A);
		return q_rain*(Q0ra/100.0) + q_caftropo*(1.0 - Q0ra/100.0);
	};

	const double A2t = Aiter(t4.q, Qiter_tx);

	double Fwvrrx;
	std::tie(is_rain_path, a, b, c, dr, Q0ra, kmod, alpha_mod, G, P, Fwvrrx) =
		PrecipitationFadingPreliminaryCalculations(f, t4.q, t4.phi_rcvn, t4.phi_rcve, t4.hrs, t4.hcv, t4.drcv, vpol);

	auto Qiter_rx = [&](double A) -> double
	{
		const double q_rain = Qrain(A, is_rain_path, a, b, c, dr, kmod, alpha_mod, G, P);
		const double q_caftropo = Qcaftropo(A);
		return q_rain*(Q0ra/100.0) + q_caftropo*(1.0 - Q0ra/100.0);
	};

	const double A2r = Aiter(t4.q, Qiter_rx);

	const double A2 = (A2t*(1.0 + 0.018*t4.dtcv) + A2r*(1.0 + 0.018*t4.drcv))/(1.0 + 0.018*t4.d);

	const auto [Aos, Aws, Awrs] = GaseousAbsorptionForTroposcatterPath(f, latt, lont, latr, lonr, n, h_mamsl,
	                                                                   t4.theta_tpos, t4.theta_rpos, t4.dtcv, t4.drcv, t4.gamma_o);

	const double Ags = Aos + Aws;

	const double Lbm3 = Lbs + A2 + 0.5*(Fwvrtx + Fwvrrx)*(Awrs - Aws) + Ags;

	return Lbm3;
}

// ITU-R P.2001-6, Annex, Section 4.4.
// Sub-model 4. Propagation via sporadic-E reflection.
//
// Parameters:
//   t4   - Computed values from the recommendation's TABLE 4.
//   f    - Frequency (GHz).
//   latt - Latitude of transmitter (degrees).
//   lont - Longitude of transmitter (degrees).
//   latr - Latitude of receiver (degrees).
//   lonr - Longitude of receiver (degrees).
//
// Returns:
//   Basic transmission loss not exceeded for p% time due to sporadic-E scatter Lbm4 (dB).
double ITURP_2001_6::SubModel4(const Table4& t4, double f, double latt, double lont, double latr, double lonr)
{
	const double LbEs1 = SporadicE1HopBasicTransmissionLoss(f, t4.d, t4.p, t4.phi_mn, t4.phi_me, t4.ae,
	                                                        t4.dlt, t4.dlr, t4.theta_t, t4.theta_r);
	const double LbEs2 = SporadicE2HopBasicTransmissionLoss(f, t4.d, t4.p, latt, lont, latr, lonr, t4.ae,
	                                                        t4.dlt, t4.dlr, t4.theta_t, t4.theta_r);
	const double Lbe = SporadicEBasicTransmissionLoss(LbEs1, LbEs2);
	const double Lbm4 = Lbe;

	return Lbm4;
}

// ITU-R P.2001-6, Annex, Sections 5.1, 5.2.
//
// Parameters:
//   lbm1 - Basic transmission loss for sub-model 1 (dB).
//   lbm2 - Basic transmission loss for sub-model 2 (dB).
//   lbm3 - Basic transmission loss for sub-model 3 (dB).
//   lbm4 - Basic transmission loss for sub-model 4 (dB).
//
// Returns:
//   Combined basic transmission loss Lb (dB).
double ITURP_2001_6::CombineSubModels(double lbm1, double lbm2, double lbm3, double lbm4)
{
	const double Lm = std::min(lbm1, lbm2);
	const double Lbm12 = Lm - 10.0*std::log10(std::pow(10.0, -0.1*(lbm1 - Lm)) + std::pow(10.0, -0.1*(lbm2 - Lm)));
	const double Lb = Lm - 5.0*std::log10(std::pow(10.0, -0.2*(Lbm12 - Lm)) + std::pow(10.0, -0.2*(lbm3 - Lm)) + std::pow(10.0, -0.2*(lbm4 - Lm)));

	return Lb;
}

// ITU-R P.2001-6, Attachment A (A.1).
//
// Parameters:
//   f       - Frequency (GHz).
//   lmbda   - Wavelength (m).
//   vpol    - true to indicate vertical polarization, false to indicate horizontal
//             polarization.
//   n       - Number of points in the profiles.
//   d_km    - Distance from transmitter profile of n points along the great-
//             circle radio path (km), with 3 <= n. The profile points must be spaced at equal
//             intervals of distance.
//   h_mamsl - Terrain height profile of n points (m above mean sea level).
//   ap      - Effective Earth radius exceeded for p% time limited not to become infinite (km).
//   cp      - Effective Earth curvature (1/km).
//   omega   - Fraction of the total path over sea.
//   hts     - Transmitter height (mamsl).
//   hrs     - Receiver height (mamsl).
//   htep    - Effective transmitter height above smooth surface for diffraction model (m).
//   hrep    - Effective receiver height above smooth surface for diffraction model (m).
//
// Returns:
//   Diffraction loss not exceeded for p% time Ld (dB).
double ITURP_2001_6::DiffractionLoss(double f, double lmbda, bool vpol, unsigned int n, const double* d_km,
                                     const double* h_mamsl, double ap, double cp, double omega,
                                     double hts, double hrs, double htep, double hrep)
{
	const double d = d_km[n - 1];
	const double Ldsph = SphericalEarthDiffractionLoss(f, lmbda, vpol, d, ap, omega, htep, hrep);
	const double Ldba = BullingtonDiffractionLoss(lmbda, n, d_km, h_mamsl, cp, hts, hrs);
	const double Ldbs = BullingtonDiffractionLossForSmoothProfile(lmbda, n, d_km, ap, htep, hrep);
	const double Ld = Ldba + std::max(Ldsph - Ldbs, 0.0);

	return Ld;
}

// ITU-R P.2001-6, Attachment A (A.2).
//
// Parameters:
//   f     - Frequency (GHz).
//   lmbda - Wavelength (m).
//   vpol  - true to indicate vertical polarization, false to indicate horizontal
//           polarization.
//   d     - Path length (km).
//   ap    - Effective Earth radius exceeded for p% time limited not to become infinite (km).
//   omega - Fraction of the total path over sea.
//   htep  - Effective transmitter height above smooth surface for diffraction model (m).
//   hrep  - Effective receiver height above smooth surface for diffraction model (m).
//
// Returns:
//   The spherical-Earth diffraction loss not exceeded for p% time Ldsph (dB).
double ITURP_2001_6::SphericalEarthDiffractionLoss(double f, double lmbda, bool vpol, double d, double ap,
                                                   double omega, double htep, double hrep)
{
	const double dlos = std::sqrt(2.0*ap)*(std::sqrt(0.001*htep) + std::sqrt(0.001*hrep));
	double Ldsph;
	if (d >= dlos)
		Ldsph = FirstTermSphericalEarthDiffractionLoss(f, vpol, d, ap, omega, htep, hrep);
	else
	{
		const double msph = 250.0*d*d/(ap*(htep + hrep));
		const double csph = (htep - hrep)/(htep + hrep);
		const double bsph = 2.0*std::sqrt((msph + 1.0)/(3.0*msph))*std::cos(pi/3.0 + (1.0/3.0)*std::acos((3.0*csph/2.0)*std::sqrt(3.0*msph/std::pow(msph + 1.0, 3.0))));
		const double d1 = (d/2.0)*(1.0 + bsph);
		const double d2 = d - d1;
		const double hsph = ((htep - 500.0*d1*d1/ap)*d2 + (hrep - 500.0*d2*d2/ap)*d1)/d;
		const double hreq = 17.456*std::sqrt(d1*d2*lmbda/d);
		if (hsph > hreq)
			Ldsph = 0.0;
		else
		{
			const double aem = 500.0*pow2(d/(std::sqrt(htep) + std::sqrt(hrep)));
			const double Ldft = FirstTermSphericalEarthDiffractionLoss(f, vpol, d, aem, omega, htep, hrep);
			if (Ldft < 0.0)
				Ldsph = 0.0;
			else
				Ldsph = (1.0 - (hsph/hreq))*Ldft;
		}
	}

	return Ldsph;
}

// ITU-R P.2001-6, Attachment A (A.3).
//
// Parameters:
//   f     - Frequency (GHz).
//   vpol  - true to indicate vertical polarization, false to indicate horizontal
//           polarization.
//   d     - Path length (km).
//   adft  - Effective Earth radius (km).
//   omega - Fraction of the total path over sea.
//   htep  - Effective transmitter height above smooth surface for diffraction model (m).
//   hrep  - Effective receiver height above smooth surface for diffraction model (m).
//
// Returns:
//   First term spherical Earth diffraction loss Ldft (dB).
double ITURP_2001_6::FirstTermSphericalEarthDiffractionLoss(double f, bool vpol, double d, double adft,
                                                            double omega, double htep, double hrep)
{
	double Ldft_land = 0.0;
	double Ldft_sea = 0.0;
	if (omega != 1.0)
		Ldft_land = FirstTermSubCalculation(f, vpol, d, adft, s_EPS_R_LAND, s_SIG_LAND_SM, htep, hrep);
	if (omega != 0.0)
		Ldft_sea = FirstTermSubCalculation(f, vpol, d, adft, s_EPS_R_SEA, s_SIG_SEA_SM, htep, hrep);

	const double Ldft = omega*Ldft_sea + (1.0 - omega)*Ldft_land;

	return Ldft;
}

// ITU-R P.2001-6, Attachment A (A.3).
//
// Parameters:
//   f     - Frequency (GHz).
//   vpol  - true to indicate vertical polarization, false to indicate horizontal
//           polarization.
//   d     - Path length (km).
//   adft  - Effective Earth radius (km).
//   eps_r - Terrain relative permittivity.
//   sigma - Terrain conductivity (S/m).
//   htep  - Effective transmitter height above smooth surface for diffraction model (m).
//   hrep  - Effective receiver height above smooth surface for diffraction model (m).
//
// Returns:
//   First term spherical Earth diffraction loss Ldft (dB).
double ITURP_2001_6::FirstTermSubCalculation(double f, bool vpol, double d, double adft, double eps_r,
                                             double sigma, double htep, double hrep)
{
	double K = 0.036*std::pow(adft*f, -1.0/3.0)*std::pow(pow2(eps_r - 1.0) + pow2(18.0*sigma/f), -0.25);
	if (vpol)
		K *= std::sqrt(pow2(eps_r) + pow2(18.0*sigma/f));

	const double K2 = K*K;
	const double K4 = K2*K2;
	const double beta = (1.0 + 1.6*K2 + 0.67*K4)/(1.0 + 4.5*K2 + 1.53*K4);

	const double X = 21.88*beta*std::pow(f/(adft*adft), 1.0/3.0)*d;

	double Yt = 0.9575*beta*std::pow(f*f/adft, 1.0/3.0);
	double Yr = Yt;
	Yt *= htep;
	Yr *= hrep;

	double FX;
	if (X >= 1.6)
		FX = 11.0 + 10.0*std::log10(X) - 17.6*X;
	else
		FX = -20.0*std::log10(X) - 5.6488*std::pow(X, 1.425);

	auto G = [beta, K](double y) -> double
	{
		const double B = beta*y;
		double GY;
		if (B > 2.0)
			GY = 17.6*std::sqrt(B - 1.1) - 5.0*std::log10(B - 1.1) - 8.0;
		else
			GY = 20.0*std::log10(B + 0.1*B*B*B);

		return std::max(GY, 2.0 + 20.0*std::log10(K));
	};

	const double Ldft = -FX - G(Yt) - G(Yr);

	return Ldft;
}

// ITU-R P.2001-6, Attachment A (A.4).
//
// Parameters:
//   lmbda   - Wavelength (m).
//   n       - Number of points in the profiles.
//   d_km    - Distance from transmitter profile of n points along the great-
//             circle radio path (km), with 3 <= n. The profile points must be spaced at equal
//             intervals of distance.
//   h_mamsl - Terrain height profile of n points (m above mean sea level).
//   cp      - Effective Earth curvature (1/km).
//   hts     - Transmitter height (mamsl).
//   hrs     - Receiver height (mamsl).
//
// Returns:
//   The Bullington diffraction loss for the actual path profile Ldba (dB).
double ITURP_2001_6::BullingtonDiffractionLoss(double lmbda, unsigned int n, const double* d_km, const double* h_mamsl,
                                               double cp, double hts, double hrs)
{
	const double d = d_km[n - 1];

	double Stim = -std::numeric_limits<double>::infinity();
	for (unsigned int i = 1; i < n - 1; ++i)
	{
		const double di = d_km[i];
		const double hi = h_mamsl[i];
		Stim = std::max(Stim, (hi + 500.0*cp*di*(d - di) - hts)/di);
	}
	const double Str = (hrs - hts)/d;

	double Ldbka;
	if (Stim < Str)
	{
		// Case 1. Path is LoS for effective Earth curvature not exceeded for p% time
		double vamax = -std::numeric_limits<double>::infinity();
		for (unsigned int i = 1; i < n - 1; ++i)
		{
			const double di = d_km[i];
			const double hi = h_mamsl[i];
			vamax = std::max(vamax, (hi + 500.0*cp*di*(d - di) - (hts*(d - di) + hrs*di)/d)*std::sqrt(0.002*d/(lmbda*di*(d - di))));
		}
		Ldbka = J(vamax);
	}
	else
	{
		// Case 2. Path is NLoS for effective Earth curvature not exceeded for p% time
		double Srim = -std::numeric_limits<double>::infinity();
		for (unsigned int i = 1; i < n - 1; ++i)
		{
			const double di = d_km[i];
			const double hi = h_mamsl[i];
			Srim = std::max(Srim, (hi + 500.0*cp*di*(d - di) - hrs)/(d - di));
		}
		const double db = (hrs - hts + Srim*d)/(Stim + Srim);
		const double vb = (hts + Stim*db - (hts*(d - db) + hrs*db)/d)*std::sqrt(0.002*d/(lmbda*db*(d - db)));
		Ldbka = J(vb);
	}

	const double Ldba = Ldbka + (1.0 - std::exp(-Ldbka/6.0))*(10.0 + 0.02*d);

	return Ldba;
}

// ITU-R P.2001-6, Attachment A (A.5).
//
// Parameters:
//   lmbda - Wavelength (m).
//   n     - Number of points in the distance profile.
//   d_km  - Distance from transmitter profile of n points along the great-
//           circle radio path (km), with 3 <= n. The profile points must be spaced at equal
//           intervals of distance.
//   ap    - Effective Earth radius exceeded for p% time limited not to become infinite (km).
//   htep  - Effective transmitter height above smooth surface for diffraction model (m).
//   hrep  - Effective receiver height above smooth surface for diffraction model (m).
//
// Returns:
//   The Bullington diffraction loss for the smooth path Ldbs (dB).
double ITURP_2001_6::BullingtonDiffractionLossForSmoothProfile(double lmbda, unsigned int n, const double* d_km,
                                                               double ap, double htep, double hrep)
{
	const double d = d_km[n - 1];

	double Stim = -std::numeric_limits<double>::infinity();
	for (unsigned int i = 1; i < n - 1; ++i)
	{
		const double di = d_km[i];
		Stim = std::max(Stim, 500.0*(d - di)/ap - htep/di);
	}
	const double Str = (hrep - htep)/d;

	double Ldbks;
	if (Stim < Str)
	{
		// Case 1. Path is LoS for effective Earth radius exceeded for p% time
		double vsmax = -std::numeric_limits<double>::infinity();
		for (unsigned int i = 1; i < n - 1; ++i)
		{
			const double di = d_km[i];
			vsmax = std::max(vsmax, (500.0*di*(d - di)/ap - (htep*(d - di) + hrep*di)/d)*std::sqrt(0.002*d/(lmbda*di*(d - di))));
		}
		Ldbks = J(vsmax);
	}
	else
	{
		// Case 2. Path is NLoS for effective Earth radius exceeded for p% time
		double Srim = -std::numeric_limits<double>::infinity();
		for (unsigned int i = 1; i < n - 1; ++i)
		{
			const double di = d_km[i];
			Srim = std::max(Srim, 500.0*di/ap - hrep/(d - di));
		}
		const double db = (hrep - htep + Srim*d)/(Stim + Srim);
		const double vb = (htep + Stim*db - (htep*(d - db) + hrep*db)/d)*std::sqrt(0.002*d/(lmbda*db*(d - db)));
		Ldbks = J(vb);
	}

	const double Ldbs = Ldbks + (1.0 - std::exp(-Ldbks/6.0))*(10.0 + 0.02*d);

	return Ldbs;
}

// ITU-R P.2001-6, Attachment B (B.2).
//
// Parameters:
//   is_los  - Whether the path is LoS or NLoS for median time, as determined by section 3.7.
//   f       - Frequency (GHz).
//   d       - Path length (km).
//   hlo     - Lower antenna height (mamsl).
//   eps_p   - Positive value of path inclination (mrad).
//   nd65m1  - Refractivity gradient in the lowest 65 m of the atmosphere exceeded for 1%
//             of an average year (N-Units).
//   phi_mn  - Path mid-point latitude (degrees).
//   dlt     - Transmitter to horizon distance (km). For LoS paths, set to distance to point
//             with largest knife-edge loss.
//   dlr     - Receiver to horizon distance (km). For LoS paths, set to distance to point
//             with largest knife-edge loss.
//   hts     - Transmitter height (mamsl).
//   hrs     - Receiver height (mamsl).
//   h_mamsl - Terrain height profile of n points (m above mean sea level).
//   ilt     - Profile index of transmitter horizon (zero-based).
//   ilr     - Profile index of receiver horizon (zero-based).
//   theta_t - Horizon elevation angle relative to the local horizontal as viewed from
//             transmitter (mrad).
//   theta_r - Horizon elevation angle relative to the local horizontal as viewed from
//             receiver (mrad).
//
// Returns:
//   The notional zero-fade annual percentage time for the whole path Q0ca (%).
double ITURP_2001_6::Q0ca(bool is_los, double f, double d, double hlo, double eps_p, double nd65m1, double phi_mn,
                          double dlt, double dlr, double hts, double hrs, const double* h_mamsl,
                          unsigned int ilt, unsigned int ilr, double theta_t, double theta_r)
{
	double Q0ca_val;
	if (is_los)
		Q0ca_val = Q0caB3(f, d, hlo, eps_p, nd65m1, phi_mn);
	else
	{
		const double Q0cat = Q0caB3(f, dlt, std::min(hts, h_mamsl[ilt]), std::fabs(theta_t), nd65m1, phi_mn);
		const double Q0car = Q0caB3(f, dlr, std::min(hrs, h_mamsl[ilr]), std::fabs(theta_r), nd65m1, phi_mn);
		Q0ca_val = std::max(Q0cat, Q0car);
	}

	return Q0ca_val;
}

// ITU-R P.2001-6, Attachment B (B.3).
//
// Parameters:
//   f      - Frequency (GHz).
//   dca    - (km).
//   hca    - (mamsl).
//   eps_ca - (mrad).
//   nd65m1 - Refractivity gradient in the lowest 65 m of the atmosphere exceeded for 1%
//            of an average year (N-Units).
//   phi_mn - Path mid-point latitude (degrees).
//
// Returns:
//   The notional zero-fade annual percentage time Q0ca (%).
double ITURP_2001_6::Q0caB3(double f, double dca, double hca, double eps_ca, double nd65m1, double phi_mn)
{
	const double K = std::pow(10.0, -(4.6 + 0.0027*nd65m1));
	const double qw = K*std::pow(dca, 3.1)*std::pow(1.0 + eps_ca, -1.29)*std::pow(f, 0.8)*std::pow(10.0, -0.00089*hca);

	double Cg;
	if (std::fabs(phi_mn) <= 45.0)
		Cg = 10.5 - 5.6*std::log10(1.1 + std::pow(std::fabs(std::cos(2.0*radians(phi_mn))), 0.7)) - 2.7*std::log10(dca) + 1.7*std::log10(1.0 + eps_ca);
	else
		Cg = 10.5 - 5.6*std::log10(1.1 - std::pow(std::fabs(std::cos(2.0*radians(phi_mn))), 0.7)) - 2.7*std::log10(dca) + 1.7*std::log10(1.0 + eps_ca);

	if (Cg > 10.8)
		Cg = 10.8;

	const double Q0ca = std::pow(10.0, -0.1*Cg)*qw;

	return Q0ca;
}

// ITU-R P.2001-6, Attachment B (B.4).
// Percentage time a given clear-air fade level is exceeded on a surface path.
//
// Parameters:
//   a    - Clear-air fade (dB).
//   q0ca - The notional zero-fade annual percentage time for the whole path (%).
//
// Returns:
//   The percentage of the non-rain time a given fade in dB below the median
//   signal level is exceeded (%).
double ITURP_2001_6::Qcaf(double a, double q0ca)
{
	const double A = a;

	double Qcaf_val;
	if (A >= 0.0)
	{
		const double qt = 3.576 - 1.955*std::log10(q0ca);
		const double qa = 2.0 + (1.0 + 0.3*std::pow(10.0, -0.05*A))*std::pow(10.0, -0.016*A)*(qt + 4.3*(std::pow(10.0, -0.05*A) + A/800.0));
		Qcaf_val = 100.0*(1.0 - std::exp(-std::pow(10.0, -0.05*qa*A)*std::log(2.0)));
	}
	else
	{
		const double qs = -4.05 - 2.35*std::log10(q0ca);
		const double qe = 8.0 + (1.0 + 0.3*std::pow(10.0, 0.05*A))*std::pow(10.0, 0.035*A)*(qs + 12.0*(std::pow(10.0, 0.05*A) - A/800.0));
		Qcaf_val = 100.0*std::exp(-std::pow(10.0, 0.05*qe*A)*std::log(2.0));
	}

	return Qcaf_val;
}

// ITU-R P.2001-6, Attachment B (B.5).
// Percentage time a given clear-air fade level is exceeded on a troposcatter path.
//
// Parameters:
//   a - Clear-air fade (dB).
//
// Returns:
//   The percentage of the non-rain time a given fade in dB below the median signal level
//   is exceeded (%).
double ITURP_2001_6::Qcaftropo(double a)
{
	if (a < 0.0)
		return 100.0;
	else
		return 0.0;
}

// ITU-R P.2001-6, Annex C (C.2).
const ITURP_2001_6::TableC1Entry ITURP_2001_6::s_TABLE_C1[49] = {
	{-2400, 0.000555}, {-2300, 0.000802}, {-2200, 0.001139}, {-2100, 0.001594}, {-2000, 0.002196},
	{-1900, 0.002978}, {-1800, 0.003976}, {-1700, 0.005227}, {-1600, 0.006764}, {-1500, 0.008617},
	{-1400, 0.010808}, {-1300, 0.013346}, {-1200, 0.016225}, {-1100, 0.019419}, {-1000, 0.022881},
	{ -900, 0.026542}, { -800, 0.030312}, { -700, 0.034081}, { -600, 0.037724}, { -500, 0.041110},
	{ -400, 0.044104}, { -300, 0.046583}, { -200, 0.048439}, { -100, 0.049589}, {    0, 0.049978},
	{  100, 0.049589}, {  200, 0.048439}, {  300, 0.046583}, {  400, 0.044104}, {  500, 0.041110},
	{  600, 0.037724}, {  700, 0.034081}, {  800, 0.030312}, {  900, 0.026542}, { 1000, 0.022881},
	{ 1100, 0.019419}, { 1200, 0.016225}, { 1300, 0.013346}, { 1400, 0.010808}, { 1500, 0.008617},
	{ 1600, 0.006764}, { 1700, 0.005227}, { 1800, 0.003976}, { 1900, 0.002978}, { 2000, 0.002196},
	{ 2100, 0.001594}, { 2200, 0.001139}, { 2300, 0.000802}, { 2400, 0.000555}
};

// ITU-R P.2001-6, Annex C (C.2).
//
// Parameters:
//   f       - Frequency (GHz).
//   q       - Percentage of average year for which predicted basic transmission loss is
//             exceeded, given by 100 - p (%).
//   phi_n   - Latitude for obtaining rain climatic parameters (degrees).
//   phi_e   - Longitude for obtaining rain climatic parameters (degrees).
//   hrainlo - hrainlo and hrainhi are the heights of the ends of the path for a
//             precipitation calculation (mamsl).
//   hrainhi - hrainlo and hrainhi are the heights of the ends of the path for a
//             precipitation calculation (mamsl).
//   drain   - Length of the path for rain calculations (km).
//   vpol    - true to indicate vertical polarization, false to indicate horizontal
//             polarization.
//
// Returns:
//   A tuple containing:
//     - is_rain_path: Whether the path is classified as "rain" or "non-rain".
//     - a:            A parameter defining the cumulative distribution of rain rate.
//     - b:            A parameter defining the cumulative distribution of rain rate.
//     - c:            A parameter defining the cumulative distribution of rain rate.
//     - dr:           Path length for precipitation calculations (km).
//     - Q0ra:         Percentage of an average year in which rain occurs (%).
//     - kmod:         Modified regression coefficient.
//     - alpha_mod:    Modified regression coefficient.
//     - Gm:           Attenuation multiplier array.
//     - Pm:           Probability array.
//     - Fwvr:         Factor used to estimate the effect of additional water vapour under rainy
//                     conditions.
std::tuple<bool, double, double, double, double, double, double, double, std::vector<double>, std::vector<double>, double>
ITURP_2001_6::PrecipitationFadingPreliminaryCalculations(double f, double q, double phi_n, double phi_e,
                                                         double hrainlo, double hrainhi, double drain,
                                                         bool vpol)
{
	const double Pr6 = s_Esarain_Pr6_v5_map.GetValue(phi_n, phi_e);
	const double MT = s_Esarain_Mt_v5_map.GetValue(phi_n, phi_e);
	const double Brain = s_Esarain_Beta_v5_map.GetValue(phi_n, phi_e);
	const double h0 = s_h0_map.GetValue(phi_n, phi_e);
	const double hR = 360.0 + 1000.0*h0;
	const double hRtop = hR + 2400.0;

	if (Pr6 == 0.0 || hrainlo >= hRtop)
	{
		// "no-rain" path
		const bool is_rain_path = false;
		const double Q0ra = 0.0;
		const double Fwvr = 0.0;
		// return is_rain_path, a, b, c, dr, Q0ra, kmod, alpha_mod, Gm, Pm, Fwvr
		return {is_rain_path, 0.0, 0.0, 0.0, 0.0, Q0ra, 0.0, 0.0, {0.0}, {0.0}, Fwvr};
	}

	// "rain" path
	const bool is_rain_path = true;
	const double Mc = Brain*MT;
	const double Ms = (1.0 - Brain)*MT;
	const double Q0ra = Pr6*(1.0 - std::exp(-0.0079*Ms/Pr6));
	const double a1 = 1.09;
	const double b1 = (Mc + Ms)/(21797.0*Q0ra);
	const double c1 = 26.02*b1;
	const double Qtran = Q0ra*std::exp(a1*(2.0*b1 - c1)/(c1*c1));

	double tau;
	if (vpol)
		tau = 90.0;
	else
		tau = 0.0;

	const double eps_rain_rad = 0.001*(hrainhi - hrainlo)/drain;
	const double eps_rain_deg = degrees(eps_rain_rad);

	double k;
	double alpha;
	if (f >= 1.0)
	{
		ITURP_838_3::Coeffs coeffs = ITURP_838_3::Coefficients(f, eps_rain_deg, tau);
		k = coeffs.k;
		alpha = coeffs.alpha;
	}
	else
	{
		ITURP_838_3::Coeffs coeffs = ITURP_838_3::Coefficients(1.0, eps_rain_deg, tau);
		k = coeffs.k;
		alpha = coeffs.alpha;
		k *= f;
	}

	const double dr = std::min(drain, 300.0);
	const double drmin = std::max(dr, 1.0);

	//const double kmod = std::pow(1.763, alpha)*k*(0.6546*std::exp(-0.009516*drmin) + 0.3499*std::exp(-0.01182*drmin)); // TODO -0.01182 in P.2001-6 (may be erroneous)
	const double kmod = std::pow(1.763, alpha)*k*(0.6546*std::exp(-0.009516*drmin) + 0.3499*std::exp(-0.001182*drmin)); // TODO -0.001182 in P.2001-5 and earlier
	const double alpha_mod = (0.753 + 0.197/drmin)*alpha + 0.1572*std::exp(-0.02268*drmin) - 0.1594*std::exp(-0.0003617*drmin);

	std::vector<double> G(s_LEN_TABLE_C1, 0.0);
	std::vector<double> P(s_LEN_TABLE_C1, 0.0);
	G[0] = 1.0;

	// we will use zero-based indexes instead of 1-based
	std::size_t m = 0;
	for (int n = 0; n < s_LEN_TABLE_C1; ++n)
	{
		const double Hn = s_TABLE_C1[n].delta_h;
		const double hT = hR + Hn;
		if (hrainlo >= hT)
			continue;

		if (hrainhi > hT - 1200.0)
		{
			G[m] = PathAveragedFactor(hT, hrainlo, hrainhi);
			P[m] = s_TABLE_C1[n].prob;
			if (n < s_LEN_TABLE_C1 - 1)
				m += 1;
		}
		else
		{
			P[m] = P[m] + s_TABLE_C1[n].prob;
			G[m] = 1.0;
		}
	}

	const std::size_t M = m + 1; // +1 since we used zero-based indexes
	P.resize(M);
	G.resize(M);

	double Fwvr = 0.0;
	for (std::size_t i = 0; i < M; ++i)
		Fwvr += G[i]*P[i];

	const double Rwvr = 6.0*(std::log10(Q0ra/q)/std::log10(Q0ra/Qtran)) - 3.0;
	Fwvr *= 0.5*(1.0 + std::tanh(Rwvr));

	return {is_rain_path, a1, b1, c1, dr, Q0ra, kmod, alpha_mod, G, P, Fwvr};
}

// ITU-R P.2001-6, Annex C (C.3).
// Percentage time a given precipitation fade level is exceeded (%).
//
// Parameters:
//   attenuation  - Precipitation fade level (dB).
//   is_rain_path - Whether the path is classified as "rain" or "non-rain".
//   a            - Parameter defining the cumulative distribution of rain rate.
//   b            - Parameter defining the cumulative distribution of rain rate.
//   c            - Parameter defining the cumulative distribution of rain rate.
//   dr           - Path length for precipitation calculations (km).
//   kmod         - Modified regression coefficient.
//   alpha_mod    - Modified regression coefficient.
//   g_array      - Attenuation multiplier array.
//   p_array      - Probability array.
//
// Returns:
//   Percentage time a given precipitation fade level is exceeded (%).
double ITURP_2001_6::Qrain(double attenuation, bool is_rain_path, double a, double b, double c, double dr,
                           double kmod, double alpha_mod, const std::vector<double>& g_array, const std::vector<double>& p_array)
{
	const double A = attenuation;

	double Qrain_val;
	if (A < 0.0)
		Qrain_val = 100.0;
	else
	{
		if (is_rain_path)
		{
			const double drlim = std::max(dr, 0.001);
			Qrain_val = 0.0;
			const size_t num_elems = g_array.size();
			for (size_t i = 0; i < num_elems; ++i)
			{
				const double Gm = g_array[i];
				const double Pm = p_array[i];
				const double Rm = std::pow(A/(Gm*drlim*kmod), 1.0/alpha_mod);
				Qrain_val += Pm*std::exp(-a*Rm*(b*Rm + 1.0)/(c*Rm + 1.0));
			}
			Qrain_val *= 100.0;
		}
		else
			Qrain_val = 0.0;
	}

	return Qrain_val;
}

// ITU-R P.2001-6, Annex C (C.4).
// Melting-layer model.
//
// Parameters:
//   delta_h - Height difference relative to rain height (m).
//
// Returns:
//   Attenuation multiplier.
double ITURP_2001_6::AttenuationMultiplier(double delta_h)
{
	double gamma;
	if (0.0 < delta_h)
		gamma = 0.0;
	else if (delta_h < -1200.0)
		gamma = 1.0;
	else
	{
		const double x = 4.0*pow2(1.0 - std::exp(delta_h/70.0));
		gamma = x/(1.0 + pow2(1.0 - std::exp(-pow2(delta_h/600.0)))*(x - 1.0));
	}

	return gamma;
}

// ITU-R P.2001-6, Annex C (C.5).
//
// Parameters:
//   ht  - Rain top height (m).
//   hlo - Lower height of the path (m).
//   hhi - Higher height of the path (m).
//
// Returns:
//   The path-averaged factor G.
double ITURP_2001_6::PathAveragedFactor(double ht, double hlo, double hhi)
{
	const int slo = 1 + static_cast<int>(std::floor((ht - hlo)/100.0));
	const int shi = 1 + static_cast<int>(std::floor((ht - hhi)/100.0));

	double G;
	if (slo < 1)
		G = 0.0;
	else if (shi > 12)
		G = 1.0;
	else if (slo == shi)
		G = AttenuationMultiplier(0.5*(hlo + hhi) - ht);
	else
	{
		G = 0.0;
		const int sfirst = std::max(shi, 1);
		const int slast = std::min(slo, 12);
		for (int s = sfirst; s <= slast; ++s)
		{
			double delta_h;
			double Q;
			if (shi < s && s < slo)
			{
				delta_h = 100.0*(0.5 - s);
				Q = 100.0/(hhi - hlo);
			}
			else if (s == slo)
			{
				delta_h = 0.5*(hlo - ht - 100.0*(s - 1));
				Q = (ht - 100.0*(s - 1) - hlo)/(hhi - hlo);
			}
			else if (s == shi)
			{
				delta_h = 0.5*(hhi - ht - 100.0*s);
				Q = (hhi - (ht - 100.0*s))/(hhi - hlo);
			}
			else
				throw std::runtime_error("No matching condition.");

			const double gamma_slice = AttenuationMultiplier(delta_h);
			G = G + Q*gamma_slice;
		}
		if (slo > 12)
		{
			const double Q = (ht - 1200.0 - hlo)/(hhi - hlo);
			G = G + Q;
		}
	}

	return G;
}

// ITU-R P.2001-6, Annex D (D.1).
//
// Parameters:
//   d    - Great-circle path distance (km).
//   n    - Number of points in the profiles.
//   z    - Radio climatic zone profile of n points (1=Sea, 3=Coastal Land, 4=Inland).
//          Inland is assumed everywhere when z is set to nullptr.
//   lops - Length of path sections profile of n points (km).
//
// Returns:
//   A tuple containing:
//     - dtm: Longest continuous land (inland + coastal) section of the great-circle path (km).
//     - dlm: Longest continuous inland section of the great-circle path (km).
//
// Throws:
//   std::invalid_argument if z contains an unrecognized RadioClimaticZone value.
std::tuple<double, double> ITURP_2001_6::LongestContinuousLand(double d, unsigned int n, const int* z, const double* lops)
{
	double dtm = 0.0;
	double dlm = 0.0;

	if (z == nullptr)
	{
		dtm = d; // assumes INLAND for whole path
		dlm = d;
	}
	else
	{
		double temp_dtm = 0.0;
		double temp_dlm = 0.0;

		for (unsigned int i = 0; i < n; ++i)
		{
			if (z[i] == RadioClimaticZone::INLAND)
			{
				temp_dtm += lops[i];
				temp_dlm += lops[i];
			}
			else if (z[i] == RadioClimaticZone::COASTAL_LAND)
			{
				temp_dtm += lops[i];
				dlm = std::max(dlm, temp_dlm);
				temp_dlm = 0.0;
			}
			else if (z[i] == RadioClimaticZone::SEA)
			{
				dtm = std::max(dtm, temp_dtm);
				temp_dtm = 0.0;
				dlm = std::max(dlm, temp_dlm);
				temp_dlm = 0.0;
			}
			else
				throw std::invalid_argument("Unknown RadioClimaticZone value: " + std::to_string(z[i]));
		}

		dtm = std::max(dtm, temp_dtm);
		dlm = std::max(dlm, temp_dlm);
	}

	return {dtm, dlm};
}

// ITU-R P.2001-6, Annex D (D.2).
//
// Parameters:
//   d      - Great-circle path distance (km).
//   phi_mn - Path mid-point latitude (degrees).
//   n      - Number of points in the profiles.
//   z      - Radio climatic zone profile of n points (1=Sea, 3=Coastal Land, 4=Inland).
//            Inland is assumed everywhere when z is set to nullptr.
//   lops   - Length of path sections profile of n points (km).
//
// Returns:
//   A tuple containing:
//     - beta0: The point incidence of anomalous propagation (%), for the path centre location.
//                      location.
//     - tau:   A parameter depending on the longest inland section of the path.
std::tuple<double, double> ITURP_2001_6::PointIncidenceOfDucting(double d, double phi_mn, unsigned int n, const int* z, const double* lops)
{
	const auto [dtm, dlm] = LongestContinuousLand(d, n, z, lops);
	const double abs_phi_nm = std::fabs(phi_mn);
	const double tau = 1.0 - std::exp(-0.000412*std::pow(dlm, 2.41));
	double u1 = std::pow(std::pow(10.0, -dtm/(16.0 - 6.6*tau)) + std::pow(10.0, -(2.48 + 1.77*tau)), 0.2);
	u1 = std::min(u1, 1.0);

	double u4;
	double beta0;
	if (abs_phi_nm <= 70.0)
	{
		u4 = std::pow(10.0, (-0.935 + 0.0176*abs_phi_nm)*std::log10(u1));
		beta0 = std::pow(10.0, -0.015*abs_phi_nm + 1.67)*u1*u4;
	}
	else
	{
		u4 = std::pow(10.0, 0.3*std::log10(u1));
		beta0 = 4.17*u1*u4;
	}

	return {beta0, tau};
}

// ITU-R P.2001-6, Annex D (D.3).
//
// Parameters:
//   f       - Frequency (GHz).
//   dlt     - Transmitter to horizon distance (km). For LoS paths, set to distance to point
//             with largest knife-edge loss.
//   dlr     - Receiver to horizon distance (km). For LoS paths, set to distance to point
//             with largest knife-edge loss.
//   theta_t - Horizon elevation angle relative to the local horizontal as viewed from
//             transmitter (mrad).
//   theta_r - Horizon elevation angle relative to the local horizontal as viewed from
//             receiver (mrad).
//
// Returns:
//   A tuple containing:
//     - Ast: Transmitter site-shielding losses with respect to the duct (dB).
//     - Asr: Receiver site-shielding losses with respect to the duct (dB).
std::tuple<double, double> ITURP_2001_6::SiteShieldingLosses(double f, double dlt, double dlr, double theta_t, double theta_r)
{
	const double gtr = 0.1*dlt;
	const double grr = 0.1*dlr;
	const double theta_st = theta_t - gtr;
	const double theta_sr = theta_r - grr;

	double Ast = 0.0;
	double Asr = 0.0;
	if (theta_st > 0.0)
		Ast = 20.0*std::log10(1.0 + 0.361*theta_st*std::sqrt(f*dlt)) + 0.264*theta_st*std::pow(f, 1.0/3.0);
	if (theta_sr > 0.0)
		Asr = 20.0*std::log10(1.0 + 0.361*theta_sr*std::sqrt(f*dlr)) + 0.264*theta_sr*std::pow(f, 1.0/3.0);

	return {Ast, Asr};
}

// ITU-R P.2001-6, Annex D (D.4).
//
// Parameters:
//   d    - Great-circle path distance between transmit and receive antennas (km).
//   n    - Number of points in the profiles.
//   z    - Radio climatic zone profile of n points (1=Sea, 3=Coastal Land, 4=Inland).
//          Inland is assumed everywhere when z is set to nullptr.
//   lops - Length of path sections profile of n points (km).
//
// Returns:
//   Distance of the transmitter from the coast in the direction of the receiver (km).
double ITURP_2001_6::Dct(double d, unsigned int n, const int* z, const double* lops)
{
	if (z == nullptr)
		return d;

	double dct = 0.0;
	for (unsigned int i = 0; i < n; ++i)
	{
		if (z[i] != RadioClimaticZone::SEA)
			dct += lops[i];
		else
			break;
	}

	return dct;
}

// ITU-R P.2001-6, Annex D (D.4).
//
// Parameters:
//   d    - Great-circle path distance between transmit and receive antennas (km).
//   n    - Number of points in the profiles.
//   z    - Radio climatic zone profile of n points (1=Sea, 3=Coastal Land, 4=Inland).
//          Inland is assumed everywhere when z is set to nullptr.
//   lops - Length of path sections profile of n points (km).
//
// Returns:
//   Distance of the receiver from the coast in the direction of the transmitter (km).
double ITURP_2001_6::Dcr(double d, unsigned int n, const int* z, const double* lops)
{
	if (z == nullptr)
		return d;

	double dcr = 0.0;
	for (unsigned int i = 0; i < n; ++i)
	{
		if (z[n - 1 - i] != RadioClimaticZone::SEA)
			dcr += lops[n - 1 - i];
		else
			break;
	}

	return dcr;
}

// ITU-R P.2001-6, Annex D (D.4).
//
// Parameters:
//   d     - Great-circle path distance between transmit and receive antennas (km).
//   n     - Number of points in the profiles.
//   z     - Radio climatic zone profile of n points (1=Sea, 3=Coastal Land, 4=Inland).
//           Inland is assumed everywhere when z is set to nullptr.
//   lops  - Length of path sections profile of n points (km).
//   omega - Fraction of the total path over sea.
//   dlt   - Transmitter to horizon distance (km). For LoS paths, set to distance to point
//           with largest knife-edge loss.
//   dlr   - Receiver to horizon distance (km). For LoS paths, set to distance to point
//           with largest knife-edge loss.
//   hts   - Transmitter height (mamsl).
//   hrs   - Receiver height (mamsl).
//
// Returns:
//   A tuple containing:
//     - Act: Over-sea surface duct coupling corrections for the transmitter (dB).
//     - Acr: Over-sea surface duct coupling corrections for the receiver (dB).
std::tuple<double, double> ITURP_2001_6::OverSeaSurfaceDuctCouplingCorrections(double d, unsigned int n, const int* z, const double* lops,
                                                                               double omega, double dlt, double dlr, double hts, double hrs)
{
	double Act = 0.0;
	double Acr = 0.0;
	if (omega >= 0.75)
	{
		const double dct = Dct(d, n, z, lops);
		if (dct <= dlt && dct <= 5.0)
			Act = -3.0*std::exp(-0.25*pow2(dct))*(1.0 + std::tanh(0.07*(50.0 - hts)));

		const double dcr = Dcr(d, n, z, lops);
		if (dcr <= dlr && dcr <= 5.0)
			Acr = -3.0*std::exp(-0.25*pow2(dcr))*(1.0 + std::tanh(0.07*(50.0 - hrs)));
	}

	return {Act, Acr};
}

// ITU-R P.2001-6, Annex D (D.5).
//
// Parameters:
//   f     - Frequency (GHz).
//   dlt   - Transmitter to horizon distance (km). For LoS paths, set to distance to point
//           with largest knife-edge loss.
//   dlr   - Receiver to horizon distance (km). For LoS paths, set to distance to point
//           with largest knife-edge loss.
//   omega - Fraction of the total path over sea.
//   ast   - Transmitter site-shielding losses with respect to the duct (dB).
//   asr   - Receiver site-shielding losses with respect to the duct (dB).
//   act   - Over-sea surface duct coupling corrections for the transmitter (dB).
//   acr   - Over-sea surface duct coupling corrections for the receiver (dB).
//
// Returns:
//   Total coupling losses between the antennas and the anomalous propagation
//   mechanism (dB).
double ITURP_2001_6::TotalCouplingLoss(double f, double dlt, double dlr, double omega, double ast, double asr,
                                       double act, double acr)
{
	double Alf = 0.0;
	if (f < 0.5)
		Alf = (45.375 - 137.0*f + 92.5*f*f)*omega;

	const double Aac = 102.45 + 20.0*std::log10(f*(dlt + dlr)) + Alf + ast + asr + act + acr;

	return Aac;
}

// ITU-R P.2001-6, Annex D (D.6).
//
// Parameters:
//   f       - Frequency (GHz).
//   d       - Path length (km).
//   ae      - Median effective Earth radius (km).
//   dlt     - Transmitter to horizon distance (km). For LoS paths, set to distance to point
//             with largest knife-edge loss.
//   dlr     - Receiver to horizon distance (km). For LoS paths, set to distance to point
//             with largest knife-edge loss.
//   theta_t - Horizon elevation angle relative to the local horizontal as viewed from
//             transmitter (mrad).
//   theta_r - Horizon elevation angle relative to the local horizontal as viewed from
//             receiver (mrad).
//
// Returns:
//   Angular-distance dependent loss (dB).
double ITURP_2001_6::AngularDistanceDependentLoss(double f, double d, double ae, double dlt, double dlr,
                                                  double theta_t, double theta_r)
{
	const double gamma_d = 5.0E-5*ae*std::pow(f, 1.0/3.0);
	const double gtr = 0.1*dlt;
	const double grr = 0.1*dlr;
	const double theta_at = std::min(theta_t, gtr);
	const double theta_ar = std::min(theta_r, grr);
	const double theta_a = 1000.0*d/ae + theta_at + theta_ar;

	double Aad = 0.0;
	if (theta_a > 0.0)
		Aad = gamma_d*theta_a;

	return Aad;
}

// ITU-R P.2001-6, Annex D (D.7).
//
// Parameters:
//   p     - Percentage of average year for which predicted basic transmission loss is not
//           exceeded (%), limited to range 0.00001 <= p <= 99.99999.
//   q     - Percentage of average year for which predicted basic transmission loss is
//           exceeded, given by 100 - p (%).
//   d     - Path length (km).
//   beta0 - Point incidence of anomalous propagation (%) for the path centre location.
//   tau   - 
//   hm    - Path roughness parameter (m).
//   htea  - Effective transmitter height above smooth surface for anomalous (ducting/
//           layer-reflection) model (m).
//   hrea  - Effective receiver height above smooth surface for anomalous (ducting/
//           layer-reflection) model (m).
//   ae    - Median effective Earth radius (km).
//   dlt   - Transmitter to horizon distance (km). For LoS paths, set to distance to point
//           with largest knife-edge loss.
//   dlr   - Receiver to horizon distance (km). For LoS paths, set to distance to point
//           with largest knife-edge loss.
//
// Returns:
//   Time-dependent loss (dB).
double ITURP_2001_6::DistanceAndTimeDependentLoss(double p, double q, double d, double beta0, double tau,
                                                  double hm, double htea, double hrea, double ae, double dlt,
                                                  double dlr)
{
	const double dar = std::min(d - dlt - dlr, 40.0);
	double u3;
	if (hm > 10.0)
		u3 = std::exp(-4.6E-5*(hm - 10.0)*(43.0 + 6.0*dar));
	else
		u3 = 1.0;

	double alpha = -0.6 - 3.5E-9*std::pow(d, 3.1)*tau;
	if (alpha < -3.4)
		alpha = -3.4;

	double u2 = std::pow(500.0*d*d/(ae*pow2(std::sqrt(htea) + std::sqrt(hrea))), alpha);
	if (u2 > 1.0)
		u2 = 1.0;

	const double beta_duct = beta0*u2*u3;
	const double log_beta_duct = std::log10(beta_duct);
	const double gamma = 1.076*std::exp(-1.0E-6*std::pow(d, 1.13)*(9.51 - 4.8*log_beta_duct + 0.198*pow2(log_beta_duct)))/std::pow(2.0058 - log_beta_duct, 1.012);
	const double Aat = -12.0 + (1.2 + 0.0037*d)*std::log10(p/beta_duct) + 12.0*std::pow(p/beta_duct, gamma) + 50.0/q;

	return Aat;
}

// ITU-R P.2001-6, Attachment E.
//
// Parameters:
//   f       - Frequency (GHz).
//   d       - Path length (km).
//   p       - Percentage of average year for which predicted basic transmission loss is not
//             exceeded (%), limited to range 0.00001 <= p <= 99.99999.
//   latt    - Latitude of transmitter (degrees).
//   lont    - Longitude of transmitter (degrees).
//   latr    - Latitude of receiver (degrees).
//   lonr    - Longitude of receiver (degrees).
//   phi_cvn - Troposcatter common volume latitude (degrees).
//   phi_cve - Troposcatter common volume longitude (degrees).
//   ae      - Median effective Earth radius (km).
//   theta_e - Angle subtended by d km at centre of spherical Earth (rad).
//   theta_t - Horizon elevation angle relative to the local horizontal as viewed from
//             transmitter (mrad).
//   theta_r - Horizon elevation angle relative to the local horizontal as viewed from
//             receiver (mrad).
//   gt      - Gain of transmitting antenna in the azimuthal direction of the path towards
//             the other antenna, and at the elevation angle above the local horizontal of the other
//             antenna in the case of a line-of-sight (LoS) path, otherwise of the antenna's radio
//             horizon, for median effective Earth radius (dBi).
//   gr      - Gain of receiving antenna in the azimuthal direction of the path towards
//             the other antenna, and at the elevation angle above the local horizontal of the other
//             antenna in the case of a line-of-sight (LoS) path, otherwise of the antenna's radio
//             horizon, for median effective Earth radius (dBi).
//   lbfs    - Free-space basic transmission loss (dB).
//
// Returns:
//   The troposcatter basic transmission loss not exceeded for p% time (dB).
double ITURP_2001_6::TroposcatterBasicTransmissionLoss(double f, double d, double p, double latt, double lont,
                                                       double latr, double lonr, double phi_cvn, double phi_cve,
                                                       double ae, double theta_e, double theta_t, double theta_r,
                                                       double gt, double gr, double lbfs)
{
	int clim = static_cast<int>(s_TropoClim_map.GetValue(phi_cvn, phi_cve));
	if (clim == 0)
	{
		const int climt = static_cast<int>(s_TropoClim_map.GetValue(latt, lont));
		const int climr = static_cast<int>(s_TropoClim_map.GetValue(latr, lonr));
		if (climt != 0 && climr != 0)
			clim = std::min(climt, climr);
		else
			clim = std::max(climt, climr);
	}

	static constexpr double M_table[7] = {116.0, 129.60, 119.73, 109.30, 128.50, 119.73, 123.20};
	//static constexpr double gamma_table[7] = {20.27, 30.33, 20.27, 10.32, 30.27, 20.27, 30.27}; // TODO values from P.2001-6 (may be erroneous)
	static constexpr double gamma_table[7] = { 0.27,  0.33,  0.27,  0.32,  0.27,  0.27,  0.27}; // TODO values from P.2001-4 and earlier
	static constexpr int eq_table[7] = {7, 8, 6, 9, 10, 6, 6};

	const double M = M_table[clim];
	const double gamma = gamma_table[clim];
	const int eq = eq_table[clim];

	double theta = 1000.0*theta_e + theta_t + theta_r;
	const double H = 0.25E-3*theta*d;
	const double htrop = 0.125E-6*theta*theta*ae;
	const double LN = 20.0*std::log10(5.0 + gamma*H) + 4.34*gamma*htrop;
	const double ds = 0.001*theta*ae;

	double Y90;
	if (eq == 6)
		Y90 = -2.2 - (8.1 - 0.23*std::min(f, 4.0))*std::exp(-0.137*htrop);
	else if (eq == 7)
		Y90 = -9.5 - 3.0*std::exp(-0.137*htrop);
	else if (eq == 8)
	{
		if (ds < 100.0)
			Y90 = -8.2;
		else if (ds < 1000.0)
			Y90 = 1.006E-8*ds*ds*ds - 2.569E-5*ds*ds + 0.02242*ds - 10.2;
		else
			Y90 = -3.4;
	}
	else if (eq == 9)
	{
		if (ds < 100.0)
			Y90 = -10.845;
		else if (ds < 465.0)
			Y90 = -4.5E-7*ds*ds*ds + 4.45E-4*ds*ds - 0.122*ds - 2.645;
		else
			Y90 = -8.4;
	}
	else // eq == 10
	{
		if (ds < 100.0)
			Y90 = -11.5;
		else if (ds < 550.0)
			Y90 = -8.519E-8*ds*ds*ds + 7.444E-4*ds*ds - 4.18E-4*ds - 12.1;
		else
			Y90 = -4.0;
	}

	double C;
	if (p >= 50.0)
		C = 1.26*std::pow(-std::log10((100.0 - p)/50.0), 0.63);
	else
		C = -1.26*std::pow(-std::log10(p/50.0), 0.63);

	const double Yp = C*Y90;
	theta = std::max(theta, 1.0E-6);
	const double Ldist = std::max(10.0*std::log10(d) + 30.0*std::log10(theta) + LN, 20.0*std::log10(d) + 0.573*theta + 20.0);
	const double Lfreq = 25.0*std::log10(f) - 2.5*pow2(std::log10(0.5*f));
	const double Lcoup = 0.07*std::exp(0.055*(gt + gr));
	double Lbs = M + Lfreq + Ldist + Lcoup - Yp;
	Lbs = std::max(Lbs, lbfs);

	return Lbs;
}

// ITU-R P.2001-6, Attachment F (F.2).
//
// Parameters:
//   f       - Frequency (GHz).
//   d       - Path length (km).
//   phi_mn  - Path mid-point latitude (degrees).
//   phi_me  - Path mid-point longitude (degrees).
//   hmid    - Ground height at mid point of path (mamsl).
//   hts     - Transmitter height (mamsl).
//   hrs     - Receiver height (mamsl).
//   gamma_o - Sea-level specific attenuation due to oxygen (dB/km).
//
// Returns:
//   A tuple containing:
//     - Aosur:  Attenuation due to oxygen for the surface path (dB).
//     - Awsur:  Attenuation due to water-vapour under non-rain conditions for the surface
//               path (dB).
//     - Awrsur: Attenuation due to water-vapour under rain conditions for the surface
//               path (dB).
std::tuple<double, double, double> ITURP_2001_6::GaseousAbsorptionForSurfacePath(double f, double d, double phi_mn, double phi_me,
                                                                                 double hmid, double hts, double hrs, double gamma_o)
{
	const double rho_sur = s_Surfwv_50_fixed_map.GetValue(phi_mn, phi_me);
	const double hsur = hmid;
	const double gamma_w = GammaW(f, hsur, rho_sur);
	const double rho_surr = RhoSurr(hsur, rho_sur);
	const double gamma_wr = GammaW(f, hsur, rho_surr);
	const double hrho = 0.5*(hts + hrs);
	const double Aosur = gamma_o*d*std::exp(-hrho/5000.0);
	const double exp_hrho_2000 = std::exp(-hrho/2000.0);
	const double Awsur = gamma_w*d*exp_hrho_2000;
	const double Awrsur = gamma_wr*d*exp_hrho_2000;

	return {Aosur, Awsur, Awrsur};
}

// ITU-R P.2001-6, Attachment F (F.3).
// Gaseous absorption for a troposcatter path.
//
// Parameters:
//   f          - Frequency (GHz).
//   latt       - Latitude of transmitter (degrees).
//   lont       - Longitude of transmitter (degrees).
//   latr       - Latitude of receiver (degrees).
//   lonr       - Longitude of receiver (degrees).
//   n          - Number of points in the terrain height profile.
//   h_mamsl    - Terrain height profile of n points (m above mean sea level).
//   theta_tpos - Horizon elevation angle relative to the local horizontal as viewed from
//                transmitter and limited to be positive (mrad).
//   theta_rpos - Horizon elevation angle relative to the local horizontal as viewed from
//                receiver and limited to be positive (mrad).
//   dtcv       - Transmitter to troposcatter common volume distance (km).
//   drcv       - Receiver to troposcatter common volume distance (km).
//   gamma_o    - Sea-level specific attenuation due to oxygen (dB/km).
//
// Returns:
//   A tuple containing:
//     - Aos:  Attenuation due to oxygen for the complete troposcatter path (dB).
//     - Aws:  Attenuation due to water vapour under non-rain condition for the complete
//             troposcatter path (dB).
//     - Awrs: Attenuation due to water vapour under rain condition for the complete
//             troposcatter path (dB).
std::tuple<double, double, double> ITURP_2001_6::GaseousAbsorptionForTroposcatterPath(double f, double latt, double lont, double latr,
                                                                                      double lonr, unsigned int n, const double* h_mamsl,
                                                                                      double theta_tpos, double theta_rpos, double dtcv,
                                                                                      double drcv, double gamma_o)
{
	double rho_sur = s_Surfwv_50_fixed_map.GetValue(latt, lont);
	const auto [Aotcv, Awtcv, Awrtcv] = GaseousAbsorptionForTcvTroposcatterPath(
		f, h_mamsl[0], rho_sur, theta_tpos, dtcv, gamma_o);

	rho_sur = s_Surfwv_50_fixed_map.GetValue(latr, lonr);
	const auto [Aorcv, Awrcv, Awrrcv] = GaseousAbsorptionForTcvTroposcatterPath(
		f, h_mamsl[n - 1], rho_sur, theta_rpos, drcv, gamma_o);

	const double Aos = Aotcv + Aorcv;
	const double Aws = Awtcv + Awrcv;
	const double Awrs = Awrtcv + Awrrcv;

	return {Aos, Aws, Awrs};
}

// ITU-R P.2001-6, Attachment F (F.4).
// Gaseous absorption for terminal/common-volume troposcatter path.
//
// Parameters:
//   f          - Frequency (GHz).
//   hsur       - Terrain height (mamsl).
//   rho_sur    - Surface water-vapour density under non-rain conditions (g/m3).
//   theta_elev - Elevation angle of path (mrad).
//   dcv        - Horizontal distance to the common volume (km).
//   gamma_o    - Sea-level specific attenuation due to oxygen (dB/km).
//
// Returns:
//   A tuple containing:
//     - Ao:  Attenuation due to oxygen for the terminal/common-volume troposcatter path (dB).
//     - Aw:  Attenuation due to water vapour under non-rain condition for the terminal/
//            common-volume troposcatter path (dB).
//     - Awr: Attenuation due to water vapour under rain condition for the terminal/
//            common-volume troposcatter path (dB).
std::tuple<double, double, double> ITURP_2001_6::GaseousAbsorptionForTcvTroposcatterPath(double f, double hsur, double rho_sur,
                                                                                         double theta_elev, double dcv, double gamma_o)
{
	const double gamma_w = GammaW(f, hsur, rho_sur);
	const double rho_surr = RhoSurr(hsur, rho_sur);
	const double gamma_wr = GammaW(f, hsur, rho_surr);

	const double s = std::sin(0.001*theta_elev);
	const double do_val = 5.0/(0.65*s + 0.35*std::sqrt(s*s + 0.00304));
	const double dw = 2.0/(0.65*s + 0.35*std::sqrt(s*s + 0.00122));

	const double deo = do_val*(1.0 - std::exp(-dcv/do_val))*std::exp(-hsur/5000.0);
	const double dew = dw*(1.0 - std::exp(-dcv/dw))*std::exp(-hsur/2000.0);

	const double Ao = gamma_o*deo;
	const double Aw = gamma_w*dew;
	const double Awr = gamma_wr*dew;

	return {Ao, Aw, Awr};
}

// ITU-R P.2001-6, Attachment F (F.5).
//
// Parameters:
//   hsur    - Terrain height for location of interest (mamsl).
//   rho_sur - Surface water-vapour density for location of interest (g/m3). Values may
//             be obtained from the data file surfwv_50_fixed.txt.
//
// Returns:
//   Surface water-vapour density under rain conditions (g/m3).
double ITURP_2001_6::RhoSurr(double hsur, double rho_sur)
{
	double rho_surr;
	if (hsur <= 2600.0)
		rho_surr = rho_sur + 0.4 + 0.0003*hsur;
	else
		rho_surr = rho_sur + 5.0*std::exp(-hsur/1800.0);

	return rho_surr;
}

// ITU-R P.2001-6, Attachment F (F.6).
//
// Parameters:
//   f - Frequency (GHz).
//
// Returns:
//   Sea-level specific attenuation due to oxygen (dB/km).
double ITURP_2001_6::GammaO(double f)
{
	const double f2 = f*f;
	const double gamma_o = (7.2/(f2 + 0.34) + 0.62/(std::pow(54.0 - f, 1.16) + 0.83))*f2*1.0E-3;

	return gamma_o;
}

// ITU-R P.2001-6, Attachment F (F.6).
//
// Parameters:
//   f       - Frequency (GHz).
//   hsur    - Terrain height for location of interest (mamsl).
//   rho_sur - Surface water-vapour density for location of interest (g/m3). Values may
//             be obtained from the data file surfwv_50_fixed.txt.
//
// Returns:
//   Sea-level specific attenuation due to water-vapour (dB/km).
double ITURP_2001_6::GammaW(double f, double hsur, double rho_sur)
{
	const double rho_sea = rho_sur*std::exp(hsur/2000.0);
	const double eta = 0.955 + 0.006*rho_sea;
	const double gamma_w = (0.046 + 0.0019*rho_sea + (3.98*eta/(pow2(f - 22.235) + 9.42*pow2(eta)))*(1.0 + pow2((f - 22.0)/(f + 22.0))))*f*f*rho_sea*1.0E-4;

	return gamma_w;
}

// ITU-R P.2001-6, Attachment G (G.1).
//
// Parameters:
//   p   - Percentage of average year for which predicted basic transmission loss is not
//         exceeded (%), limited to range 0.00001 <= p <= 99.99999.
//   lat - Latitude of interest (degrees).
//   lon - Longitude of interest (degrees).
//
// Returns:
//   foEs (MHz).
double ITURP_2001_6::FoEs(double p, double lat, double lon)
{
	double p1;
	double p2;
	const DigitalMap* map1;
	const DigitalMap* map2;

	if (p < 1.0)
	{
		p1 = 0.1;
		p2 = 1.0;
		map1 = &s_FoEs0dot1_map;
		map2 = &s_FoEs01_map;
	}
	else if (p <= 10.0)
	{
		p1 = 1.0;
		p2 = 10.0;
		map1 = &s_FoEs01_map;
		map2 = &s_FoEs10_map;
	}
	else
	{
		p1 = 10.0;
		p2 = 50.0;
		map1 = &s_FoEs10_map;
		map2 = &s_FoEs50_map;
	}

	const double foEs1 = map1->GetValue(lat, lon);
	const double foEs2 = map2->GetValue(lat, lon);
	const double foEs = foEs1 + (foEs2 - foEs1)*(std::log10(p/p1)/std::log10(p2/p1));

	return foEs;
}

// ITU-R P.2001-6, Attachment G (G.2).
//
// Parameters:
//   f       - Frequency (GHz).
//   d       - Path length (km).
//   p       - Percentage of average year for which predicted basic transmission loss is not
//             exceeded (%), limited to range 0.00001 <= p <= 99.99999.
//   phi_mn  - Path mid-point latitude (degrees).
//   phi_me  - Path mid-point longitude (degrees).
//   ae      - Median effective Earth radius (km).
//   dlt     - Transmitter to horizon distance (km). For LoS paths, set to distance to point
//             with largest knife-edge loss.
//   dlr     - Receiver to horizon distance (km). For LoS paths, set to distance to point
//             with largest knife-edge loss.
//   theta_t - Horizon elevation angle relative to the local horizontal as viewed from
//             transmitter (mrad).
//   theta_r - Horizon elevation angle relative to the local horizontal as viewed from
//             receiver (mrad).
//
// Returns:
//   Sporadic-E 1-hop basic transmission loss (dB).
double ITURP_2001_6::SporadicE1HopBasicTransmissionLoss(double f, double d, double p, double phi_mn,
                                                        double phi_me, double ae, double dlt, double dlr,
                                                        double theta_t, double theta_r)
{
	const double foEs = FoEs(p, phi_mn, phi_me);
	const double gamma1 = (40.0/(1.0 + (d/130.0) + pow2(d/250.0)) + 0.2*pow2(d/2600.0))*pow2(1000.0*f/foEs) + std::exp((d - 1660.0)/280.0);
	const double hes = 120.0;
	const double l1 = 2.0*std::sqrt(ae*ae + pow2(ae + hes) - 2.0*ae*(ae + hes)*std::cos(d/(2.0*ae)));
	const double Lbfs1 = 92.4 + 20.0*std::log10(f) + 20.0*std::log10(l1);
	const double alpha1 = d/(2.0*ae);
	const double eps_r1 = 0.5*pi - std::atan(ae*std::sin(alpha1)/(hes + ae*(1.0 - std::cos(alpha1)))) - alpha1;
	const double delta_1t = 0.001*theta_t - eps_r1;
	const double delta_1r = 0.001*theta_r - eps_r1;

	auto v1 = [](double f_val, double dl, double delta, double theta) -> double
	{
		const double v1_val = 3.651*std::sqrt(1000.0*f_val*dl*(1.0 - std::cos(delta))/std::cos(0.001*theta));
		if (delta >= 0.0)
			return v1_val;
		else
			return -v1_val;
	};

	const double v1t = v1(f, dlt, delta_1t, theta_t);
	const double v1r = v1(f, dlr, delta_1r, theta_r);
	const double Lp1t = J(v1t);
	const double Lp1r = J(v1r);
	const double LbEs1 = Lbfs1 + gamma1 + Lp1t + Lp1r;

	return LbEs1;
}

// ITU-R P.2001-6, Attachment G (G.3).
//
// Parameters:
//   f       - Frequency (GHz).
//   d       - Path length (km).
//   p       - Percentage of average year for which predicted basic transmission loss is not
//             exceeded (%), limited to range 0.00001 <= p <= 99.99999.
//   latt    - Latitude of transmitter (degrees).
//   lont    - Longitude of transmitter (degrees).
//   latr    - Latitude of receiver (degrees).
//   lonr    - Longitude of receiver (degrees).
//   ae      - Median effective Earth radius (km).
//   dlt     - Transmitter to horizon distance (km). For LoS paths, set to distance to point
//             with largest knife-edge loss.
//   dlr     - Receiver to horizon distance (km). For LoS paths, set to distance to point
//             with largest knife-edge loss.
//   theta_t - Horizon elevation angle relative to the local horizontal as viewed from
//             transmitter (mrad).
//   theta_r - Horizon elevation angle relative to the local horizontal as viewed from
//             receiver (mrad).
//
// Returns:
//   Sporadic-E 2-hop basic transmission loss (dB).
double ITURP_2001_6::SporadicE2HopBasicTransmissionLoss(double f, double d, double p, double latt,
                                                        double lont, double latr, double lonr, double ae,
                                                        double dlt, double dlr, double theta_t, double theta_r)
{
	const auto [lat025, lon025] = IntermediatePathPoint(latt, lont, latr, lonr, 0.25*d);
	const auto [lat075, lon075] = IntermediatePathPoint(latt, lont, latr, lonr, 0.75*d);
	const double foEs025 = FoEs(p, lat025, lon025);
	const double foEs075 = FoEs(p, lat075, lon075);
	const double foEs2h = std::min(foEs025, foEs075);

	const double gamma2 = (40.0/(1.0 + (d/260.0) + pow2(d/500.0)) + 0.2*pow2(d/5200.0))*pow2(1000.0*f/foEs2h) + std::exp((d - 3220.0)/560.0);
	const double hes = 120.0;
	const double l2 = 4.0*std::sqrt(ae*ae + pow2(ae + hes) - 2.0*ae*(ae + hes)*std::cos(d/(4.0*ae)));
	const double Lbfs2 = 92.4 + 20.0*std::log10(f) + 20.0*std::log10(l2);
	const double alpha2 = d/(4.0*ae);
	const double eps_r2 = 0.5*pi - std::atan(ae*std::sin(alpha2)/(hes + ae*(1.0 - std::cos(alpha2)))) - alpha2;
	const double delta_2t = 0.001*theta_t - eps_r2;
	const double delta_2r = 0.001*theta_r - eps_r2;

	auto v2 = [](double f_val, double dl, double delta, double theta) -> double
	{
		const double v1 = 3.651*std::sqrt(1000.0*f_val*dl*(1.0 - std::cos(delta))/std::cos(0.001*theta));
		if (delta >= 0.0)
			return v1;
		else
			return -v1;
	};

	const double v2t = v2(f, dlt, delta_2t, theta_t);
	const double v2r = v2(f, dlr, delta_2r, theta_r);
	const double Lp2t = J(v2t);
	const double Lp2r = J(v2r);
	const double LbEs2 = Lbfs2 + gamma2 + Lp2t + Lp2r;

	return LbEs2;
}

// ITU-R P.2001-6, Attachment G (G.4).
//
// Parameters:
//   lbes1 - Sporadic-E 1-hop basic transmission loss (dB).
//   lbes2 - Sporadic-E 2-hop basic transmission loss (dB).
//
// Returns:
//   Basic sporadic-E transmission loss (dB).
double ITURP_2001_6::SporadicEBasicTransmissionLoss(double lbes1, double lbes2)
{
	double Lbe;
	if (lbes1 < lbes2 - 20.0)
		Lbe = lbes1;
	else if (lbes2 < lbes1 - 20.0)
		Lbe = lbes2;
	else
		Lbe = -10.0*std::log10(std::pow(10.0, -0.1*lbes1) + std::pow(10.0, -0.1*lbes2));

	return Lbe;
}

double ITURP_2001_6::PathLengthKm(double lat0, double lon0, double lat1, double lon1)
{
	const double lat0_rad = radians(lat0);
	const double lon0_rad = radians(lon0);
	const double lat1_rad = radians(lat1);
	const double lon1_rad = radians(lon1);
	double x = (std::sin(lat0_rad)*std::sin(lat1_rad)) + (std::cos(lat0_rad)*std::cos(lat1_rad)*std::cos(lon1_rad-lon0_rad));

	// Clamp to [-1.0, 1.0] to prevent std::acos from returning NaN
	x = std::clamp(x, -1.0, 1.0); 

	return std::acos(x)*s_RE_KM;
}

double ITURP_2001_6::Bearing(double lat0, double lon0, double lat1, double lon1)
{
	const double phi_tn = radians(lat0);
	const double sin_phi_tn = std::sin(phi_tn);
	const double cos_phi_tn = std::cos(phi_tn);
	const double phi_te = radians(lon0);

	const double phi_rn = radians(lat1);
	const double sin_phi_rn = std::sin(phi_rn);
	const double cos_phi_rn = std::cos(phi_rn);
	const double phi_re = radians(lon1);

	const double delta_lon = phi_re - phi_te;
	const double r = (sin_phi_tn*sin_phi_rn) + (cos_phi_tn*cos_phi_rn*std::cos(delta_lon));
	const double x1 = sin_phi_rn - (r*sin_phi_tn);
	const double y1 = cos_phi_tn*cos_phi_rn*std::sin(delta_lon);

	double Bt2r;
	if (std::fabs(x1) < 1.0E-9 && std::fabs(y1) < 1.0E-9)
		Bt2r = phi_re;
	else
		Bt2r = std::atan2(y1, x1);

	double bearing_deg = degrees(Bt2r);
	if (bearing_deg < 0.0)
		bearing_deg += 360.0;

	return bearing_deg;
}

std::pair<double, double> ITURP_2001_6::IntermediatePathPoint(double lat0, double lon0, double lat1, double lon1, double dist_km)
{
	const double phi_tn = radians(lat0);
	const double sin_phi_tn = std::sin(phi_tn);
	const double cos_phi_tn = std::cos(phi_tn);
	const double phi_te = radians(lon0);

	const double phi_rn = radians(lat1);
	const double sin_phi_rn = std::sin(phi_rn);
	const double cos_phi_rn = std::cos(phi_rn);
	const double phi_re = radians(lon1);

	const double phi_pnt = dist_km/s_RE_KM;
	const double sin_phi_pnt = std::sin(phi_pnt);
	const double cos_phi_pnt = std::cos(phi_pnt);

	const double delta_lon = phi_re - phi_te;
	const double r = (sin_phi_tn*sin_phi_rn) + (cos_phi_tn*cos_phi_rn*std::cos(delta_lon));
	const double x1 = sin_phi_rn - (r*sin_phi_tn);
	const double y1 = cos_phi_tn*cos_phi_rn*std::sin(delta_lon);

	double Bt2r;
	if (std::fabs(x1) < 1.0E-9 && std::fabs(y1) < 1.0E-9)
		Bt2r = phi_re;
	else
		Bt2r = std::atan2(y1, x1);

	double s = (sin_phi_tn*cos_phi_pnt) + (cos_phi_tn*sin_phi_pnt*std::cos(Bt2r));
	const double phi_pntn = std::asin(s);
	const double x2 = cos_phi_pnt - (s*sin_phi_tn);
	const double y2 = cos_phi_tn*sin_phi_pnt*std::sin(Bt2r);

	double phi_pnte;
	if (std::fabs(x2) < 1.0E-9 && std::fabs(y2) < 1.0E-9)
		phi_pnte = Bt2r;
	else
		phi_pnte = phi_te + std::atan2(y2, x2);

	const double interm_lat = degrees(phi_pntn);
	double interm_lon = degrees(phi_pnte);

	if (interm_lon < -180.0)
		interm_lon += 360.0;
	if (interm_lon > 180.0)
		interm_lon -= 360.0;

	return {interm_lat, interm_lon};
}

// ITU-R P.2001-6, Attachment I (I.2).
// Iterative procedure to invert a cumulative distribution function.
//
// Parameters:
//   q     - Exceedence time percentage (%).
//   qiter - The cumulative distribution function: double(double).
//   ainit - Initial value of trial (dB). Default is 10.0.
//   aacc  - Absolute accuracy of Aiter (dB). Default is 0.01.
//
// Returns:
//   Attenuation level for the propagation mechanism (dB).
double ITURP_2001_6::Aiter(double q, const std::function<double(double)>& qiter, double ainit, double aacc)
{
	double Ahigh = ainit/2.0;
	double Alow = -ainit/2.0;
	double Astep = ainit;
	double qhigh = qiter(Ahigh);
	double qlow = qiter(Alow);

	// Stage 1: initial search range iteration
	int iter_count = 0;
	while (iter_count <= 10)
	{
		if (q < qhigh)
		{
			Alow = Ahigh;
			qlow = qhigh;
			Astep = 2.0*Astep;
			Ahigh = Ahigh + Astep;
			qhigh = qiter(Ahigh);
		}
		else if (q > qlow)
		{
			Ahigh = Alow;
			qhigh = qlow;
			Astep = 2.0*Astep;
			Alow = Alow - Astep;
			qlow = qiter(Alow);
		}
		else
			break;

		iter_count += 1;
	}

	// Stage 2: binary search
	double Atry = 0.5*(Alow + Ahigh);
	const int niter = static_cast<int>(std::ceil(3.32*std::log10(Astep/aacc)));
	iter_count = 0;
	while (iter_count <= niter)
	{
		const double qtry = qiter(Atry);
		if (qtry < q)
			Ahigh = Atry;
		else
			Alow = Atry;

		Atry = 0.5*(Alow + Ahigh);
		iter_count += 1;
	}

	return Atry;
}
