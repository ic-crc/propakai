# Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.

"""Implementation of ITU-R P.835-7, dynamic shared object version (i.e. using a compiled binary).

Quote: Standard & Citation
    If you use this module in technical reports or academic research, please cite this software
    package along with the underlying ITU-R standard:

    * **ITU-R Standard:** International Telecommunication Union (2024).
      *Recommendation ITU-R P.835-7: Reference atmospheres*. Geneva: ITU.
      https://www.itu.int/rec/R-REC-P.835/en
"""

from types import SimpleNamespace
import ctypes as ct
from propakai.p835_7 import ReferenceAtmosphere
from propakai import _bin_utils as _bu


__all__ = ['ReferenceAtmosphere',
           'temperature',
           'pressure',
           'water_vapour_density']


def temperature(z_km: float, atm: ReferenceAtmosphere=ReferenceAtmosphere.ITU_R, lat: float=45
                ) -> float:
    """
    ITU-R P.835-7, Annex 1 & 2.

    Gets the atmospheric temperature (K) at geometric height z_km (km).

    Args:
        z_km (float): Geometric height (km), with 0 <= z_km <= 100.
        atm (ReferenceAtmosphere, optional): A reference atmosphere (ITU_R, SEASONAL_SUMMER or
            SEASONAL_WINTER). Default value is ITU_R.
        lat (float, optional): Latitude (degrees), with -90 <= lat <= 90. Unused when atm is set to
            ITU_R. Default value is 45.

    Returns:
        T (float): The atmospheric temperature (K) at geometric height z_km.
    """
    return _p835_7_dso_shared.cdll.P835_7_Temperature(z_km, atm.value, lat)


def pressure(z_km: float, atm: ReferenceAtmosphere=ReferenceAtmosphere.ITU_R, lat: float=45
             ) -> float:
    """
    ITU-R P.835-7, Annex 1 & 2.

    Gets the total (barometric) atmospheric pressure (hPa) at geometric height z_km (km).

    Args:
        z_km (float): Geometric height (km), with 0 <= z_km <= 100.
        atm (ReferenceAtmosphere, optional): A reference atmosphere (ITU_R, SEASONAL_SUMMER or
            SEASONAL_WINTER). Default value is ITU_R.
        lat (float, optional): Latitude (degrees), with -90 <= lat <= 90. Unused when atm is set to
            ITU_R. Default value is 45.

    Returns:
        P (float): The total (barometric) atmospheric pressure (hPa) at geometric height z_km.
    """
    return _p835_7_dso_shared.cdll.P835_7_Pressure(z_km, atm.value, lat)


def water_vapour_density(z_km: float, atm: ReferenceAtmosphere=ReferenceAtmosphere.ITU_R,
                         lat: float=45) -> float:
    """
    ITU-R P.835-7, Annex 1 & 2.

    Gets the atmospheric water vapour density (g/m3) at geometric height z_km (km).

    Args:
        z_km (float): Geometric height (km), with 0 <= z_km <= 100.
        atm (ReferenceAtmosphere, optional): A reference atmosphere (ITU_R, SEASONAL_SUMMER or
            SEASONAL_WINTER). Default value is ITU_R.
        lat (float, optional): Latitude (degrees), with -90 <= lat <= 90. Unused when atm is set to
            ITU_R. Default value is 45.

    Returns:
        rho (float): The water-vapour density (g/m3) at geometric height z_km.
    """
    return _p835_7_dso_shared.cdll.P835_7_WaterVapourDensity(z_km, atm.value, lat)


def _init_dynamic_library() -> ct.CDLL:
    lib = _bu.get_dynamic_library('propakai_cpp')
    _set_args_and_return_ctypes(lib)
    return lib


def _set_args_and_return_ctypes(lib):
    lib.P835_7_Temperature.argtypes = [ct.c_double, ct.c_int, ct.c_double]
    lib.P835_7_Temperature.restype = ct.c_double

    lib.P835_7_Pressure.argtypes = [ct.c_double, ct.c_int, ct.c_double]
    lib.P835_7_Pressure.restype = ct.c_double

    lib.P835_7_WaterVapourDensity.argtypes = [ct.c_double, ct.c_int, ct.c_double]
    lib.P835_7_WaterVapourDensity.restype = ct.c_double


_p835_7_dso_shared = SimpleNamespace(
    cdll = _init_dynamic_library()
)
