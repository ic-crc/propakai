# Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.
"""
Test module for p618_14_dso.py.
Uses ITU validation examples file CG-3M3J-13-ValEx-Rev8.3.0.xlsx from
https://www.itu.int/en/ITU-R/study-groups/rsg3/rwp3m/Pages/digprod.aspx (Validation Examples tab)
"""
import sys
from os.path import dirname, abspath
from math import isclose
import unittest
import pandas as pd
from propakai import p618_14_dso
sys.path.insert(0, dirname(abspath(__file__)))
import _test_utils as _tu


class Test_P618_14_dso(unittest.TestCase):

    def test_slant_path_rain_att_prob(self):
        xlsx_file = _tu.get_pathname(_tu.ValidationFile.CG_3M3J_13_VALEX_REV830)
        df = pd.read_excel(xlsx_file, sheet_name='P.618-14 PofA', header=None)
        lat_list = df.iloc[20:84, 2].to_list()
        lon_list = df.iloc[20:84, 3].to_list()
        theta_list = df.iloc[20:84, 6].to_list()
        p0_list = df.iloc[20:84, 7].to_list()
        ls_list = df.iloc[20:84, 8].to_list()
        prob_list = df.iloc[20:84, 13].to_list()
        for lat, lon, theta, p0, ls, exprected_prob in zip(lat_list, lon_list, theta_list, p0_list,
                                                           ls_list, prob_list):
            prob = p618_14_dso.slant_path_non_zero_rain_attenuation_prob(lat, lon, theta, ls, p0)
            self.assertTrue(isclose(prob, exprected_prob, rel_tol=1e-8))

            prob = p618_14_dso.slant_path_non_zero_rain_attenuation_prob(lat, lon, theta, ls, None)
            self.assertTrue(isclose(prob, exprected_prob, rel_tol=1e-8))



if __name__ == '__main__':
    unittest.main()
