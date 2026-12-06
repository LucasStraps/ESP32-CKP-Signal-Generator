/*
 * RPM knob: reads the potentiometer on an ADC2 channel and turns it into an
 * engine speed from Stopped (0 rpm) up to the maximum RPM.
 *
 * Each read averages 16 ADC samples and goes through the RPM knob mapping
 * (Stopped zone, linear travel, 10 rpm rounding, hysteresis); see
 * rpm_knob_map.h.
 *
 * ADC2 works here because Wi-Fi is not used; enabling Wi-Fi would need the
 * RPM knob on an ADC1 pin instead.
 *
 * Call from one task only; not thread-safe.
 */
#ifndef RPM_KNOB_H
#define RPM_KNOB_H

#include <stdint.h>

#include "esp_err.h"

/* Configures the ADC2 channel of the RPM knob. Call once at boot. */
esp_err_t rpm_knob_init(int adc2_channel, uint32_t max_rpm);

/* Reads the RPM knob: 0 is Stopped, otherwise a multiple of 10 rpm. */
esp_err_t rpm_knob_read(uint32_t *rpm);

#endif /* RPM_KNOB_H */
