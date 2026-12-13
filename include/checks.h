#ifndef CHECKS_H
#define CHECKS_H

#include <stdint.h>

enum verdict {
    VERDICT_ERROR     = -1,
    VERDICT_REAL      = 0,
    VERDICT_EMULATOR  = 1,
};

/* Runs all environment checks, prints the raw register values and
 * returns a combined verdict. */
int run_environment_checks(void);

#endif /* CHECKS_H */
