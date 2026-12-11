# Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.

"""Calculates values and display FIGURE 2 from ITU-R P.2108-2."""

import matplotlib.pyplot as plt
import numpy as np
from propakai import p2108_2 as p2108


def figure_2() -> None:
    """Calculates values and display FIGURE 2 from ITU-R P.2108-1."""
    f_ghz = 3.0
    h_m = 5.0
    hm_m = 7.0 # or anything under 8 m for low-rise env.
    thetas = [0,10,20,30,40,50,60,70,80,90]
    loc_percents = [0.001, 0.01, 0.1, *np.arange(0.25, 100, 0.25), 99.9, 99.99, 99.999]
    losses = [[] for _ in range(len(thetas))]
    for i, theta in enumerate(thetas):
        for p in loc_percents:
            Lces, _pFcLoS = p2108.earth_space_clutter_loss(f_ghz, theta, p, h_m, hm_m)
            losses[i].append(Lces)

    fig, ax1 = plt.subplots()
    fig.set_size_inches(12, 6.75)
    ax1.set_xlim((-5, 30))
    ax1.set_xticks([*range(-5, 30+1, 5)])
    ax1.set_ylim((-1, 101))
    ax1.set_yticks([*range(0, 100+1, 10)])
    for i, theta in enumerate(thetas):
        ax1.plot(losses[i], loc_percents, label=f'{theta}°')
    ax1.set_title('FIGURE 2\nCumulative distribution of clutter loss not exceeded for 3 GHz\n' \
                  '5 metre ground terminal height; low-rise environment')
    ax1.set_xlabel('Clutter loss (dB)')
    ax1.set_ylabel('Percent of locations')
    ax1.legend()
    plt.grid(True, 'both','both')
    plt.show()


if __name__ == '__main__':
    figure_2()
