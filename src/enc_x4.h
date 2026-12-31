#ifndef ENC_X4_H
#define ENC_X4_H

/*
 * Fine encoder steps, on top of the SDK's enc.h (src/enc_x4.c).
 *
 * enc_read() counts 36 steps a turn, as on the stock firmware.
 * enc_read_fine() counts every contact edge, 72 a turn. Both take from the
 * same count, so use one or the other for an encoder; an odd fine step
 * enc_read() leaves behind isn't lost.
 */

/* Fine steps turned since the last call for this encoder; positive is clockwise. */
int enc_read_fine(int index);

#endif
