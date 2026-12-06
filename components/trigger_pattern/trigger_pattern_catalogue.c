#include "trigger_pattern_catalogue.h"

/*
 * One line per trigger pattern, same layout as v1:
 *   {"Name", total teeth, missing teeth, {CMP edges...}, CMP edge count}
 * CMP edges are tooth positions 1..2N over the engine cycle; tooth position 1
 * is the first tooth after the gap.
 */
const trigger_pattern_t trigger_pattern_catalogue[] = {
    {"VW EA111 60-2", 60, 2, {14, 19, 27, 49, 57, 79, 104, 110}, 8},
    {"Fiat Fire 60-2", 60, 2, {8, 30, 38, 59, 68, 99}, 6},
};

const int trigger_pattern_catalogue_count =
    (int)(sizeof trigger_pattern_catalogue / sizeof trigger_pattern_catalogue[0]);
