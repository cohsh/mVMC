/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MVMC_WORK_LOOP_H
#define MVMC_WORK_LOOP_H

/* A serialized OpenMP region still dispatches work. Share each term
 * definition between a plain loop and a loop within an existing team. */
#define MVMC_WORK_LOOP(threaded, idx, count, directive, ...) do { \
    if (threaded) {                                                  \
      _Pragma(directive)                                             \
      for (int idx = 0; idx < (count); ++idx) { __VA_ARGS__ }        \
    } else {                                                         \
      for (int idx = 0; idx < (count); ++idx) { __VA_ARGS__ }        \
    }                                                                \
  } while (0)

#endif
