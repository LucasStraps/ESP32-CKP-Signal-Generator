/*
 * Trigger pattern catalogue: the built-in trigger patterns, in menu order.
 *
 * Plain C, no ESP-IDF dependency, so the PC tests check the same list the
 * firmware ships. Entries are not guaranteed valid: callers validate each
 * one with trigger_pattern_validate() and skip the invalid ones.
 */
#ifndef TRIGGER_PATTERN_CATALOGUE_H
#define TRIGGER_PATTERN_CATALOGUE_H

#include "trigger_pattern.h"

extern const trigger_pattern_t trigger_pattern_catalogue[];

/* Number of entries, counted from the array size (no end-of-table entry). */
extern const int trigger_pattern_catalogue_count;

#endif /* TRIGGER_PATTERN_CATALOGUE_H */
