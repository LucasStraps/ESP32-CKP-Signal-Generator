---
name: New trigger pattern
about: Propose a trigger pattern for an engine that is not in the catalogue yet
title: "New trigger pattern: <engine>"
---

<!--
See "Trigger pattern format" in the README for the terms used here.
Tooth positions run 1..2N across the engine cycle (two crankshaft
revolutions); position 1 is the first tooth after the gap, and missing teeth
still occupy positions.
-->

## Engine

- Make and model:
- Engine (code, displacement):
- Years / ECU, if known:

## Crank trigger wheel (CKP)

- Total teeth per revolution, missing teeth included (N):
- Missing teeth in the gap (M):

## CMP edges

Tooth positions (1..2N) at which the CMP changes level, in order. CMP is
assumed low at tooth position 1. The count must be even.

- CMP edges:

## Proposed catalogue line

```c
{"Name", N, M, {CMP edges...}, CMP edge count},
```

## Source

How you got these numbers (oscilloscope capture of a running engine, service
manual, another tool...). Attach a capture if you have one.
