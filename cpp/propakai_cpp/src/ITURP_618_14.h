/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#pragma once
#include <limits>
#include <tuple>


class ITURP_618_14
{
public:
	static constexpr double AUTO = std::numeric_limits<double>::quiet_NaN();

	/**
	 * @brief ITU-R P.618-14, Annex 1, Section 2.2.1.1.
	 * 
	 * Estimates the attenuation due to rain exceeded for p% of an average year (dB).
	 * 
	 * @param f_GHz Frequency of interest (GHz), with f_GHz <= 55.
	 * @param theta_deg Elevation angle of the slant propagation path (degrees).
	 * @param p_percent Time percentage, with 0.001 <= p_percent <= 5.
	 * @param lat Latitude of the earth station (degrees), with -90 <= lat <= 90.
	 * @param lon Longitude of the earth station (degrees), with -180 <= lon <= 180.
	 * @param tau_deg Polarization tilt angle relative to the horizontal (degrees). Use 45 deg for
	 *                circular polarization.
	 * @param hs_km (Optional) Height above mean sea level of the earth station (km). When set to
	 *              AUTO, the height is automatically obtained from Recommendation ITU-R P.1511-3. Default
	 *              value is AUTO.
	 * @param R001_mmh (Optional) Point rainfall rate for the location for 0.01% of an average
	 *                 year (mm/h). When set to AUTO, the value is automatically obtained from Recommendation
	 *                 ITU-R P.837-8 (bi-linear interpolation of pre-computed values in the R001.txt digital
	 *                 map). Default value is AUTO.
	 * @return Attenuation due to rain exceeded for p% of an average year, AR (dB).
	 */
	static double RainAttenuation(double f_GHz, double theta_deg, double p_percent, double lat, double lon, double tau_deg, double hs_km=AUTO, double R001_mmh=AUTO);

	/**
	 * @brief ITU-R P.618-14, Annex 1, Section 2.2.1.2.
	 *
	 * Computes P(A > 0) (%), the probability of non-zero rain attenuation on a given slant path.
	 *
	 * @param lat              Latitude of the earth station (degrees), with -90 <= lat <= 90.
	 * @param lon              Longitude of the earth station (degrees), with -180 <= lon <= 180.
	 * @param theta_deg        Elevation angle (degrees).
	 * @param Ls_km            Slant path length from the earth station to the rain height (km).
	 * @param P0Annual_percent (Optional) Annual probability of rain at the earth station
	 *                         location (%). When set to AUTO, the probability is automatically
	 *                         obtained from ITU-R P.837 using the specified earth station coordinates.
	 *                         Default value is AUTO. Parameters lat and lon are unused when
	 *                         P0Annual_percent is specified.
	 *
	 * @return Probability of non-zero rain attenuation on the slant path (%).
	 */
	static double SlantPathNonZeroRainAttenuationProb(double lat, double lon, double theta_deg, double Ls_km, double P0Annual_percent=AUTO);

	/**
	 * @brief ITU-R P.618-14, Annex 1, Section 2.2.4.1.
	 *
	 * Computes Pr(A1 >= a1, A2 >= a2), the joint probability (%) that the rain attenuation on the
	 * path to the first site exceeds `a1_dB` and the rain attenuation on the path to the second site
	 * simultaneously exceeds `a2_dB`.
	 *
	 * @param a1_dB First site rain attenuation threshold (dB), with a1_dB > 0.
	 * @param f1_GHz First site frequency (GHz), with f1_GHz <= 55.
	 * @param theta1_deg Elevation angle of the slant propagation path from the first site (degrees).
	 * @param lat1 First site latitude (degrees), with -90 <= lat1 <= 90.
	 * @param lon1 First site longitude (degrees), with -180 <= lon1 <= 180.
	 * @param tau1_deg Polarization tilt angle relative to the horizontal at the first site (degrees).
	 *     Use 0 for horizontal, 90 for vertical, and 45 for circular polarization.
	 * @param a2_dB Second site rain attenuation threshold (dB), with a2_dB > 0.
	 * @param f2_GHz Second site frequency (GHz), with f2_GHz <= 55.
	 * @param theta2_deg Elevation angle of the slant propagation path from the second site (degrees).
	 * @param lat2 Second site latitude (degrees), with -90 <= lat2 <= 90.
	 * @param lon2 Second site longitude (degrees), with -180 <= lon2 <= 180.
	 * @param tau2_deg Polarization tilt angle relative to the horizontal at the second site (degrees).
	 *     Use 0 for horizontal, 90 for vertical, and 45 for circular polarization.
	 * @param Prain1_percent (Optional) Annual probability of rain, P0, at the first site (%).
	 *     When set to AUTO, it is automatically obtained from ITU-R P.837-8. Defaults to AUTO.
	 * @param hs1_km (Optional) Height of the first site (earth station) above mean sea level (km).
	 *     When set to AUTO, the topographic height is automatically obtained from ITU-R P.1511-3.
	 *     Defaults to AUTO.
	 * @param R001_1_mmh (Optional) Annual rainfall rate exceeded for 0.01% of an average year at the
	 *     first site (mm/h). When set to AUTO, it is automatically obtained from ITU-R P.837-8.
	 *     Defaults to AUTO.
	 * @param Prain2_percent (Optional) Annual probability of rain, P0, at the second site (%).
	 *     When set to AUTO, it is automatically obtained from ITU-R P.837-8. Defaults to AUTO.
	 * @param hs2_km (Optional) Height of the second site (earth station) above mean sea level (km).
	 *     When set to AUTO, the topographic height is automatically obtained from ITU-R P.1511-3.
	 *     Defaults to AUTO.
	 * @param R001_2_mmh (Optional) Annual rainfall rate exceeded for 0.01% of an average year at the
	 *     second site (mm/h). When set to AUTO, it is automatically obtained from ITU-R P.837-8.
	 *     Defaults to AUTO.
	 *
	 * @return Pr(A1 >= a1, A2 >= a2), the joint probability (%) that the rain attenuation on the
	 *     path to the first site is greater than or equal to `a1_dB` and the rain attenuation on
	 *     the path to the second site is greater than or equal to `a2_dB`.
	 */
	static double SiteDiversityRainAttenuationOutageProb(
		double a1_dB, double f1_GHz, double theta1_deg, double lat1, double lon1, double tau1_deg,
		double a2_dB, double f2_GHz, double theta2_deg, double lat2, double lon2, double tau2_deg,
		double Prain1_percent=AUTO, double hs1_km=AUTO, double R001_1_mmh=AUTO,
		double Prain2_percent=AUTO, double hs2_km=AUTO, double R001_2_mmh=AUTO);

	/**
	 * @brief ITU-R P.618-14, Annex 1, Section 2.4.1.
	 * 
	 * Calculates the tropospheric scintillation fading, exceeded for p% of the time (dB).
	 * 
	 * @param f_GHz Frequency (GHz), with 4 <= f_GHz <= 55.
	 * @param theta_deg Free-space elevation angle (degrees), with 5 <= theta_deg <= 90.
	 * @param p_percent Time percentage, with 0.01 < p_percent <= 50.
	 * @param lat Latitude (degrees), with -90 <= lat <= 90. Latitude and longitude values are
	 *            utilized to obtain Nwet, the median value of the wet term of the surface refractivity
	 *            exceeded for the average year, from the digital maps in Recommendation ITU-R P.453-14.
	 * @param lon Longitude (degrees), with -180 <= lon <= 180.
	 * @param d_m Physical diameter of the earth-station antenna (meters).
	 * @param eta (Optional) Antenna efficiency; if unknown, 0.5 is a conservative estimate.
	 *            Default value is 0.5.
	 * @return Tropospheric scintillation fading, exceeded for p% of the time, AS (dB).
	 */
	static double ScintillationFading(double f_GHz, double theta_deg, double p_percent, double lat, double lon, double d_m, double eta=0.5);

	/**
	 * @brief ITU-R P.618-14, Annex 1, Section 2.5.
	 * 
	 * Gets the gaseous attenuation due to water vapour and oxygen for a fixed probability (dB), as
	 * estimated by Recommendation ITU-R P.676-13.
	 * 
	 * @param f_GHz Frequency of interest (GHz), with 1 <= f_GHz <= 350.
	 * @param theta_deg Elevation angle (degrees), with 5 <= theta_deg <= 90.
	 * @param p_percent Exceedance probability (CCDF) of interest, in %, with 0.01 <= p_percent <= 99
	 *                  for annual statistics and with 0.1 <= p_percent <= 99 for monthly statistics.
	 * @param lat Latitude of the earth station (degrees), with -90 <= lat <= 90.
	 * @param lon Longitude of the earth station (degrees), with -180 <= lon <= 180.
	 * @param hs_km (Optional) Height above mean sea level of the earth station (km). When set to
	 *              AUTO, the height is automatically obtained from Recommendation ITU-R P.1511-3. Default
	 *              value is AUTO.
	 * @return The gaseous attenuation due to water vapour and oxygen for a fixed
	 *         probability, AG (dB).
	 */
	static double GaseousAttenuation(double f_GHz, double theta_deg, double p_percent, double lat, double lon, double hs_km=AUTO);

	/**
	 * @brief ITU-R P.618-14, Annex 1, Section 2.5.
	 * 
	 * Gets the attenuation due to clouds for a fixed probability (dB), as estimated by Recommendation
	 * ITU-R P.840-9.
	 * 
	 * @param f_GHz Frequency of interest (GHz), with 1 <= f_GHz <= 200.
	 * @param theta_deg Elevation angle (deg).
	 * @param p_percent Exceedance probability (CCDF) of interest, in %, with 0.01 <= p_percent <= 99.
	 * @param lat Latitude of the earth station (degrees), with -90 <= lat <= 90.
	 * @param lon Longitude of the earth station (degrees), with -180 <= lon <= 180.
	 * @return The attenuation due to clouds for a fixed probability, AC (dB).
	 */
	static double CloudAttenuation(double f_GHz, double theta_deg, double p_percent, double lat, double lon);

	/**
	 * @brief ITU-R P.618-14, Annex 1, Section 2.5.
	 * 
	 * Estimation of total attenuation due to multiple sources of simultaneously occurring atmospheric
	 * attenuation (dB). Total attenuation represents the combined effect of rain, gas, clouds and
	 * scintillation.
	 * 
	 * @param f_GHz Frequency (GHz), with 4 <= f_GHz <= 55.
	 * @param theta_deg Free-space elevation angle (degrees), with 5 <= theta_deg <= 90.
	 * @param p_percent Time percentage, with 0.01 < p_percent <= 50.
	 * @param lat Latitude of the earth station (degrees), with -90 <= lat <= 90.
	 * @param lon Longitude of the earth station (degrees), with -180 <= lon <= 180.
	 * @param tau_deg Polarization tilt angle relative to the horizontal (degrees). Use 45 deg for
	 *                circular polarization.
	 * @param d_m Physical diameter of the earth-station antenna (meters).
	 * @param eta (Optional) Antenna efficiency; if unknown, 0.5 is a conservative estimate.
	 *            Default value is 0.5.
	 * @param hs_km (Optional) Height above mean sea level of the earth station (km). When set to
	 *              AUTO, the height is automatically obtained from Recommendation ITU-R P.1511-3. Default
	 *              value is AUTO.
	 * @param excludeScintillation (Optional) Whether to exclude tropospheric scintillation from
	 *                             the total attenuation. Relevant in the context of sky noise temperature
	 *                             calculation. When set to true, parameters d_m and eta are unused.
	 *                             Default value is false.
	 * @param R001_mmh (Optional) Point rainfall rate for the location for 0.01% of an average
	 *                 year (mm/h). When set to AUTO, the value is automatically obtained from Recommendation
	 *                 ITU-R P.837-8 (bi-linear interpolation of pre-computed values in the R001.txt digital
	 *                 map). Default value is AUTO.
	 * @return A tuple (AT, AR, AC, AG, AS) where:
	 *         - AT: Estimation of total attenuation (dB) due to multiple sources of simultaneously
	 *               occurring atmospheric attenuation (rain, gas, clouds and scintillation).
	 *         - AR: Attenuation due to rain for a fixed probability (dB).
	 *         - AC: Attenuation due to clouds for a fixed probability (dB), as estimated by
	 *               Recommendation ITU-R P.840-9.
	 *         - AG: Gaseous attenuation due to water vapour and oxygen for a fixed probability (dB),
	 *               as estimated by Recommendation ITU-R P.676-13.
	 *         - AS: Attenuation due to tropospheric scintillation for a fixed probability (dB).
	 */
	static std::tuple<double, double, double, double, double> TotalAtmosphericAttenuation(
		double f_GHz, double theta_deg, double p_percent, double lat, double lon, double tau_deg, double d_m,
		double eta=0.5, double hs_km=AUTO, bool excludeScintillation=false, double R001_mmh=AUTO);

	/**
	 * @brief ITU-R P.618-14, Annex 1, Section 4.1.
	 * 
	 * Gets the hydrometeor-induced cross-polarization discrimination (dB) not exceeded for p% of the
	 * time.
	 * 
	 * @param f_GHz Frequency (GHz), with 6 <= f_GHz <= 55.
	 * @param theta_deg Path elevation angle (degrees), with theta_deg <= 60.
	 * @param p_percent Time percentage for which the cross-polarization discrimination is not
	 *                  exceeded, in %. Must be set to one of the four following values: 1, 0.1, 0.01 and 0.001.
	 * @param tau_deg Tilt angle of the linearly polarized electric field vector with respect
	 *                to the horizontal (degrees). For circular polarization use 45 deg.
	 * @param Ap_dB Rain attenuation (dB) exceeded for the required percentage of time, p, for
	 *              the path in question, commonly called co-polar attenuation (CPA). May be estimated
	 *              using RainAttenuation().
	 * @return The hydrometeor-induced cross-polarization discrimination, XPDp (dB), not exceeded
	 *         for p% of the time.
	 */
	static double HydrometeorCrossPolDiscrimination(double f_GHz, double theta_deg, double p_percent, double tau_deg, double Ap_dB);

protected:
	struct LogNormalParams {
		double m; // mean
		double sigma; // std dev
	};

	static double ComplementaryBivariateNormalDistribution(double x, double y, double rho);
	static double CB(double P0Annual_percent, double theta_deg, double Ls_km);
	static LogNormalParams FitRainAttenuation(double f_GHz, double theta_deg, double Prain_percent, double lat, double lon, double tau_deg, double hs_km, double R001_mmh);

private:
	// Prevent instantiation
	ITURP_618_14() = delete;
	ITURP_618_14(const ITURP_618_14&) = delete;
	ITURP_618_14(ITURP_618_14&&) = delete;
	ITURP_618_14& operator=(const ITURP_618_14&) = delete;
	ITURP_618_14& operator=(ITURP_618_14&&) = delete;
};