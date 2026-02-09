//Name: Dhanasekar Ravi Jayanthi
//SCU ID: 07700005982



#include "network_frame.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// Function to generate a 32-bit checksum from a given string
uint32_t computeChecksum32(const char* input) {
    uint32_t checksum = 0;
    while (*input) {
        checksum += *input++;
        checksum += (checksum << 10);
        checksum ^= (checksum >> 6);
    }
    checksum += (checksum << 3);
    checksum ^= (checksum >> 11);
    checksum += (checksum << 15);
    return checksum;
}

// Function to calculate the checksum of a data block, skipping specific bytes at the start and end
uint32_t calculateBlockChecksum(const void *data, size_t size, ssize_t skipStart, size_t skipEnd) {
    const unsigned char *bytePtr = (const unsigned char *)data;
    char bitChunk[9];
    bitChunk[8] = '\0'; 
    char *bitBuffer = malloc(1);
    bitBuffer[0] = '\0';

    for (size_t i = 1; i <= size; i++) {
        for (int bitPos = 7; bitPos >= 0; bitPos--) {
            int bitVal = (bytePtr[i - 1] >> bitPos) & 1;
            bitChunk[7 - bitPos] = bitVal + '0';
        }
        bitBuffer = realloc(bitBuffer, strlen(bitBuffer) + strlen(bitChunk) + 1);
        strcat(bitBuffer, bitChunk);
    }

    // Remove bits corresponding to the skipped bytes
    bitBuffer[strlen(bitBuffer) - (skipEnd * 8)] = '\0';
    memmove(bitBuffer, bitBuffer + (skipStart * 8), strlen(bitBuffer) - (skipStart * 8) + 1);

    uint32_t finalChecksum = computeChecksum32(bitBuffer);
    free(bitBuffer);
    return finalChecksum;
}