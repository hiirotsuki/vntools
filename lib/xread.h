#ifndef XREAD_H
#define XREAD_H

#include <stdio.h>

#ifndef BUFFER_SIZE
#define BUFFER_SIZE 8192
#endif

static inline unsigned long xread(unsigned char *buf, unsigned long remaining, FILE *f)
{
    unsigned long to_read = remaining < BUFFER_SIZE ? remaining : BUFFER_SIZE;
    return (unsigned long)fread(buf, 1, to_read, f);
}

#endif /* XREAD_H */
