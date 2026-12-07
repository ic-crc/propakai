# Copyright (c) 2025 His Majesty the King in Right of Canada as represented by the Minister of
# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.

"""Implementation of ITU-R P.838-3, dynamic shared object version (i.e. using a compiled binary).

Quote: Standard & Citation
    If you use this module in technical reports or academic research, please cite this software
    package along with the underlying ITU-R standard:

    * **ITU-R Standard:** International Telecommunication Union (2005).
      *Recommendation ITU-R P.838-3: Specific attenuation model for rain for use in prediction
      methods*. Geneva: ITU.
      https://www.itu.int/rec/R-REC-P.838/en
"""

from types import SimpleNamespace
import ctypes as ct
from propakai import _bin_utils as _bu


__all__ = ['rain_attenuation',
           'coefficients']


def rain_attenuation(f_ghz: float, r_mmhr: float, theta_deg: float, tau_deg: float) -> float:
    """
    ITU-R P.838-3.

    Attenuation due to rain (dB/km).

    Args:
        f_ghz (float): Frequency (GHz), with 1 <= f_ghz <= 1000.
        r_mmhr (float): Rain rate (mm/hr).
        theta_deg (float): Path elevation angle (degrees).
        tau_deg (float): Polarization tilt angle relative to the horizontal (degrees). Use 45° for
            circular polarization.

    Returns:
        gamma_R (float): Attenuation due to rain (dB/km).
    """
    return _p838_3_dso_shared.cdll.P838_3_RainAttenuation(f_ghz, r_mmhr, theta_deg, tau_deg)


def coefficients(f_ghz: float, theta_deg: float, tau_deg: float) -> tuple[float, float]:
    """
    ITU-R P.838-3.
    
    Gets the coefficients k and alpha from equations (4) and (5).

    Args:
        f_ghz (float): Frequency (GHz), with 1 <= f_ghz <= 1000.
        theta_deg (float): Path elevation angle (degrees).
        tau_deg (float): Polarization tilt angle relative to the horizontal (degrees). Use 45° for
            circular polarization.

    Returns:
        k (float): Coefficient k.
        alpha (float): Coefficient alpha.
    """
    alpha = ct.c_double(0.0)
    k = ct.c_double(0.0)
    _p838_3_dso_shared.cdll.P838_3_Coefficients(f_ghz, theta_deg, tau_deg, ct.byref(k),
                                                ct.byref(alpha))
    return (k.value, alpha.value)


def _init_dynamic_library() -> ct.CDLL:
    lib = _bu.get_dynamic_library('propakai_cpp')
    _set_args_and_return_ctypes(lib)
    return lib


def _set_args_and_return_ctypes(lib):
    lib.P838_3_RainAttenuation.argtypes = [ct.c_double, ct.c_double, ct.c_double, ct.c_double]
    lib.P838_3_RainAttenuation.restype = ct.c_double

    lib.P838_3_Coefficients.argtypes = [ct.c_double, ct.c_double, ct.c_double,
                                        ct.POINTER(ct.c_double), ct.POINTER(ct.c_double)]
    lib.P838_3_Coefficients.restype = None


_p838_3_dso_shared = SimpleNamespace(
    cdll = _init_dynamic_library()
)
