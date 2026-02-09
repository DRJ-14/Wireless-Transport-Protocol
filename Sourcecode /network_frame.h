//Name: Dhanasekar Ravi Jayanthi
//SCU ID: 07700005982



#ifndef NETWORK_FRAME_H
#define NETWORK_FRAME_H

#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>

#define MAX_BUFFER_SIZE 1024

//structure of a network frame
typedef struct {
    uint16_t frameStart;
    uint8_t version:2;
    uint8_t frameType:2;
    uint8_t frameSubtype:4;
    uint8_t controlFlags;
    uint16_t duration;
    uint8_t destAddress[6];
    uint8_t srcAddress[6];
    uint8_t bssid[6];
    uint8_t toDS;
    uint8_t fromDS;
    uint8_t address4[6];
    uint16_t seqControl;
    uint32_t frameID;
    char payload[MAX_BUFFER_SIZE - 46];
    uint32_t checksum;
    uint16_t frameEnd;
    int moreFrags;
} __attribute__((packed)) NetworkFrame;

// Function declarations
uint32_t calculateBlockChecksum(const void *ptr, size_t size, ssize_t bytesToSkipFromStart, size_t bytesToSkipFromEnd);
void showFrameDetails(const NetworkFrame *frame, const char *frameType);

#endif