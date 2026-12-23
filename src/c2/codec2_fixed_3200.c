// SPDX-License-Identifier: LGPL-2.1-only
// Fixed-point Codec 2 3200 encoder for MCUs without an FPU.
// Derived from the Codec 2 analysis, LPC/LSP conversion and scalar quantizers.
// The bitstream is standard Codec 2 3200; the analysis is intentionally not bit-exact.
#include "codec2_fixed_3200.h"

#include <string.h>

#include "quantise.h"

#define Q 20
#define ONE (1 << Q)
#define N 320
#define NW 279
#define WSTART (N / 2 - NW / 2)
#define LPC 10

static const uint16_t hann_q15[279] = {
  0, 4, 17, 38, 67, 105, 150, 205, 267, 338, 417, 504,
  599, 702, 813, 933, 1060, 1195, 1337, 1488, 1646, 1811, 1984, 2164,
  2352, 2547, 2748, 2957, 3173, 3395, 3624, 3860, 4102, 4350, 4604, 4864,
  5131, 5403, 5680, 5963, 6252, 6545, 6844, 7147, 7455, 7768, 8085, 8407,
  8732, 9062, 9395, 9731, 10071, 10415, 10761, 11110, 11462, 11817, 12173, 12532,
  12893, 13256, 13620, 13986, 14353, 14721, 15089, 15459, 15829, 16199, 16569, 16939,
  17309, 17679, 18047, 18415, 18782, 19148, 19512, 19875, 20236, 20595, 20951, 21306,
  21658, 22007, 22353, 22697, 23037, 23373, 23706, 24036, 24361, 24683, 25000, 25313,
  25621, 25924, 26223, 26516, 26805, 27088, 27365, 27637, 27904, 28164, 28418, 28666,
  28908, 29144, 29373, 29595, 29811, 30020, 30221, 30416, 30604, 30784, 30957, 31122,
  31280, 31431, 31573, 31708, 31835, 31955, 32066, 32169, 32264, 32351, 32430, 32501,
  32563, 32618, 32663, 32701, 32730, 32751, 32764, 32768, 32764, 32751, 32730, 32701,
  32663, 32618, 32563, 32501, 32430, 32351, 32264, 32169, 32066, 31955, 31835, 31708,
  31573, 31431, 31280, 31122, 30957, 30784, 30604, 30416, 30221, 30020, 29811, 29595,
  29373, 29144, 28908, 28666, 28418, 28164, 27904, 27637, 27365, 27088, 26805, 26516,
  26223, 25924, 25621, 25313, 25000, 24683, 24361, 24036, 23706, 23373, 23037, 22697,
  22353, 22007, 21658, 21306, 20951, 20595, 20236, 19875, 19512, 19148, 18782, 18415,
  18047, 17679, 17309, 16939, 16569, 16199, 15829, 15459, 15089, 14721, 14353, 13986,
  13620, 13256, 12893, 12532, 12173, 11817, 11462, 11110, 10761, 10415, 10071, 9731,
  9395, 9062, 8732, 8407, 8085, 7768, 7455, 7147, 6844, 6545, 6252, 5963,
  5680, 5403, 5131, 4864, 4604, 4350, 4102, 3860, 3624, 3395, 3173, 2957,
  2748, 2547, 2352, 2164, 1984, 1811, 1646, 1488, 1337, 1195, 1060, 933,
  813, 702, 599, 504, 417, 338, 267, 205, 150, 105, 67, 38,
  17, 4, 0
};

static const uint16_t acos_hz[257] = {
  0, 159, 225, 276, 319, 357, 391, 423, 453, 480, 507, 532,
  556, 579, 601, 623, 643, 664, 683, 703, 721, 740, 758, 775,
  792, 809, 826, 842, 858, 874, 890, 905, 920, 935, 950, 964,
  979, 993, 1007, 1021, 1035, 1048, 1062, 1075, 1089, 1102, 1115, 1128,
  1140, 1153, 1166, 1178, 1191, 1203, 1215, 1227, 1239, 1251, 1263, 1275,
  1287, 1299, 1310, 1322, 1333, 1345, 1356, 1368, 1379, 1390, 1401, 1412,
  1423, 1434, 1445, 1456, 1467, 1478, 1489, 1500, 1511, 1521, 1532, 1543,
  1553, 1564, 1574, 1585, 1595, 1606, 1616, 1627, 1637, 1647, 1658, 1668,
  1678, 1689, 1699, 1709, 1719, 1729, 1740, 1750, 1760, 1770, 1780, 1790,
  1800, 1810, 1820, 1830, 1840, 1850, 1860, 1870, 1880, 1890, 1900, 1910,
  1920, 1930, 1940, 1950, 1960, 1970, 1980, 1990, 2000, 2010, 2020, 2030,
  2040, 2050, 2060, 2070, 2080, 2090, 2100, 2110, 2120, 2130, 2140, 2150,
  2160, 2170, 2180, 2190, 2200, 2210, 2220, 2230, 2240, 2250, 2260, 2271,
  2281, 2291, 2301, 2311, 2322, 2332, 2342, 2353, 2363, 2373, 2384, 2394,
  2405, 2415, 2426, 2436, 2447, 2457, 2468, 2479, 2489, 2500, 2511, 2522,
  2533, 2544, 2555, 2566, 2577, 2588, 2599, 2610, 2621, 2632, 2644, 2655,
  2667, 2678, 2690, 2701, 2713, 2725, 2737, 2749, 2761, 2773, 2785, 2797,
  2809, 2822, 2834, 2847, 2860, 2872, 2885, 2898, 2911, 2925, 2938, 2952,
  2965, 2979, 2993, 3007, 3021, 3036, 3050, 3065, 3080, 3095, 3110, 3126,
  3142, 3158, 3174, 3191, 3208, 3225, 3242, 3260, 3279, 3297, 3317, 3336,
  3357, 3377, 3399, 3421, 3444, 3468, 3493, 3520, 3547, 3577, 3609, 3643,
  3681, 3724, 3775, 3841, 4000
};

static const uint16_t log2_frac[256] = {
  0, 369, 736, 1102, 1466, 1829, 2190, 2551, 2909, 3267, 3623, 3978,
  4331, 4683, 5034, 5384, 5732, 6079, 6425, 6769, 7112, 7454, 7795, 8134,
  8473, 8810, 9146, 9480, 9814, 10146, 10477, 10807, 11136, 11464, 11791, 12116,
  12440, 12764, 13086, 13407, 13727, 14046, 14363, 14680, 14996, 15310, 15624, 15937,
  16248, 16559, 16868, 17177, 17484, 17791, 18096, 18401, 18704, 19007, 19308, 19609,
  19909, 20207, 20505, 20802, 21098, 21393, 21687, 21980, 22272, 22564, 22854, 23144,
  23433, 23720, 24007, 24293, 24579, 24863, 25146, 25429, 25711, 25992, 26272, 26551,
  26830, 27108, 27384, 27660, 27936, 28210, 28484, 28757, 29029, 29300, 29571, 29840,
  30109, 30378, 30645, 30912, 31178, 31443, 31707, 31971, 32234, 32496, 32758, 33019,
  33279, 33538, 33797, 34055, 34312, 34569, 34825, 35080, 35334, 35588, 35841, 36094,
  36346, 36597, 36847, 37097, 37346, 37595, 37842, 38090, 38336, 38582, 38827, 39072,
  39316, 39559, 39802, 40044, 40286, 40527, 40767, 41006, 41246, 41484, 41722, 41959,
  42196, 42432, 42667, 42902, 43137, 43370, 43603, 43836, 44068, 44300, 44530, 44761,
  44990, 45220, 45448, 45676, 45904, 46131, 46357, 46583, 46809, 47034, 47258, 47482,
  47705, 47928, 48150, 48372, 48593, 48813, 49034, 49253, 49472, 49691, 49909, 50127,
  50344, 50560, 50776, 50992, 51207, 51422, 51636, 51850, 52063, 52276, 52488, 52700,
  52911, 53122, 53332, 53542, 53751, 53960, 54169, 54377, 54584, 54791, 54998, 55204,
  55410, 55615, 55820, 56025, 56229, 56432, 56635, 56838, 57040, 57242, 57443, 57644,
  57845, 58045, 58245, 58444, 58643, 58841, 59039, 59237, 59434, 59631, 59827, 60023,
  60219, 60414, 60609, 60803, 60997, 61190, 61384, 61576, 61769, 61961, 62152, 62343,
  62534, 62725, 62915, 63104, 63294, 63483, 63671, 63859, 64047, 64234, 64421, 64608,
  64794, 64980, 65166, 65351
};

static const uint16_t fixed_lsp_cb[LPC][32] = {
  {25, 50, 75, 100, 125, 150, 175, 200, 225, 250, 275, 300, 325, 350, 375, 400, 425, 450, 475, 500, 525, 550, 575, 600, 625, 650, 675, 700, 725, 750, 775, 800},
  {25, 50, 75, 100, 125, 150, 175, 200, 225, 250, 275, 300, 325, 350, 375, 400, 425, 450, 475, 500, 525, 550, 575, 600, 625, 650, 675, 700, 725, 750, 775, 800},
  {25, 50, 75, 100, 125, 150, 175, 200, 225, 250, 275, 300, 325, 350, 375, 400, 425, 450, 475, 500, 525, 550, 575, 600, 625, 650, 675, 700, 725, 750, 775, 800},
  {25, 50, 75, 100, 125, 150, 175, 200, 250, 300, 350, 400, 450, 500, 550, 600, 650, 700, 750, 800, 850, 900, 950, 1000, 1050, 1100, 1150, 1200, 1250, 1300, 1350, 1400},
  {25, 50, 75, 100, 125, 150, 175, 200, 250, 300, 350, 400, 450, 500, 550, 600, 650, 700, 750, 800, 850, 900, 950, 1000, 1050, 1100, 1150, 1200, 1250, 1300, 1350, 1400},
  {25, 50, 75, 100, 125, 150, 175, 200, 250, 300, 350, 400, 450, 500, 550, 600, 650, 700, 750, 800, 850, 900, 950, 1000, 1050, 1100, 1150, 1200, 1250, 1300, 1350, 1400},
  {25, 50, 75, 100, 125, 150, 175, 200, 225, 250, 275, 300, 325, 350, 375, 400, 425, 450, 475, 500, 525, 550, 575, 600, 625, 650, 675, 700, 725, 750, 775, 800},
  {25, 50, 75, 100, 125, 150, 175, 200, 225, 250, 275, 300, 325, 350, 375, 400, 425, 450, 475, 500, 525, 550, 575, 600, 625, 650, 675, 700, 725, 750, 775, 800},
  {25, 50, 75, 100, 125, 150, 175, 200, 225, 250, 275, 300, 325, 350, 375, 400, 425, 450, 475, 500, 525, 550, 575, 600, 625, 650, 675, 700, 725, 750, 775, 800},
  {25, 50, 75, 100, 125, 150, 175, 200, 225, 250, 275, 300, 325, 350, 375, 400, 425, 450, 475, 500, 525, 550, 575, 600, 625, 650, 675, 700, 725, 750, 775, 800}
};
static const int32_t bw_q[LPC + 1] = { 1048576, 1042285, 1036031, 1029815, 1023636, 1017494, 1011389, 1005321, 999289, 993293, 987333 };
static const uint64_t hann_power = 111937147848ull;


static int32_t mul(int32_t a, int32_t b)
{
	return (int32_t)(((int64_t)a * b) >> Q);
}

static int32_t div_q(int32_t a, int32_t b)
{
	return b != 0 ? (int32_t)(((int64_t)a * ONE) / b) : 0;
}

// log2 of a nonzero integer, Q16. The top eight mantissa bits select the table entry.
static int32_t log2_u64(uint64_t x)
{
	int msb = 0;
	uint64_t t = x;

	while (t >>= 1)
		msb++;
	uint8_t i = msb >= 8 ? (uint8_t)(x >> (msb - 8)) : (uint8_t)(x << (8 - msb));
	return msb * 65536 + log2_frac[i];
}

// 10*log10(x), Q16, from a log2(x) in the same format.
static int32_t db10(int32_t log2x)
{
	return (int32_t)(((int64_t)log2x * 197283 + 32768) >> 16);
}

static int energy_index(uint64_t raw, int32_t residual)
{
	if (raw == 0 || residual <= 0)
		return 0;
	// raw is sum((speech*hann_q15)^2)/2^30. hann_power is sum(hann_q15^2).
	// E = raw * residual * 2 / hann_power; residual is Q20 and is included as an integer here.
	int32_t loge = log2_u64(raw) + log2_u64((uint32_t)residual) - log2_u64(hann_power) + 65536;
	int32_t db = db10(loge);
	int32_t index = (int32_t)(((int64_t)(db + 10 * 65536) * 32 + 25 * 65536) / (50 * 65536));
	return index < 0 ? 0 : index > 31 ? 31 : index;
}

static int pitch_index(int period)
{
	if (period < 20)
		period = 20;
	if (period > 160)
		period = 160;
	// Wo=2*pi/p, linearly quantized between 2*pi/160 and 2*pi/20.
	int index = (128 * (160 - period) + (7 * period) / 2) / (7 * period);
	return index < 0 ? 0 : index > 127 ? 127 : index;
}


// ---- pitch and voicing (WaveX 1.8 test8) ----
// The estimate this replaces took the pitch from one 20 ms block of the full-band signal and called a half voiced from
// a 10 ms correlation over every lag. Against the reference coder a frame in twenty of steady speech got another pitch
// (often double or half), and with a real microphone (a DC offset, mains hum, hiss, 20 dB under full scale) four in
// ten did and every pause was coded as voiced: the decoder plays that as a buzz behind and between the words.
//
// Now the period is found the reference's way (its "non-linear pitch", nlp.c, in integers and only at the points
// used), set to the sample by a correlation at 8 kHz, and a half is voiced when the band under 900 Hz repeats at that
// period and stands over the noise floor. Measured against the reference on its own samples: 2 wrong periods in 353
// steady frames (16 before), 4 voiced halves in 90 silent frames (38 before); with the microphone above 1 and 2
// (120 and 180 before).
static const int16_t nlp_fir[48] = {
	-35, -36, -30, -14, 18, 66, 121, 169, 183, 141, 26, -158, -384, -596, -723, -686,
	-420, 106, 874, 1819, 2828, 3762, 4481, 4872, 4872, 4481, 3762, 2828, 1819, 874, 106, -420,
	-686, -723, -596, -384, -158, 26, 141, 183, 169, 121, 66, 18, -14, -30, -36, -35,
};
static const int16_t nlp_win[64] = {
	0, 81, 325, 728, 1286, 1995, 2847, 3833, 4944, 6169, 7495, 8909, 10398, 11946, 13539, 15159,
	16792, 18421, 20029, 21601, 23122, 24575, 25947, 27224, 28393, 29443, 30363, 31145, 31779, 32260, 32584, 32747,
	32747, 32584, 32260, 31779, 31145, 30363, 29443, 28393, 27224, 25947, 24575, 23122, 21601, 20029, 18421, 16792,
	15159, 13539, 11946, 10398, 8909, 7495, 6169, 4944, 3833, 2847, 1995, 1286, 728, 325, 81, 0,
};
static const int16_t nlp_cos[512] = {
	4096, 4096, 4095, 4093, 4091, 4088, 4085, 4081, 4076, 4071, 4065, 4059, 4052, 4044, 4036, 4027,
	4017, 4007, 3996, 3985, 3973, 3961, 3948, 3934, 3920, 3905, 3889, 3873, 3857, 3839, 3822, 3803,
	3784, 3765, 3745, 3724, 3703, 3681, 3659, 3636, 3612, 3588, 3564, 3539, 3513, 3487, 3461, 3433,
	3406, 3378, 3349, 3320, 3290, 3260, 3229, 3198, 3166, 3134, 3102, 3068, 3035, 3001, 2967, 2932,
	2896, 2861, 2824, 2788, 2751, 2713, 2675, 2637, 2598, 2559, 2520, 2480, 2440, 2399, 2359, 2317,
	2276, 2234, 2191, 2149, 2106, 2062, 2019, 1975, 1931, 1886, 1842, 1797, 1751, 1706, 1660, 1614,
	1567, 1521, 1474, 1427, 1380, 1332, 1285, 1237, 1189, 1141, 1092, 1044, 995, 946, 897, 848,
	799, 750, 700, 651, 601, 551, 501, 451, 401, 351, 301, 251, 201, 151, 101, 50,
	0, -50, -101, -151, -201, -251, -301, -351, -401, -451, -501, -551, -601, -651, -700, -750,
	-799, -848, -897, -946, -995, -1044, -1092, -1141, -1189, -1237, -1285, -1332, -1380, -1427, -1474, -1521,
	-1567, -1614, -1660, -1706, -1751, -1797, -1842, -1886, -1931, -1975, -2019, -2062, -2106, -2149, -2191, -2234,
	-2276, -2317, -2359, -2399, -2440, -2480, -2520, -2559, -2598, -2637, -2675, -2713, -2751, -2788, -2824, -2861,
	-2896, -2932, -2967, -3001, -3035, -3068, -3102, -3134, -3166, -3198, -3229, -3260, -3290, -3320, -3349, -3378,
	-3406, -3433, -3461, -3487, -3513, -3539, -3564, -3588, -3612, -3636, -3659, -3681, -3703, -3724, -3745, -3765,
	-3784, -3803, -3822, -3839, -3857, -3873, -3889, -3905, -3920, -3934, -3948, -3961, -3973, -3985, -3996, -4007,
	-4017, -4027, -4036, -4044, -4052, -4059, -4065, -4071, -4076, -4081, -4085, -4088, -4091, -4093, -4095, -4096,
	-4096, -4096, -4095, -4093, -4091, -4088, -4085, -4081, -4076, -4071, -4065, -4059, -4052, -4044, -4036, -4027,
	-4017, -4007, -3996, -3985, -3973, -3961, -3948, -3934, -3920, -3905, -3889, -3873, -3857, -3839, -3822, -3803,
	-3784, -3765, -3745, -3724, -3703, -3681, -3659, -3636, -3612, -3588, -3564, -3539, -3513, -3487, -3461, -3433,
	-3406, -3378, -3349, -3320, -3290, -3260, -3229, -3198, -3166, -3134, -3102, -3068, -3035, -3001, -2967, -2932,
	-2896, -2861, -2824, -2788, -2751, -2713, -2675, -2637, -2598, -2559, -2520, -2480, -2440, -2399, -2359, -2317,
	-2276, -2234, -2191, -2149, -2106, -2062, -2019, -1975, -1931, -1886, -1842, -1797, -1751, -1706, -1660, -1614,
	-1567, -1521, -1474, -1427, -1380, -1332, -1285, -1237, -1189, -1141, -1092, -1044, -995, -946, -897, -848,
	-799, -750, -700, -651, -601, -551, -501, -451, -401, -351, -301, -251, -201, -151, -101, -50,
	0, 50, 101, 151, 201, 251, 301, 351, 401, 451, 501, 551, 601, 651, 700, 750,
	799, 848, 897, 946, 995, 1044, 1092, 1141, 1189, 1237, 1285, 1332, 1380, 1427, 1474, 1521,
	1567, 1614, 1660, 1706, 1751, 1797, 1842, 1886, 1931, 1975, 2019, 2062, 2106, 2149, 2191, 2234,
	2276, 2317, 2359, 2399, 2440, 2480, 2520, 2559, 2598, 2637, 2675, 2713, 2751, 2788, 2824, 2861,
	2896, 2932, 2967, 3001, 3035, 3068, 3102, 3134, 3166, 3198, 3229, 3260, 3290, 3320, 3349, 3378,
	3406, 3433, 3461, 3487, 3513, 3539, 3564, 3588, 3612, 3636, 3659, 3681, 3703, 3724, 3745, 3765,
	3784, 3803, 3822, 3839, 3857, 3873, 3889, 3905, 3920, 3934, 3948, 3961, 3973, 3985, 3996, 4007,
	4017, 4027, 4036, 4044, 4052, 4059, 4065, 4071, 4076, 4081, 4085, 4088, 4091, 4093, 4095, 4096,
};
#define PB 240			// the pitch band: the 480 samples of history at 4 kHz
#define PW 80			// 20 ms of it
#define PV_START 36000		// a half turns voiced at this much repeat (Q16), stays voiced down to PV_STAY
#define PV_STAY 29000
#define PV_MIN 400		// pitch-band power (mean square) under this is never voiced,
#define PV_OVER 4		// nor under this many times the floor's power (6 dB),
#define PV_CAP 10000		// the floor counted no higher than this (about 100 in 32768, -50 dBFS)
#define PV_NLP 77		// 0.3: a sub-multiple's peak against the largest (Q8)

static uint32_t pv_isqrt(uint64_t x)
{
	uint64_t r = 0, bit = 1ull << 62;
	while (bit > x) bit >>= 2;
	while (bit) { if (x >= r + bit) { x -= r + bit; r = (r >> 1) + bit; } else r >>= 1; bit >>= 2; }
	return (uint32_t)r;
}
// How well 20 ms of the pitch band about c repeat p samples away (dir -1: earlier, +1: later): corr / sqrt(E * Ep), Q16.
// Unlike 2*corr/(E+Ep) it doesn't fall where the voice is growing or dying away
static int32_t pv_score(const int16_t *z, int c, int p, int dir)
{
	const int16_t *a = z + c - PW / 2, *b = a + dir * p;
	if (b < z || b + PW > z + PB) return 0;
	int32_t corr = 0, ea = 0, eb = 0;
	for (int n = 0; n < PW; n++) { corr += a[n] * b[n]; ea += a[n] * a[n]; eb += b[n] * b[n]; }
	if (corr <= 0) return 0;
	return (int32_t)(((int64_t)corr << 16) / ((int64_t)pv_isqrt((uint64_t)(uint32_t)ea * (uint32_t)eb) + 1));
}
// The band the pitch lives in: under about 900 Hz ((1 6 15 20 15 6 1)/64), every second sample, scaled to 10 bits.
// Returns its power (mean square, unscaled) over the newest 20 ms
static int32_t __attribute__((noinline)) pv_band(const int16_t *sn, int32_t mean, int16_t *z)
{
	static const int8_t h[7] = { 1, 6, 15, 20, 15, 6, 1 };
	int32_t t[PB], peak = 0;
	int shift = 0;
	for (int i = 0; i < PB; i++) {
		int32_t acc = 0;
		for (int k = -3; k <= 3; k++) { int j = 2 * i + k; if (j < 0) j = 0; if (j > 479) j = 479; acc += h[k + 3] * (sn[j] - mean); }
		t[i] = acc >> 6;
		int32_t m = t[i] < 0 ? -t[i] : t[i]; if (m > peak) peak = m;
	}
	while ((peak >> shift) > 1023) shift++;
	for (int i = 0; i < PB; i++) z[i] = (int16_t)(t[i] >> shift);
	int64_t lev = 0;
	for (int i = 160; i < PB; i++) lev += (int64_t)t[i] * t[i];
	lev /= 80;
	return lev > 0x3FFFFFFF ? 0x3FFFFFFF : (int32_t)lev;
}
// The period in samples (20..160) of the 40 ms sn[160..479]: the squared signal carries the pitch as its strongest low
// component whatever the formants do. DC out, a 600 Hz low pass, every fifth sample (1.6 kHz), a raised cosine over the
// 64 kept, and the power every 3.125 Hz from 50 to 400 Hz. The largest is the pitch or a multiple of it: a half, a
// third... that also stands out (more easily near the last frame's pitch) is taken instead
static int __attribute__((noinline)) pv_period(struct CODEC2 *c2, const int16_t *sn, int32_t mean)
{
	int16_t sq[420];		// squared, DC removed: samples 60..479
	int sh = 0; int32_t pk = 0, x1 = 0, y1 = 0;
	for (int i = 60; i < 480; i++) { int32_t m = sn[i] - mean; if (m < 0) m = -m; if (m > pk) pk = m; }
	while ((pk >> sh) > 2047) sh++;
	for (int i = 60; i < 480; i++) {
		int32_t v = (sn[i] - mean) >> sh; v = (v * v) >> 8;
		int32_t y = v - x1 + (y1 * 243 >> 8);	// 0.95
		x1 = v; y1 = y; sq[i - 60] = (int16_t)(y > 32767 ? 32767 : y < -32768 ? -32768 : y);
	}
	int32_t f[64], fpk = 0;
	for (int i = 0; i < 64; i++) {
		int32_t acc = 0; const int16_t *q = sq + (160 + 5 * i - 60);
		for (int k = 0; k < 48; k++) acc += nlp_fir[k] * q[-k];
		f[i] = (acc >> 15) * nlp_win[i] >> 11;
		int32_t m = f[i] < 0 ? -f[i] : f[i]; if (m > fpk) fpk = m;
	}
	int fs = 0; while ((fpk >> fs) > 2047) fs++;
	for (int i = 0; i < 64; i++) f[i] >>= fs;
	uint32_t pw[131], gmax = 0;
	int gbin = 16;
	for (int b = 15; b <= 129; b++) {
		int32_t re = 0, im = 0;
		for (int i = 0; i < 64; i++) { unsigned ph = (unsigned)(b * i) & 511u; re += f[i] * nlp_cos[ph]; im += f[i] * nlp_cos[(ph + 384u) & 511u]; }
		re >>= 14; im >>= 14;
		pw[b] = (uint32_t)(re * re + im * im);
		if (b >= 16 && b <= 128 && pw[b] > gmax) { gmax = pw[b]; gbin = b; }
	}
	int cbin = gbin, pbin = c2->pv_bin;
	for (int mult = 2; gbin / mult >= 16; mult++) {
		int b = gbin / mult, lo = b * 4 / 5, hi = b * 6 / 5, lbin = 0;
		if (lo < 16) lo = 16;
		uint32_t thr = (uint32_t)(((uint64_t)gmax * (pbin > lo && pbin < hi ? PV_NLP / 2 : PV_NLP)) >> 8), lmax = 0;
		for (int k = lo; k <= hi; k++) if (pw[k] > lmax) { lmax = pw[k]; lbin = k; }
		if (lmax > thr && pw[lbin - 1] < lmax && pw[lbin + 1] < lmax) cbin = lbin;
	}
	c2->pv_bin = (uint8_t)cbin;
	int period = (2560 + cbin / 2) / cbin;		// 8000 / (bin * 3.125)
	if (period < 20) period = 20;
	if (period > 160) period = 160;
	// to the sample, on the signal itself, within what 3 Hz resolves
	int sh2 = 0, span = period / 14 + 1, p0 = period;
	int32_t bs = -1;
	while ((pk >> sh2) > 1023) sh2++;
	for (int p = p0 - span; p <= p0 + span; p++) {
		if (p < 20 || p > 160) continue;
		int32_t corr = 0, ea = 0, eb = 0;
		for (int n = 240; n < 400; n++) { int32_t a = (sn[n] - mean) >> sh2, b = (sn[n - p] - mean) >> sh2; corr += a * b; ea += a * a; eb += b * b; }
		int32_t sc = corr > 0 ? (int32_t)(((int64_t)corr << 16) / (((int64_t)ea + eb) / 2 + 1)) : 0;
		if (sc > bs) { bs = sc; period = p; }
	}
	return period;
}
// Voicing of the two halves at that period. (A function of its own, as pv_period is: their buffers are never on the
// stack together)
static void __attribute__((noinline)) pv_voicing(struct CODEC2 *c2, const int16_t *sn, int32_t mean, int period, int voiced[2])
{
	int16_t z[PB];
	int32_t lev = pv_band(sn, mean, z);
	// the floor: the quietest 20 ms of the last 1.6 s (8 blocks of 0.2 s), so a pause's hum or hiss sets it within a
	// word or two and a noise that rises is followed
	if (c2->pv_n == 0 || lev < c2->pv_min[c2->pv_blk]) c2->pv_min[c2->pv_blk] = lev;
	if (++c2->pv_n >= 10) { c2->pv_n = 0; c2->pv_blk = (uint8_t)((c2->pv_blk + 1) & 7); }
	int32_t floor = 0x3FFFFFFF;
	for (int i = 0; i < 8; i++) if (c2->pv_min[i] < floor) floor = c2->pv_min[i];
	// (no higher than PV_CAP: a voice that doesn't pause for 1.6 s, a held note, is its own floor otherwise)
	if (floor > PV_CAP) floor = PV_CAP;
	int loud = lev > PV_MIN && lev > PV_OVER * (int64_t)floor;

	int prev = c2->fixed_pitch / 2, pick = (period + 1) / 2;
	// The reference's window spans 35 ms about a half's centre and calls it voiced when the harmonics fit anywhere in
	// it (a word's first and last frames). So: the repeat measured every 10 ms (the first against what follows, the
	// rest against what came before), a half voiced when it is there at its centre or 10 ms either side
	int32_t vv[4];
	for (int j = 0; j < 4; j++) {
		int c = 80 + 40 * j, dir = j ? -1 : 1;
		int32_t v = 0;
		for (int p = pick - 1; p <= pick + 1; p++) if (p >= 10 && p <= 80) { int32_t x = pv_score(z, c, p, dir); if (x > v) v = x; }
		if (j < 2 && c2->pv_was && prev >= 10 && prev <= 80)	// (the older half may still be at the last frame's pitch)
			for (int p = prev - 1; p <= prev + 1; p++) { int32_t x = pv_score(z, c, p, dir); if (x > v) v = x; }
		vv[j] = v;
	}
	for (int h = 0; h < 2; h++) {
		int32_t v = vv[h + 1];
		if (vv[h] > v) v = vv[h];
		if (vv[h + 2] > v) v = vv[h + 2];
		voiced[h] = loud && v >= (c2->pv_was ? PV_STAY : PV_START);
		c2->pv_was = (uint8_t)voiced[h];
	}
}
static void analyse_pv(struct CODEC2 *c2, int voiced[2])
{
	const int16_t *sn = c2->fixed_sn;	// 480: [0,160) older, [160,480) the two blocks the LPC sees; the halves' centres 240, 320
	int32_t mean = 0;
	for (int i = 0; i < 480; i++) mean += sn[i];
	mean /= 480;
	int period = pv_period(c2, sn, mean);
	pv_voicing(c2, sn, mean, period, voiced);
	if (voiced[0] || voiced[1]) c2->fixed_pitch = (int16_t)period;
}

static int32_t cheb(const int32_t *coef, int32_t x)
{
	int32_t t0 = ONE, t1 = x;
	int32_t sum = coef[5] + mul(coef[4], x);
	int32_t twox = 2 * x;

	for (int i = 2; i <= 5; i++) {
		int32_t t = mul(twox, t1) - t0;
		sum += mul(coef[5 - i], t);
		t0 = t1;
		t1 = t;
	}
	return sum;
}

static int lpc_to_lsp_hz(const int32_t *a, int *hz)
{
	int32_t p[LPC + 1] = { ONE }, q[LPC + 1] = { ONE };
	int roots = 0;

	for (int i = 1; i <= 5; i++) {
		p[i] = a[i] + a[LPC + 1 - i] - p[i - 1];
		q[i] = a[i] - a[LPC + 1 - i] + q[i - 1];
	}
	for (int i = 0; i < 5; i++) {
		p[i] *= 2;
		q[i] *= 2;
	}
	int32_t xl = ONE;
	const int32_t delta = ONE / 100;
	for (int j = 0; j < LPC; j++) {
		const int32_t *poly = (j & 1) ? q : p;
		int32_t left = cheb(poly, xl);
		int found = 0;
		int32_t xm = 0;
		while (xl >= -ONE) {
			int32_t xr = xl - delta;
			int32_t right = cheb(poly, xr);
			if ((right <= 0 && left >= 0) || (right >= 0 && left <= 0)) {
				for (int k = 0; k < 6; k++) {
					xm = (xl + xr) / 2;
					int32_t mid = cheb(poly, xm);
					if ((mid <= 0 && left >= 0) || (mid >= 0 && left <= 0))
						xr = xm;
					else {
						xl = xm;
						left = mid;
					}
				}
				xm = (xl + xr) / 2;
				xl = xm;
				found = 1;
				roots++;
				break;
			}
			xl = xr;
			left = right;
		}
		if (!found)
			break;
		// acos(x), in Hz, through a 256-interval interpolating table.
		uint32_t pos = (uint32_t)(((int64_t)(ONE - xm) * 256) >> 1);
		unsigned i = pos >> Q;
		if (i >= 256)
			hz[j] = 4000;
		else {
			uint32_t f = pos & (ONE - 1);
			hz[j] = (int)(acos_hz[i] + (((uint64_t)(acos_hz[i + 1] - acos_hz[i]) * f) >> Q));
		}
	}
	return roots;
}

static void analyse_lpc(const int16_t *history, int *hz, uint64_t *raw_out, int32_t *residual_out)
{
	int16_t w[N], x[N];
	uint64_t raw = 0;
	int peak = 0;

	memset(w, 0, sizeof w);
	for (int i = 0; i < NW; i++) {
		int32_t v = ((int32_t)history[WSTART + i] * hann_q15[i]) >> 15;
		w[WSTART + i] = (int16_t)v;
		raw += (uint32_t)(v * v);
		int a = v < 0 ? -v : v;
		if (a > peak)
			peak = a;
	}
	*raw_out = raw;
	if (raw == 0) {
		for (int i = 0; i < LPC; i++)
			hz[i] = i * 4000 / LPC;
		*residual_out = 0;
		return;
	}
	int shift = 0, p = peak;
	while (p > 2048) { p >>= 1; shift--; }
	while (p < 1024 && shift < 6) { p <<= 1; shift++; }
	for (int i = 0; i < N; i++)
		x[i] = shift >= 0 ? (int16_t)(w[i] << shift) : (int16_t)(w[i] >> -shift);

	int32_t r[LPC + 1] = { 0 }, rn[LPC + 1];
	for (int j = 0; j <= LPC; j++)
		for (int i = WSTART; i < WSTART + NW - j; i++)
			r[j] += (int32_t)x[i] * x[i + j];
	if (r[0] <= 0) {
		for (int i = 0; i < LPC; i++)
			hz[i] = i * 4000 / LPC;
		*residual_out = 0;
		return;
	}
	for (int i = 0; i <= LPC; i++)
		rn[i] = (int32_t)(((int64_t)r[i] * ONE) / r[0]);

	int32_t a[LPC + 1] = { ONE }, prev[LPC + 1] = { 0 };
	int32_t e = ONE;
	for (int i = 1; i <= LPC; i++) {
		int32_t sum = rn[i];
		for (int j = 1; j < i; j++)
			sum += mul(prev[j], rn[i - j]);
		int32_t k = e > 0 ? -div_q(sum, e) : 0;
		if (k > ONE || k < -ONE)
			k = 0;
		a[i] = k;
		for (int j = 1; j < i; j++)
			a[j] = prev[j] + mul(k, prev[i - j]);
		e = mul(e, ONE - mul(k, k));
		for (int j = 1; j <= i; j++)
			prev[j] = a[j];
	}
	for (int i = 1; i <= LPC; i++)
		a[i] = mul(a[i], bw_q[i]);
	*residual_out = e;
	if (lpc_to_lsp_hz(a, hz) != LPC)
		for (int i = 0; i < LPC; i++)
			hz[i] = i * 4000 / LPC;
}

void codec2_fixed_3200_init(struct CODEC2 *c2)
{
	for (int i = 0; i < 480; i++)
		c2->fixed_sn[i] = 1;
	c2->fixed_pitch = 80;
	c2->pv_was = 0; c2->pv_bin = 0; c2->pv_n = 0; c2->pv_blk = 0; c2->hp_x[0] = c2->hp_x[1] = 0; c2->hp_y[0] = c2->hp_y[1] = 0;
	for (int i = 0; i < 8; i++) c2->pv_min[i] = 0x3FFFFFFF;
}

void codec2_fixed_3200_encode(struct CODEC2 *c2, unsigned char *bits, short speech[])
{
	unsigned nbit = 0;
	int voiced[2], hz[LPC];
	uint64_t raw;
	int32_t residual;

	memmove(c2->fixed_sn, c2->fixed_sn + 160, 320 * sizeof(int16_t));
	// the microphone as it comes has a DC offset and hum: two first-order high passes at 100 Hz before anything is
	// measured (a constant offset alone repeats perfectly at every lag, and the LPC spends its poles on it)
	for (int i = 0; i < 160; i++) {
		int32_t v = speech[i] * 256;
		for (int k = 0; k < 2; k++) { int32_t y = v - c2->hp_x[k] + (int32_t)(((int64_t)c2->hp_y[k] * 60390) >> 16); c2->hp_x[k] = v; c2->hp_y[k] = y; v = y; }
		v >>= 8;
		c2->fixed_sn[320 + i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
	}
	analyse_pv(c2, voiced);
	analyse_lpc(c2->fixed_sn + 160, hz, &raw, &residual);

	memset(bits, 0, 8);
	pack(bits, &nbit, voiced[0], 1);
	pack(bits, &nbit, voiced[1], 1);
	pack(bits, &nbit, pitch_index(c2->fixed_pitch), 7);
	pack(bits, &nbit, energy_index(raw, residual), 5);
	int previous = 0;
	for (int i = 0; i < LPC; i++) {
		int target = i == 0 ? hz[i] : hz[i] - previous;
		int lo = 0, hi = 31;
		if (target <= (int)fixed_lsp_cb[i][0]) {
			lo = 0;
		} else if (target >= (int)fixed_lsp_cb[i][31]) {
			lo = 31;
		} else {
			while (lo + 1 < hi) {
				int mid = (lo + hi) / 2;
				if ((int)fixed_lsp_cb[i][mid] <= target)
					lo = mid;
				else
					hi = mid;
			}
			if (target - (int)fixed_lsp_cb[i][lo] > (int)fixed_lsp_cb[i][hi] - target)
				lo = hi;
		}
		pack(bits, &nbit, lo, 5);
		previous += fixed_lsp_cb[i][lo];
	}
}
