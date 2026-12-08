#ifndef FXLS8964_H
#define FXLS8964_H

#include <stdint.h>
#include <stdbool.h>

bool Fxls8964_Init(void);
bool Fxls8964_IsPresent(void);
bool Fxls8964_ReadAccelMg(int16_t *axMg, int16_t *ayMg, int16_t *azMg);

#endif /* FXLS8964_H */
