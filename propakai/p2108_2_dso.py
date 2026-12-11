# Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.

"""Implementation of ITU-R P.2108-2, dynamic shared object version (i.e. using a compiled binary).

Quote: Standard & Citation
    If you use this module in technical reports or academic research, please cite this software
    package along with the underlying ITU-R standard:

    * **ITU-R Standard:** International Telecommunication Union (2026).
      *Recommendation ITU-R P.2108-2: Prediction of clutter loss*. Geneva: ITU.
      https://www.itu.int/rec/R-REC-P.2108/en
"""

from types import SimpleNamespace
import ctypes as ct
from propakai import _bin_utils as _bu
from propakai.p2108_2 import ClutterType


__all__ = ['ClutterType',
           'height_gain_terminal_correction',
           'terrestrial_path_clutter_loss',
           'earth_space_clutter_loss']



def height_gain_terminal_correction(f_ghz: float, h_m: float, clut: ClutterType,
                                    r_m: float|None=None, ws_m: float=27.0) -> float:
    """
    ITU-R P.2108-2, Annex 1, Section 3.1.

    Gets the additional loss (dB) from the height gain terminal correction model.

    "An additional loss, Ah, is calculated which can be added to the basic transmission loss of a
    path calculated above the clutter, therefore basic transmission loss should be calculated
    to/from the height of the representative clutter height used. This model can be applied to both
    transmitting and receiving ends of the path."

    Args:
        f_ghz (float): Frequency (GHz), with 0.03 <= f_ghz <= 3.
        h_m (float): Antenna height (m), with 0 <= h_m.
        clut (ClutterType): One of the clutter types from the recommendation's Table 3.
        r_m (float or None, optional): Representative clutter height (m), with 0 < r_m. When r_m is
            set to None, the default representative clutter height for the specified clutter type
            is used. Default value is None.
        ws_m (float, optional): Street width (m). Default value is 27.
    
    Returns:
        Ah (float): Additional loss (dB).
    """
    if r_m is None:
        r_m = float('nan') # indicates to use default TABLE 3 values in cpp version
    return _p2108_2_dso_shared.cdll.P2108_2_HeightGainTerminalCorrection(f_ghz, h_m, clut.value,
                                                                         r_m, ws_m)


def terrestrial_path_clutter_loss(f_ghz: float, d_km: float, p_percent: float) -> float:
    """
    ITU-R P.2108-2, Annex 1, Section 3.2.

    "Statistical model which can be applied for modelling the clutter loss distribution for urban
    and suburban environments." Terminal heights are assumed to be well below the clutter height.

    Args:
        f_ghz (float): Frequency (GHz), with 0.5 <= f_ghz <= 67.
        d_km: Distance (km), with 0.25 <= d_km.
        p_percent: Percentage of locations (%), with 0 < p_percent < 100.
    
    Returns:
        Lctt (float): Median clutter loss for terrestrial paths (dB).
    """
    return _p2108_2_dso_shared.cdll.P2108_2_TerrestrialPathClutterLoss(f_ghz, d_km, p_percent)


def earth_space_clutter_loss(f_ghz: float, theta_deg: float, p_percent: float, h_m: float,
                             hm_m: float) -> tuple[float, float]:
    """
    ITU-R P.2108-2, Annex 1, Section 3.3.

    "Statistical distribution of clutter loss where one end of the interference path is within
    man-made clutter, and the other is a satellite, aeroplane, or other platform above the surface
    of the Earth."

    "The model is applicable for urban and suburban clutter loss modelling and assumes terminals
    with isotropic antennas."

    Args:
        f_ghz (float): Frequency (GHz), with 0.5 <= f_ghz <= 100.
        theta_deg (float): Elevation angle (degrees). The angle of the airborne platform or
            satellite as seen from the terminal, with 0 <= theta_deg <= 90.
        p_percent (float): Percentage of locations (%), with 0 < p_percent < 100.
        h_m (float): Ground station height (m), with 1 <= h_m.
        hm_m (float): Median clutter height (m).
        
    Returns:
        Lces (float): Additional clutter loss (dB), which can be added to the basic transmission
            loss of a path calculated.
        pFcLoS (float): The probability of the link being Fresnel clear (%).
    """
    pFcLoS = ct.c_double(0.0)
    Lces = _p2108_2_dso_shared.cdll.P2108_2_EarthSpaceClutterLoss(f_ghz, theta_deg, p_percent, h_m,
                                                                  hm_m, ct.byref(pFcLoS))
    return Lces, pFcLoS.value


def _init_dynamic_library() -> ct.CDLL:
    lib = _bu.get_dynamic_library('propakai_cpp')
    _set_args_and_return_ctypes(lib)
    return lib


def _set_args_and_return_ctypes(lib):
    lib.P2108_2_HeightGainTerminalCorrection.argtypes = [ct.c_double, ct.c_double, ct.c_int,
                                                         ct.c_double, ct.c_double]
    lib.P2108_2_HeightGainTerminalCorrection.restype = ct.c_double

    lib.P2108_2_TerrestrialPathClutterLoss.argtypes = [ct.c_double, ct.c_double, ct.c_double]
    lib.P2108_2_TerrestrialPathClutterLoss.restype = ct.c_double

    lib.P2108_2_EarthSpaceClutterLoss.argtypes = [ct.c_double, ct.c_double, ct.c_double,
                                                  ct.c_double, ct.c_double, ct.POINTER(ct.c_double)]
    lib.P2108_2_EarthSpaceClutterLoss.restype = ct.c_double


_p2108_2_dso_shared = SimpleNamespace(
    cdll = _init_dynamic_library()
)
