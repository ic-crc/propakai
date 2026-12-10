/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#pragma once
#include "DigitalMap.h"
#include <utility>
#include <functional>
#include <tuple>
#include <vector>


class ITURP_2001_6
{
public:
	enum RadioClimaticZone : int
	{
		COASTAL_LAND = 3,
		INLAND       = 4,
		SEA          = 1
	};

	/**
	 * @brief Calculates the basic transmission loss (dB) not exceeded for Tpc_percent time.
	 * 
	 * @param f_GHz Frequency (GHz), with 0.03 <= f_GHz <= 50.
	 * @param Tpc_percent Percentage of average year for which the predicted basic transmission
	 *        loss is not exceeded (%), with 0 <= Tpc_percent <= 100.0.
	 * @param latt Latitude of transmitter (degrees), with -90 <= latt <= 90.
	 * @param lont Longitude of transmitter (degrees), with -180 <= lont <= 180.
	 * @param latr Latitude of receiver (degrees), with -90 <= latr <= 90.
	 * @param lonr Longitude of receiver (degrees), with -180 <= lonr <= 180.
	 * @param htg_m Height of electrical centre of transmitting antenna above ground (m), with
	 *        0 < htg_m <= 8000.
	 * @param hrg_m Height of electrical centre of receiving antenna above ground (m), with
	 *        0 < hrg_m <= 8000.
	 * @param Gt_dBi Gain of transmitting antenna in the azimuthal direction of the path towards
	 *        the other antenna, and at the elevation angle above the local horizontal of the other
	 *        antenna in the case of a line-of-sight (LoS) path, otherwise of the antenna's radio
	 *        horizon, for median effective Earth radius (dBi).
	 * @param Gr_dBi Gain of receiving antenna in the azimuthal direction of the path towards
	 *        the other antenna, and at the elevation angle above the local horizontal of the other
	 *        antenna in the case of a line-of-sight (LoS) path, otherwise of the antenna's radio
	 *        horizon, for median effective Earth radius (dBi).
	 * @param vpol true to indicate vertical polarization, false to indicate horizontal
	 *        polarization.
	 * @param n Number of points in the path profiles, with 3 <= n.
	 * @param d_km Distance from transmitter profile of n points along the great-circle radio path
	 *        (km), with 3 <= n. The profile points must be spaced at equal intervals of distance.
	 * @param h_mamsl Terrain height profile of n points (m above mean sea level).
	 * @param z Radio climatic zone profile of n points (1=Sea, 3=Coastal Land, 4=Inland).
	 *        Inland is assumed everywhere when z is set to nullptr.
	 * @return std::tuple<double, double, double, double, double> A tuple containing:
	 *         - Lb:   The basic transmission loss (dB) not exceeded for Tpc_percent time (dB).
	 *         - Lbm1: The sub-model 1 basic transmission loss not exceeded for Tpc_percent time
	 *                 (dB). Propagation close to the surface of the Earth, consisting of diffraction,
	 *                 non-ducting clear-air effects and precipitation fading.
	 *         - Lbm2: The sub-model 2 basic transmission loss not exceeded for Tpc_percent time
	 *                 (dB). Anomalous propagation due to stratified atmosphere, consisting of ducting
	 *                 and layer reflection.
	 *         - Lbm3: The sub-model 3 basic transmission loss not exceeded for Tpc_percent time
	 *                 (dB). Propagation via atmospheric turbulence, consisting of troposcatter and
	 *                 precipitation fading for the troposcatter path.
	 *         - Lbm4: The sub-model 4 basic transmission loss not exceeded for Tpc_percent time
	 *                 (dB). Propagation via sporadic-E reflection.
	 */
	static std::tuple<double, double, double, double, double>
	BasicTransmissionLoss(double f_GHz, double Tpc_percent, double latt, double lont, double latr, double lonr,
	                      double htg_m, double hrg_m, double Gt_dBi, double Gr_dBi, bool vpol,
	                      unsigned int n, const double* d_km, const double* h_mamsl, const int* z = nullptr);

	/**
	 * @brief ITU-R P.2001-6, Attachment H (H.2).
	 * 
	 * Calculates the great-circle path length between two points on the surface of the Earth (km).
	 * 
	 * @param lat0 Latitude of first point (degrees), with -90 <= lat0 <= 90.
	 * @param lon0 Longitude of first point (degrees), with -180 <= lon0 <= 180.
	 * @param lat1 Latitude of second point (degrees), with -90 <= lat1 <= 90.
	 * @param lon1 Longitude of second point (degrees), with -180 <= lon1 <= 180.
	 * @return double The great-circle path length between two points on the surface of the Earth (km).
	 */
	static double PathLengthKm(double lat0, double lon0, double lat1, double lon1);

	/**
	 * @brief ITU-R P.2001-6, Attachment H (H.2).
	 * 
	 * Calculates the bearing of the great-circle path between two points on the surface of the Earth, in degrees.
	 * 
	 * @param lat0 Latitude of first point (degrees), with -90 <= lat0 <= 90.
	 * @param lon0 Longitude of first point (degrees), with -180 <= lon0 <= 180.
	 * @param lat1 Latitude of second point (degrees), with -90 <= lat1 <= 90.
	 * @param lon1 Longitude of second point (degrees), with -180 <= lon1 <= 180.
	 * @return double The bearing of the great-circle path from the first point towards the second point (degrees), 
	 *         with 0 <= bearing <= 360. Corresponds to the angle between due north at the first point eastwards 
	 *         (clockwise) to the direction of the path.
	 */
	static double Bearing(double lat0, double lon0, double lat1, double lon1);

	/**
	 * @brief ITU-R P.2001-6, Attachment H (H.3).
	 * 
	 * Calculates the latitude and longitude of any point along a great-circle path on the surface of the Earth.
	 * 
	 * @param lat0 Latitude at the first end of the path (degrees), with -90 <= lat0 <= 90.
	 * @param lon0 Longitude at the first end of the path (degrees), with -180 <= lon0 <= 180.
	 * @param lat1 Latitude at the second end of the path (degrees), with -90 <= lat1 <= 90.
	 * @param lon1 Longitude at the second end of the path (degrees), with -180 <= lon1 <= 180.
	 * @param dist_km Great-circle distance of an intermediate point from the first end of the path (km).
	 * @return std::pair<double, double> A pair containing:
	 *         - first: Latitude of the intermediate point along the great-circle path (degrees).
	 *         - second: Longitude of the intermediate point along the great-circle path (degrees).
	 */
	static std::pair<double, double> IntermediatePathPoint(double lat0, double lon0, double lat1, double lon1, double dist_km);

	/**
	 * @brief ITU-R P.2001-6, Section 3.6 of Annex.
	 * 
	 * Gets the wavelength (m).
	 * 
	 * @param f_GHz Frequency (GHz).
	 * @return double The wavelength (m).
	 */
	static double Wavelength(double f_GHz);

protected:
	static const DigitalMap s_DN_Median_map;
	static const DigitalMap s_DN_SupSlope_map;
	static const DigitalMap s_DN_SubSlope_map;
	static const DigitalMap s_dndz_01_map;
	static const DigitalMap s_Esarain_Pr6_v5_map;
	static const DigitalMap s_Esarain_Mt_v5_map;
	static const DigitalMap s_Esarain_Beta_v5_map;
	static const DigitalMap s_h0_map;
	static const DigitalMap s_Surfwv_50_fixed_map;
	static const DigitalMap s_FoEs50_map;
	static const DigitalMap s_FoEs10_map;
	static const DigitalMap s_FoEs01_map;
	static const DigitalMap s_FoEs0dot1_map;
	static const DigitalMap s_TropoClim_map;

	// Rec. ITU-R P.2001-6, Section 2.3 of Annex
	static constexpr double s_C_MS = 2.998E8;      // Speed of propagation (m/s)
	static constexpr double s_RE_KM = 6371.0;      // Average Earth radius (km)
	static constexpr double s_EPS_R_LAND = 22.0;   // Relative permittivity for land
	static constexpr double s_EPS_R_SEA = 80.0;    // Relative permittivity for sea
	static constexpr double s_SIG_LAND_SM = 0.003; // Conductivity for land (S/m)
	static constexpr double s_SIG_SEA_SM = 5.0;    // Conductivity for sea (S/m)

	struct Table4
	{
		double ae;                     // Median effective Earth radius (km)
		double Agsur, Awrsur, Awsur;   // Gaseous attenuation, and the water vapour attenuations with and without rain, for a surface path (dB/km)
		double ap;                     // Effective Earth radius exceeded p% time, limited not to become infinite (km)
		double cp;                     // Effective Earth curvature. Usually positive, but for small p may be zero or negative (km-1)
		double d;                      // Path length (km)
		double dlt, dlr;               // Terminal to horizon distances. For LoS paths set to distances to point with largest knife-edge loss (km)
		double dtcv, drcv;             // Terminal to troposcatter common volume distances (km)
		double hcv;                    // Height of troposcatter common volume (mamsl)
		double hhi, hlo;               // Higher, lower, antenna height (mamsl)
		double hm;                     // Path roughness parameter (m)
		double hmid;                   // Ground height at mid point of path (mamsl)
		double htea, hrea;             // Effective transmitter, receiver, heights above smooth surface for anomalous (ducting/layer-reflection) model (m)
		double htep, hrep;             // Effective transmitter, receiver, heights above smooth surface for diffraction model (m)
		double hts, hrs;               // Transmitter, receiver, height above mean sea level (mamsl)
		unsigned int ilt, ilr;         // Profile indices of transmitter, receiver, horizons
		double Lbfs;                   // Free-space basic transmission loss for the path length and frequency (dB)
		double Lbm1;                   // Basic transmission loss associated with sub-model 1, diffraction, clear-air and precipitation fading (dB)
		double Lbm2;                   // Basic transmission loss associated with sub-model 2, anomalous propagation (dB)
		double Lbm3;                   // Basic transmission loss associated with sub-model 3, troposcatter propagation and precipitation fading (dB)
		double Lbm4;                   // Basic transmission loss associated with sub-model 4, sporadic-E propagation (dB)
		double Nd1km50;                // Median value of average refractivity gradient in the lowest 1 km of the atmosphere (N-units)
		double Nd1kmp;                 // Average refractivity gradient in the lowest 1 km of the atmosphere exceeded for p% of an average year (N-units)
		double Nd65m1;                 // Refractivity gradient in the lowest 65 m of the atmosphere exceeded for 1% of an average year (N-units)
		double p;                      // Percentage of average year for which predicted basic transmission loss is not exceeded, limited to range 0.00001% ≤ p ≤ 99.99999%
		double q;                      // Percentage of average year for which predicted basic transmission loss is exceeded, given by 100 - p
		double eps_p;                  // Positive value of path inclination (mrad)
		double lmbda;                  // Wavelength (m)
		double phi_cve, phi_cvn;       // Troposcatter common volume longitude, latitude (degrees)
		double phi_tcve, phi_tcvn;     // Longitude, latitude, of mid-point of path segment from transmitter to the troposcatter common volume (degrees)
		double phi_rcve, phi_rcvn;     // Longitude, latitude, of mid-point of path segment from receiver to the troposcatter common volume (degrees)
		double phi_me, phi_mn;         // Path mid-point longitude, latitude (degrees)
		double theta_e;                // Angle subtended by d km at centre of spherical Earth (rad)
		double theta_t, theta_r;       // Horizon elevation angles relative to the local horizontal as viewed from transmitter and receiver (mrad)
		double theta_tpos, theta_rpos; // Horizon elevation angles relative to the local horizontal limited to be positive (not less than zero) (mrad)
		double gamma_o;                // Sea-level specific attenuation due to oxygen (dB/km)
		double omega;                  // Fraction of the path over sea
	};

	struct TableC1Entry
	{
		double delta_h;
		double prob;
	};
	static constexpr int s_LEN_TABLE_C1 = 49;
	static const TableC1Entry s_TABLE_C1[s_LEN_TABLE_C1];

	static void InputValidation(double f_ghz, double tpc_percent, double htg_m, double hrg_m, unsigned int n, const double* d_km, const double* h_mamsl);
	static std::vector<double> LengthOfPathSectionsProfile(unsigned int n, const double* d_km);
	static std::tuple<double, double> LimitedPercentageTime(double tpc_percent);
	static double MidPointGroundHeight(unsigned int n, const double* h_mamsl);
	static double FractionOfPathOverSea(double d, unsigned int n, const int* z, const double* lops);
	static double Nd1km50(double lat, double lon);
	static double Nd1kmp(double lat, double lon, double nd1km50, double p, double q);
	static double Nd65m1(double lat, double lon);
	static std::tuple<bool, double, double, unsigned int, unsigned int, double, double, double, double> PathAndHorizonParameters(unsigned int n, const double* d_km, const double* h_mamsl, double hts, double hrs, double ae, double lmbda);
	static std::tuple<double, double, double, double, double> EffHeightsAndRoughnessParameters(unsigned int n, const double* d_km, const double* h_mamsl, double hts, double hrs, unsigned int ilt, unsigned int ilr);
	static std::tuple<double, double, double, double, double, double, double, double, double>
		TroposcatterParameters(double d, double latt, double lont, double latr, double lonr, double hts, double hrs, double theta_e, double theta_tpos, double theta_rpos, double ae);
	static double FreeSpaceBasicTransmissionLoss(double f, double d, double hts, double hrs);
	static double J(double v);
	static double SubModel1(const Table4& t4, double f, bool vpol, unsigned int n, const double* d_km, const double* h_mamsl, bool is_los);
	static double SubModel2(const Table4& t4, double f, unsigned int n, const int* z, const double* lops);
	static double SubModel3(const Table4& t4, double f, double latt, double lont, double latr, double lonr, double gt, double gr, bool vpol, unsigned int n, const double* h_mamsl);
	static double SubModel4(const Table4& t4, double f, double latt, double lont, double latr, double lonr);
	static double CombineSubModels(double lbm1, double lbm2, double lbm3, double lbm4);
	static double DiffractionLoss(double f, double lmbda, bool vpol, unsigned int n, const double* d_km, const double* h_mamsl, double ap, double cp, double omega, double hts, double hrs, double htep, double hrep);
	static double SphericalEarthDiffractionLoss(double f, double lmbda, bool vpol, double d, double ap, double omega, double htep, double hrep);
	static double FirstTermSphericalEarthDiffractionLoss(double f, bool vpol, double d, double adft, double omega, double htep, double hrep);
	static double FirstTermSubCalculation(double f, bool vpol, double d, double adft, double eps_r, double sigma, double htep, double hrep);
	static double BullingtonDiffractionLoss(double lmbda, unsigned int n, const double* d_km, const double* h_mamsl, double cp, double hts, double hrs);
	static double BullingtonDiffractionLossForSmoothProfile(double lmbda, unsigned int n, const double* d_km, double ap, double htep, double hrep);
	static double Q0ca(bool is_los, double f, double d, double hlo, double eps_p, double nd65m1, double phi_mn, double dlt, double dlr, double hts, double hrs, const double* h_mamsl, unsigned int ilt, unsigned int ilr, double theta_t, double theta_r);
	static double Q0caB3(double f, double dca, double hca, double eps_ca, double nd65m1, double phi_mn);
	static double Qcaf(double a, double q0ca);
	static double Qcaftropo(double a);
	static std::tuple<bool, double, double, double, double, double, double, double, std::vector<double>, std::vector<double>, double>
		PrecipitationFadingPreliminaryCalculations(double f, double q, double phi_n, double phi_e, double hrainlo, double hrainhi, double drain, bool vpol);
	static double Qrain(double attenuation, bool is_rain_path, double a, double b, double c, double dr, double kmod, double alpha_mod, const std::vector<double>& g_array, const std::vector<double>& p_array);
	static double AttenuationMultiplier(double delta_h);
	static double PathAveragedFactor(double ht, double hlo, double hhi);
	static std::tuple<double, double> LongestContinuousLand(double d, unsigned int n, const int* z, const double* lops);
	static std::tuple<double, double> PointIncidenceOfDucting(double d, double phi_mn, unsigned int n, const int* z, const double* lops);
	static std::tuple<double, double> SiteShieldingLosses(double f, double dlt, double dlr, double theta_t, double theta_r);
	static double Dct(double d, unsigned int n, const int* z, const double* lops);
	static double Dcr(double d, unsigned int n, const int* z, const double* lops);
	static std::tuple<double, double> OverSeaSurfaceDuctCouplingCorrections(double d, unsigned int n, const int* z, const double* lops, double omega, double dlt, double dlr, double hts, double hrs);
	static double TotalCouplingLoss(double f, double dlt, double dlr, double omega, double ast, double asr, double act, double acr);
	static double AngularDistanceDependentLoss(double f, double d, double ae, double dlt, double dlr, double theta_t, double theta_r);
	static double DistanceAndTimeDependentLoss(double p, double q, double d, double beta0, double tau, double hm, double htea, double hrea, double ae, double dlt, double dlr);
	static double TroposcatterBasicTransmissionLoss(double f, double d, double p, double latt, double lont, double latr, double lonr, double phi_cvn, double phi_cve, double ae, double theta_e, double theta_t, double theta_r, double gt, double gr, double lbfs);
	static std::tuple<double, double, double> GaseousAbsorptionForSurfacePath(double f, double d, double phi_mn, double phi_me, double hmid, double hts, double hrs, double gamma_o);
	static std::tuple<double, double, double> GaseousAbsorptionForTroposcatterPath(double f, double latt, double lont, double latr, double lonr, unsigned int n, const double* h_mamsl, double theta_tpos, double theta_rpos, double dtcv, double drcv, double gamma_o);
	static std::tuple<double, double, double> GaseousAbsorptionForTcvTroposcatterPath(double f, double hsur, double rho_sur, double theta_elev, double dcv, double gamma_o);
	static double RhoSurr(double hsur, double rho_sur);
	static double GammaO(double f);
	static double GammaW(double f, double hsur, double rho_sur);
	static double FoEs(double p, double lat, double lon);
	static double SporadicE1HopBasicTransmissionLoss(double f, double d, double p, double phi_mn, double phi_me, double ae, double dlt, double dlr, double theta_t, double theta_r);
	static double SporadicE2HopBasicTransmissionLoss(double f, double d, double p, double latt, double lont, double latr, double lonr, double ae, double dlt, double dlr, double theta_t, double theta_r);
	static double SporadicEBasicTransmissionLoss(double lbes1, double lbes2);
	static double Aiter(double q, const std::function<double(double)>& qiter, double ainit = 10.0, double aacc = 0.01);

private:
	// Prevent instantiation
	ITURP_2001_6() = delete;
	ITURP_2001_6(const ITURP_2001_6&) = delete;
	ITURP_2001_6(ITURP_2001_6&&) = delete;
	ITURP_2001_6& operator=(const ITURP_2001_6&) = delete;
	ITURP_2001_6& operator=(ITURP_2001_6&&) = delete;
};