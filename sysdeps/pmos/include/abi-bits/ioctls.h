#ifndef _ABIBITS_IOCTLS_H
#define _ABIBITS_IOCTLS_H

#include <bits/winsize.h>

#define IOCPARM_SHIFT 14
#define IOCPARM_MASK ((1 << IOCPARM_SHIFT) - 1)
#define IOC_OUT 0x40000000UL
#define IOC_IN 0x80000000UL

#define _IOC(inout, group, num, len)                                                               \
	((unsigned long)((inout) | (((len) & IOCPARM_MASK) << 16) | ((group) << 8) | (num)))
#define _IOR(g, n, t) _IOC(IOC_OUT, (g), (n), sizeof(t))
#define _IOW(g, n, t) _IOC(IOC_IN, (g), (n), sizeof(t))

#define TCGETS 0x5401
#define TCSETS 0x5402
#define TCSETSW 0x5403
#define TCSETSF 0x5404

#define TIOCSCTTY 0x540E
#define TIOCGPGRP 0x540F
#define TIOCSPGRP 0x5410
#define TIOCGWINSZ 0x5413
#define TIOCSWINSZ 0x5414
#define TIOCGSID 0x5429

#define TIOCGPTN _IOR('T', 0x30, int)
#define TIOCSPTLCK _IOW('T', 0x31, int)

#endif /* _ABIBITS_IOCTLS_H */
