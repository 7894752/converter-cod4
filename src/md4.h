#ifndef MD4_H
#define MD4_H

void Com_BlockChecksum128(const void *buffer, int length, int key, unsigned int *outChecksum);
unsigned int Com_BlockChecksum(const void *buffer, int length);
unsigned int Com_BlockChecksumKey32(const void *buffer, unsigned int length, unsigned int crc);

#endif
