/*
    libzint - the open source barcode library
    Copyright (C) 2026 Robin Stuart <rstuart114@gmail.com>

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions
    are met:

    1. Redistributions of source code must retain the above copyright
       notice, this list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright
       notice, this list of conditions and the following disclaimer in the
       documentation and/or other materials provided with the distribution.
    3. Neither the name of the project nor the names of its contributors
       may be used to endorse or promote products derived from this software
       without specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
    ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
    IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
    ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE
    FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
    DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
    OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
    HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
    LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
    OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
    SUCH DAMAGE.
 */
/* SPDX-License-Identifier: BSD-3-Clause */

#include <math.h>
#include "testcommon.h"

static int test_closedbl(double ret, double expected, double delta) {
	const double low = expected - delta, high = expected + delta;
	return ret >= low && ret <= high;
}

static void test_perf_samples(const testCtx *const p_ctx) {
    int debug = p_ctx->debug;

    struct item {
		clock_t samples[20];
		int length;

        double expected_mean;
        double expected_median;
        double expected_stddev;
        double expected_cv;
		const char *expected_reliability_rel;
    };
    /* s/\/\*[ 0-9]*\*\//\=printf("\/\*%3d*\/", line(".") - line("'<")): */
    static const struct item data[] = {
		/*  0*/ { { 1, 2, 3, 4 }, 4, 2.5, 2.5, 1.29, 51.63, "Poor" },
		/*  1*/ { { 1, 2, 3, 4, 5 }, 5, 3, 3, 1.581, 52.7, "Poor" },
		/*  2*/ { { 5, 1, 3, 4, 2 }, 5, 3, 3, 1.581, 52.7, "Poor" },
		/*  3*/ { { 41 }, 1, 41, 41, 0, 0, "Excellent" },
		/*  4*/ { { 0 }, 0, 0, 0, 0, -1, "Fail" },
		/*  5*/ { { 0 }, 1, 0, 0, 0, -1, "Fail" },
		/*  6*/ { { 0, 0 }, 2, 0, 0, 0, -1, "Fail" },
		/*  7*/ { { 50, 51, 49, 50, 52, 48, 50, 51, 59, 1000 }, 10, 146, 50.5, 300.0799, 205.53, "Poor" },
		/*  8*/ { { 1000000, 2000000, 3000000 }, 3, 2000000, 2000000, 1000000, 50, "Poor" },
		/*  9*/ { { 1, 2, 3 }, 3, 2, 2, 1, 50, "Poor" },
		/* 10*/ { { 1, 2, 3, 4, 5, 6 }, 6, 3.5, 3.5, 1.87, 53.45, "Poor" },
		/* 11*/ { { 1, 2, 30, 4, 5, 6 }, 6, 8, 4.5, 10.936, 136.7, "Poor" },
		/* 12*/ { { 1, 2, 3, 4, 5, 6, 7 }, 7, 4, 4, 2.16, 54, "Poor" },
		/* 13*/ { { 1, 2, 3, 4, 5, 62, 7 }, 7, 12, 4, 22.135, 184.46, "Poor" },
		/* 14*/ { { 2005, 2057, 2027, 2017, 1952, 2042, 2064, 2029, 2051, 2039, 1958, 1955, 2056, 2030, 2016, 2031, 1975, 1956, 1991, 2380 }, 20, 2031.5500000000002, 2028, 89.91, 4.42, "Excellent" },
		/* 15*/ { { 8, 10 }, 2, 9, 9, 1.414, 15.71, "Good" },
		/* 16*/ { { 2, 4, 4, 4, 5, 5, 7, 9 }, 8, 5, 4.5, 2.13808, 42.761, "Moderate" },
		/* 17*/ { { 9, 10, 11 }, 3, 10, 10, 1, 10, "Good" },
		/* 18*/ { { 5, 5, 5, 5 }, 4, 5, 5, 0, 0, "Excellent" },
		/* 19*/ { { 1, 50, 100 }, 3, 50.333333333333329, 50, 49.5, 98.34, "Poor" },
		/* 20*/ { { 10000, 10010, 9990, 10000, 10005 }, 5, 10001, 10000, 7.416, 0.07, "Excellent" },
    };
    const int data_size = ARRAY_SIZE(data);
    int i;

	(void)debug;

    testStart(p_ctx->func_name);

    for (i = 0; i < data_size; i++) {
		int j;
		clock_t sorted_samples[20] = {0};
		double mean_ret, median_ret, stddev_ret, cv_ret;
		const char *reliability_ret;

        if (testContinue(p_ctx, i)) continue;

		mean_ret = testUtilPerfSamplesMean(data[i].samples, data[i].length);
		assert_equaldbl(mean_ret, data[i].expected_mean, "i:%d testUtilPerfSamplesMean ret %.17g != %.17g\n",
						i, mean_ret, data[i].expected_mean);

		for (j = 0; j < data[i].length; j++) sorted_samples[j] = data[i].samples[j];
		testUtilPerfSamplesSort(sorted_samples, data[i].length);

		median_ret = testUtilPerfSamplesMedian(sorted_samples, data[i].length, 1 /*pre_sorted*/);
		assert_equaldbl(median_ret, data[i].expected_median, "i:%d testUtilPerfSamplesMedian ret %.17g != %.17g\n",
						i, median_ret, data[i].expected_median);

		stddev_ret = testUtilPerfStdDev(data[i].samples, data[i].length, data[i].expected_mean);
		assert_nonzero(test_closedbl(stddev_ret, data[i].expected_stddev, 0.001),
						"i:%d testUtilPerfStdDev ret %.17g != %.17g\n",
						i, stddev_ret, data[i].expected_stddev);

		cv_ret = testUtilPerfCV(data[i].samples, data[i].length, data[i].expected_mean);
		assert_nonzero(test_closedbl(cv_ret, data[i].expected_cv, 0.01),
						"i:%d testUtilPerfCV ret %.17g != %.17g\n",
						i, cv_ret, data[i].expected_cv);

		reliability_ret = testUtilPerfReliability(cv_ret);
		assert_zero(strcmp(reliability_ret, data[i].expected_reliability_rel),
					"i:%d testUtilPerfReliability %s != %s\n",
					i, reliability_ret, data[i].expected_reliability_rel);
    }

    testFinish();
}

int main(int argc, char *argv[]) {

    testFunction funcs[] = { /* name, func */
        { "test_perf_samples", test_perf_samples },
    };

    testRun(argc, argv, funcs, ARRAY_SIZE(funcs));

    testReport();

    return 0;
}

/* vim: set ts=4 sw=4 et : */
