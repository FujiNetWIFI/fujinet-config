/**
 * @file con.h
 * @brief Starting the ROM again - Challenger 1P.
 */

#ifndef OSIC1P_CON_H
#define OSIC1P_CON_H

/** Boot from drive A, slot 1: the ROM's disk boot, with the screen back to
    24x24 and color off */
void con_boot(void);

/** Start the ROM over, at its boot prompt */
void con_restart(void);

#endif /* OSIC1P_CON_H */
