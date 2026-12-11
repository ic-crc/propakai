# Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.
"""
Test module for p2108_2_dso.py.
Uses ITU validation examples file 'Clutter and BEL workbook_V2.xlsx' from
https://www.itu.int/en/ITU-R/study-groups/rsg3/rwp3m/Pages/digprod.aspx (Software Products tab)
and 'validation_example_p2108_3.csv' from
https://www.itu.int/en/ITU-R/study-groups/rsg3/rwp3m/Software%20Products/R23-WP3K-C-0251%21N14-P1%21ZIP-E.zip
"""
import sys
from os.path import dirname, abspath, basename
from math import isclose
import unittest
from typing import cast
import csv
import pandas as pd
from propakai import p2108_2_dso
sys.path.insert(0, dirname(abspath(__file__)))
import _test_utils as _tu


class Test_2108_2_dso(unittest.TestCase):

    def test_height_gain_terminal_correction(self):
        xlsx_file = _tu.get_pathname(_tu.ValidationFile.CLUTTER_AND_BEL_WORKBOOK_V2)
        df = pd.read_excel(xlsx_file, sheet_name='Clutter Sect 3-1', header=None)

        f_ghz = cast(float, df.iloc[1, 3])
        h_m = cast(float, df.iloc[2, 3])
        ws_m = cast(float, df.iloc[3, 3])
        clut = p2108_2_dso.ClutterType(cast(int, df.iloc[4, 3]))
        expected_Ah_db = cast(float, df.iloc[17, 3])
        Ah_db = p2108_2_dso.height_gain_terminal_correction(f_ghz, h_m, clut, ws_m=ws_m)
        self.assertTrue(isclose(Ah_db, expected_Ah_db))

        f_ghz = cast(float, df.iloc[1, 4])
        h_m = cast(float, df.iloc[2, 4])
        ws_m = cast(float, df.iloc[3, 4])
        clut = p2108_2_dso.ClutterType(cast(int, df.iloc[4, 4]))
        r_m = cast(float, df.iloc[5, 4])
        expected_Ah_db = cast(float, df.iloc[17, 4])
        Ah_db = p2108_2_dso.height_gain_terminal_correction(f_ghz, h_m, clut, r_m=r_m, ws_m=ws_m)
        self.assertTrue(isclose(Ah_db, expected_Ah_db))


    def test_terrestrial_path_clutter_loss(self):
        xlsx_file = _tu.get_pathname(_tu.ValidationFile.CLUTTER_AND_BEL_WORKBOOK_V2)
        df = pd.read_excel(xlsx_file, sheet_name='Clutter Sect 3-2', header=None)

        d_km = cast(float, df.iloc[4, 6])
        f_ghz_list = df.iloc[7:73, 5].to_list()
        p_percent_list = df.iloc[5, 11:15].to_list()

        for f_index, f_ghz in enumerate(f_ghz_list):
            for p_index, p_percent in enumerate(p_percent_list):
                expected_Lctt = cast(float, df.iloc[7+f_index, 11+p_index])
                Lctt = p2108_2_dso.terrestrial_path_clutter_loss(f_ghz, d_km, p_percent)
                self.assertTrue(isclose(Lctt, expected_Lctt))


    def test_earth_space_clutter_loss(self):
        csv_files = _tu.get_pathnames(_tu.ValidationFileGroup.P2108_2_VALIDATION_EXAMPLES)

        for csv_file in csv_files:
            filename = basename(csv_file)
            if 'validation_example_p2108_3' in filename:
                with open(csv_file, 'r', encoding='utf-8') as file:
                    reader = csv.reader(file)
                    next(reader) # Skip the header row
                    for row in reader:
                        f_ghz = float(row[0])
                        theta_deg = float(row[1])
                        p_percent = float(row[2])
                        h_m = float(row[3])
                        hm_m = float(row[4])
                        expected_Lces_db = float(row[5])
                        Lces_db, _pFcLoS = p2108_2_dso.earth_space_clutter_loss(f_ghz, theta_deg,
                                                                            p_percent, h_m, hm_m)
                        self.assertTrue(isclose(Lces_db, expected_Lces_db,
                                                rel_tol=1e-9, abs_tol=1e-7))


if __name__ == '__main__':
    unittest.main()
