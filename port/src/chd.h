/* .chd images */
#ifndef CHD_H
#define CHD_H

const char *chd_open(const char *path);         /* NULL, or what is wrong, with %s for the path */
void chd_close(void);
int chd_read(u32 sector, int from, int size, void *to);         /* of its 2352 bytes */

#endif
