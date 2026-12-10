# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.

"""Implementation of ITU-R P.2001-6, dynamic shared object version (i.e. using a compiled binary).

Quote: Standard & Citation
    If you use this module in technical reports or academic research, please cite this software
    package along with the underlying ITU-R standard:

    * **ITU-R Standard:** International Telecommunication Union (2025).
      *Recommendation ITU-R P.2001-6: A general purpose wide-range terrestrial propagation model in
      the frequency range 30 MHz to 50 GHz*. Geneva: ITU.
      https://www.itu.int/rec/R-REC-P.2001/en
"""

from types import SimpleNamespace
import ctypes as ct
from propakai import _bin_utils as _bu
from propakai import types
from propakai import _types_utils as _tu
from propakai.p2001_6 import RadioClimaticZone, _download_rec_data


__all__ = ['RadioClimaticZone',
           'basic_transmission_loss',
           'path_length',
           'bearing',
           'intermediate_path_point']


def basic_transmission_loss(f_ghz: float, tpc_percent: float,
                            latt: float, lont: float, latr: float, lonr: float,
                            htg_m: float, hrg_m: float,
                            gt_dbi: float, gr_dbi: float,
                            vpol: bool,
                            d_km: types.FloatArray, h_mamsl: types.FloatArray,
                            z: types.IntArray|None=None
                            ) -> tuple[float, float, float, float, float]:
    """
    The basic transmission loss (dB) not exceeded for tpc_percent time.

    Args:
        f_ghz (float): Frequency (GHz), with 0.03 <= f_ghz <= 50.
        tpc_percent (float): Percentage of average year for which the predicted basic transmission
            loss is not exceeded (%), with 0 <= tpc_percent <= 100.0.
        latt (float): Latitude of transmitter (degrees), with -90 <= latt <= 90.
        lont (float): Longitude of transmitter (degrees), with -180 <= lont <= 180.
        latr (float): Latitude of receiver (degrees), with -90 <= latr <= 90.
        lonr (float): Longitude of receiver (degrees), with -180 <= lonr <= 180.
        htg_m (float): Height of electrical centre of transmitting antenna above ground (m), with
            0 < htg_m <= 8000.
        hrg_m (float): Height of electrical centre of receiving antenna above ground (m), with
            0 < htg_m <= 8000.
        gt_dbi (float): Gain of transmitting antenna in the azimuthal direction of the path towards
            the other antenna, and at the elevation angle above the local horizontal of the other
            antenna in the case of a line-of-sight (LoS) path, otherwise of the antenna's radio
            horizon, for median effective Earth radius (dBi).
        gr_dbi (float): Gain of receiving antenna in the azimuthal direction of the path towards
            the other antenna, and at the elevation angle above the local horizontal of the other
            antenna in the case of a line-of-sight (LoS) path, otherwise of the antenna's radio
            horizon, for median effective Earth radius (dBi).
        vpol (bool): True to indicate vertical polarization, False to indicate horizontal
            polarization.
        d_km (types.FloatArray): Distance from transmitter profile of n points along the great-
            circle radio path (km), with 3 <= n. The profile points must be spaced at equal
            intervals of distance. 
        h_mamsl (types.FloatArray): Terrain height profile of n points (m above mean sea level).
        z (types.IntArray|None, optional): Radio climatic zone profile of n points (1=Sea,
            3=Coastal Land, 4=Inland). Inland is assumed everywhere when z is set to None.

    Returns:
        Lb (float): The basic transmission loss (dB) not exceeded for tpc_percent time (dB).
        Lbm1 (float): The sub-model 1 basic transmission loss not exceeded for tpc_percent time
            (dB). Propagation close to the surface of the Earth, consisting of diffraction,
            non-ducting clear-air effects and precipitation fading.
        Lbm2 (float): The sub-model 2 basic transmission loss not exceeded for tpc_percent time
            (dB). Anomalous propagation due to stratified atmosphere, consisting of ducting and
            layer reflection.
        Lbm3 (float): The sub-model 3 basic transmission loss not exceeded for tpc_percent time
            (dB). Propagation via atmospheric turbulence, consisting of troposcatter and
            precipitation fading for the troposcatter path.
        Lbm4 (float): The sub-model 4 basic transmission loss not exceeded for tpc_percent time
            (dB). Propagation via sporadic-E reflection.
    """
    Lbm1 = ct.c_double(0.0)
    Lbm2 = ct.c_double(0.0)
    Lbm3 = ct.c_double(0.0)
    Lbm4 = ct.c_double(0.0)

    d_ptr, n, _d_backing = _tu.to_c_double_ptr(d_km)
    if n < 3:
        raise ValueError('d_km must have at least 3 elements.')
    h_ptr, _n, _h_backing = _tu.to_c_double_ptr(h_mamsl, n)
    z_ptr, _n, _z_backing = _tu.to_c_int_ptr(z, n)

    Lb = _p2001_6_dso_shared.cdll.P2001_6_BasicTransmissionLoss(
        f_ghz, tpc_percent, latt, lont, latr, lonr, htg_m, hrg_m, gt_dbi, gr_dbi, vpol,
        n, d_ptr, h_ptr, z_ptr,
        ct.byref(Lbm1), ct.byref(Lbm2), ct.byref(Lbm3), ct.byref(Lbm4))

    return Lb, Lbm1.value, Lbm2.value, Lbm3.value, Lbm4.value


def path_length(lat0: float, lon0: float, lat1: float, lon1: float) -> float:
    """
    ITU-R P.2001-6, Attachment H (H.2).

    Calculates the great-circle path length between two points on the surface of the Earth (km).
    
    Args:
        lat0 (float): Latitude of first point (degrees), with -90 <= lat0 <= 90.
        lon0 (float): Longitude of first point (degrees), with -180 <= lon0 <= 180.
        lat1 (float): Latitude of second point (degrees), with -90 <= lat1 <= 90.
        lon1 (float): Longitude of second point (degrees), with -180 <= lon1 <= 180.

    Returns:
        float: The great-circle path length between two points on the surface of the Earth (km).
    """
    return _p2001_6_dso_shared.cdll.P2001_6_PathLength(lat0, lon0, lat1, lon1)


def bearing(lat0: float, lon0: float, lat1: float, lon1: float) -> float:
    """
    ITU-R P.2001-6, Attachment H (H.2).

    Calculates the bearing of the great-circle path between two points on the surface of the Earth,
    in degrees.

    Args:
        lat0 (float): Latitude of first point (degrees), with -90 <= lat0 <= 90.
        lon0 (float): Longitude of first point (degrees), with -180 <= lon0 <= 180.
        lat1 (float): Latitude of second point (degrees), with -90 <= lat1 <= 90.
        lon1 (float): Longitude of second point (degrees), with -180 <= lon1 <= 180.

    Returns:
        float: The bearing of the great-circle path from the first point towards the second point
            (degrees), with 0 <= bearing <= 360. Corresponds to the angle between due north at the
            first point eastwards (clockwise) to the direction of the path.
    """
    return _p2001_6_dso_shared.cdll.P2001_6_Bearing(lat0, lon0, lat1, lon1)


def intermediate_path_point(lat0: float, lon0: float, lat1: float, lon1: float,
                            dist_km: float) -> tuple[float, float]:
    """
    ITU-R P.2001-6, Attachment H (H.3).

    Calculates the latitude and longitude of any point along a great-circle path on the surface of
    the Earth.

    Args:
        lat0 (float): Latitude at the first end of the path (degrees), with -90 <= lat0 <= 90.
        lon0 (float): Longitude at the first end of the path (degrees), with -180 <= lon0 <= 180.
        lat1 (float): Latitude at the second end of the path (degrees), with -90 <= lat1 <= 90.
        lon1 (float): Longitude at the second end of the path (degrees), with -180 <= lon1 <= 180.
        dist_km (float): Great-circle distance of an intermediate point from the first end of the
            path (km).

    Returns:
        lat (float): Latitude of the intermediate point along the great-circle path (degrees).
        lon (float): Longitude of the intermediate point along the great-circle path (degrees).
    """
    lat = ct.c_double(0.0)
    lon = ct.c_double(0.0)
    _p2001_6_dso_shared.cdll.P2001_6_IntermediatePathPoint(lat0, lon0, lat1, lon1, dist_km,
                                                           ct.byref(lat), ct.byref(lon))
    return lat.value, lon.value


def _init_dynamic_library() -> ct.CDLL:
    lib = _bu.get_dynamic_library('propakai_cpp')
    _set_args_and_return_ctypes(lib)
    _download_rec_data(warn_if_already_installed=False)
    return lib


def _set_args_and_return_ctypes(lib):
    lib.P2001_6_BasicTransmissionLoss.argtypes = [
        ct.c_double, ct.c_double, ct.c_double, ct.c_double, ct.c_double, ct.c_double, ct.c_double,
        ct.c_double, ct.c_double, ct.c_double, ct.c_bool, ct.c_uint, ct.POINTER(ct.c_double),
        ct.POINTER(ct.c_double), ct.POINTER(ct.c_int), ct.POINTER(ct.c_double),
        ct.POINTER(ct.c_double), ct.POINTER(ct.c_double), ct.POINTER(ct.c_double)]
    lib.P2001_6_BasicTransmissionLoss.restype = ct.c_double

    lib.P2001_6_PathLength.argtypes = [ct.c_double, ct.c_double, ct.c_double, ct.c_double]
    lib.P2001_6_PathLength.restype = ct.c_double

    lib.P2001_6_Bearing.argtypes = [ct.c_double, ct.c_double, ct.c_double, ct.c_double]
    lib.P2001_6_Bearing.restype = ct.c_double

    lib.P2001_6_IntermediatePathPoint.argtypes = [
        ct.c_double, ct.c_double, ct.c_double, ct.c_double, ct.c_double,
        ct.POINTER(ct.c_double), ct.POINTER(ct.c_double)]
    lib.P2001_6_IntermediatePathPoint.restype = None


_p2001_6_dso_shared = SimpleNamespace(
    cdll = _init_dynamic_library()
)
