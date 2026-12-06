/*
 * Signal generator: puts a trigger pattern's CKP and CMP on two GPIOs.
 *
 * One GPTimer at 10 MHz fires an alarm interrupt every half tooth position
 * (one step of the trigger pattern's step table). The interrupt writes CKP
 * and CMP in a single register write and schedules the next alarm from the
 * previous alarm value, so timing error never accumulates. See ADR 0001.
 *
 * RPM 0 is Stopped: the engine cycle holds at the current step with CKP low
 * and CMP at its last level, and a non-zero RPM resumes from that step.
 * RPMs whose step would be shorter than 20 us are clamped to the trigger
 * pattern's RPM limit; signal_generator_rpm() tells the RPM actually
 * generated, and entering or leaving the clamp is logged once.
 *
 * Call from one task only, the one that called signal_generator_init(): the
 * alarm interrupt runs on that task's core, and start and stop refuse to run
 * on another core. Not thread-safe.
 */
#ifndef SIGNAL_GENERATOR_H
#define SIGNAL_GENERATOR_H

#include <stdint.h>

#include "esp_err.h"
#include "trigger_pattern.h"

/* Timer resolution: one tick is 100 ns. */
#define SIGNAL_GENERATOR_TICK_HZ 10000000u

/*
 * Configures the CKP and CMP GPIOs as outputs, both low, and prepares the
 * timer. Both pins must be distinct output-capable GPIOs below 32.
 * Call once at boot.
 */
esp_err_t signal_generator_init(int ckp_gpio, int cmp_gpio);

/*
 * Starts generating the trigger pattern at the given RPM (0 = Stopped) from
 * the start of the engine cycle (tooth position 1, CMP low). If already
 * running, the previous trigger pattern is stopped first. The trigger
 * pattern must be valid; it is copied (name included), so the caller's copy
 * may go away.
 */
esp_err_t signal_generator_start(const trigger_pattern_t *pattern, uint32_t rpm);

/*
 * Changes the RPM while running (0 = Stopped). Takes effect from the next
 * step: the sequence of tooth positions is never interrupted. Setting the
 * same RPM again does nothing.
 */
esp_err_t signal_generator_set_rpm(uint32_t rpm);

/*
 * RPM actually generated: the RPM last asked for, clamped to the trigger
 * pattern's RPM limit. 0 when Stopped or not running.
 */
uint32_t signal_generator_rpm(void);

/* Stops generating and drives both CKP and CMP low. */
esp_err_t signal_generator_stop(void);

#endif /* SIGNAL_GENERATOR_H */
