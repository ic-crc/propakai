# Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.

"""Implementation of ITU-R P.835-6, dynamic shared object version (i.e. using a compiled binary).

Quote: Standard & Citation
    If you use this module in technical reports or academic research, please cite this software
    package along with the underlying ITU-R standard:

    * **ITU-R Standard:** International Telecommunication Union (2017).
      *Recommendation ITU-R P.835-6: Reference atmospheres*. Geneva: ITU.
      https://www.itu.int/rec/R-REC-P.835/en
"""

from types import SimpleNamespace
import ctypes as ct
from propakai.p835_6 import ReferenceAtmosphere
from propakai import _bin_utils as _bu


__all__ = ['ReferenceAtmosphere',
           'temperature',
           'pressure',
           'water_vapour_density']


def temperature(h_km: float, atm: ReferenceAtmosphere=ReferenceAtmosphere.MEAN_ANNUAL_GLOBAL
                ) -> float:
    """
    ITU-R P.835-6, Annex 1.

    Gets the atmospheric temperature (K) at geometric height h_km (km).

    Args:
        h_km (float): Geometric height (km), with 0 <= h_km <= 100.
        atm (ReferenceAtmosphere, optional): A reference atmosphere. Default value is
            MEAN_ANNUAL_GLOBAL.

    Returns:
        T (float): The atmospheric temperature (K) at geometric height h_km.
    """
    return _p835_6_dso_shared.cdll.P835_6_Temperature(h_km, atm.value)


def pressure(h_km: float, atm: ReferenceAtmosphere=ReferenceAtmosphere.MEAN_ANNUAL_GLOBAL) -> float:
    """
    ITU-R P.835-6, Annex 1.

    Gets the total atmospheric pressure (hPa) at geometric height h_km (km).

    Args:
        h_km (float): Geometric height (km), with 0 <= h_km <= 100.
        atm (ReferenceAtmosphere, optional): A reference atmosphere. Default value is
            MEAN_ANNUAL_GLOBAL.

    Returns:
        P (float): The total atmospheric pressure (hPa) at geometric height h_km.
    """
    return _p835_6_dso_shared.cdll.P835_6_Pressure(h_km, atm.value)


def water_vapour_density(h_km: float,
                         atm: ReferenceAtmosphere=ReferenceAtmosphere.MEAN_ANNUAL_GLOBAL,
                         rho0_gm3: float=7.5, h0_km: float=2.0) -> float:
    """
    ITU-R P.835-6, Annex 1.

    Gets the water-vapour density (g/m3) at geometric height h_km (km).

    Args:
        h_km (float): Geometric height (km), with 0 <= h_km <= 100.
        atm (ReferenceAtmosphere, optional): A reference atmosphere. Default value is
            MEAN_ANNUAL_GLOBAL.
        rho0_gm3 (float, optional): Ground-level water vapour density (g/m3). Only applies when atm
            is set to MEAN_ANNUAL_GLOBAL. Default value is 7.5.
        h0_km (float, optional): Scale height (km). Only applies when atm is set to
            MEAN_ANNUAL_GLOBAL. Default value is 2.0.

    Returns:
        rho (float): The water-vapour density (g/m3) at geometric height h_km.
    """
    return _p835_6_dso_shared.cdll.P835_6_WaterVapourDensity(h_km, atm.value, rho0_gm3, h0_km)


def _init_dynamic_library() -> ct.CDLL:
    lib = _bu.get_dynamic_library('propakai_cpp')
    _set_args_and_return_ctypes(lib)
    return lib


def _set_args_and_return_ctypes(lib):
    lib.P835_6_Temperature.argtypes = [ct.c_double, ct.c_int]
    lib.P835_6_Temperature.restype = ct.c_double

    lib.P835_6_Pressure.argtypes = [ct.c_double, ct.c_int]
    lib.P835_6_Pressure.restype = ct.c_double

    lib.P835_6_WaterVapourDensity.argtypes = [ct.c_double, ct.c_int, ct.c_double, ct.c_double]
    lib.P835_6_WaterVapourDensity.restype = ct.c_double


_p835_6_dso_shared = SimpleNamespace(
    cdll = _init_dynamic_library()
)
