/**
 * @file    Benchmark.h
 * @brief   Performance comparison of the two containers. Provided complete.
 *
 * @details
 * PROVIDED FOR YOU. Neither this file nor Benchmark.cpp needs to be written
 * or changed.
 *
 * Your job with the benchmark is to READ it, RUN it, and ANALYZE the
 * results in BENCHMARK_ANALYSIS. Several of the questions in that document
 * can only be answered by reading Benchmark.cpp, not by reading its output.
 *
 * @section why Why this is provided rather than assigned
 *
 * Benchmarking has its own set of traps, and none of them is what this
 * course is assessing:
 *
 *   - a single operation is faster than the clock can measure, so a naive
 *     benchmark reports 0.000000 for everything and "proves" that the two
 *     containers perform identically
 *
 *   - a loop whose result is never used can legally be deleted entirely by
 *     an optimizing compiler, so the measurement vanishes
 *
 *   - comparing two containers holding different keys in different
 *     quantities measures the difference in the keys, not in the containers
 *
 * Getting these wrong does not produce no conclusion. It produces a
 * confident, sincere, WRONG conclusion -- which is worse. So the measurement
 * is given to you correctly built, and the analysis is yours.
 *
 * @section arc What it measures
 *
 *   1  exact lookup    container varies    the hash table should win
 *   2  prefix query    container varies    the tree should win
 *   3  range query     ALGORITHM varies    lower_bound should win
 *
 * Measurements 1 and 2 ask which container to choose. Measurement 3 asks
 * whether, having chosen one, you then use it properly. Each isolates
 * exactly one variable, which is what makes the results worth believing.
 *
 * @author  Juan O. Lopez
 */

#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "ChartTimeline.h"
#include "SongIndex.h"


/**
 * @brief  Runs all three measurements and prints the results.
 *
 * @param timeline The date index. Measurement 3 uses all_weeks() and
 *                 weeks_in_range().
 * @param songs    The song index. Measurements 1 and 2 build their test
 *                 containers from all_songs().
 *
 * @note Needs BOTH halves of the project working. With skeleton stubs still
 *       in place you will get empty tables and explicit complaints about
 *       which method is missing, which is correct behavior rather than a
 *       crash.
 */
void run_benchmark(const ChartTimeline& timeline, const SongIndex& songs);


#endif  // BENCHMARK_H
