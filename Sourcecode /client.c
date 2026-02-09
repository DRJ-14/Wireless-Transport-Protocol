//Name: Dhanasekar Ravi Jayanthi
//SCU ID: 07700005982



#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "network_frame.h"
#include <time.h>

#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 9090

#define ACK_TIMEOUT 3
#define MAX_RETRIES 3

// Global statistics counters
int totalFramesSent = 0;
int totalFramesReceived = 0;
int totalRetransmissions = 0;
int totalErrors = 0;
int totalACKsReceived = 0;

// Utility functions
void handleError(char *errorMsg);

// Frame transmission functions
void sendNetworkFrame(int socket, struct sockaddr_in *dest, NetworkFrame *frame, const char *frameType);
int waitForACK(int socket, struct sockaddr_in *sender, socklen_t *senderLen, int fragNum);
void waitForCTS(int socket, struct sockaddr_in *sender, socklen_t *senderLen);

// Specific frame transmission functions
void sendAssocRequest(int socket, struct sockaddr_in *dest);
void sendProbeRequest(int socket, struct sockaddr_in *dest);
void sendRTSRequest(int socket, struct sockaddr_in *dest);
void sendRTSFrame(int socket, struct sockaddr_in *dest);

void sendDataFrame(int socket, struct sockaddr_in *dest);
void sendInvalidFCSFrame(int socket, struct sockaddr_in *dest);
void sendFragmentedFrame(int socket, struct sockaddr_in *dest, int fragNum);

// MAC addresses for the two devices
char device1Mac[] = "\x00\x11\x22\x33\x44\x55";
char device2Mac[] = "\x66\x77\x88\x99\xAA\xBB";

// Function to log events to a file
void logEvent(const char *logFileName, const char *event) {
    FILE *logFile = fopen(logFileName, "a"); 
    if (logFile == NULL) {
        perror("Failed to open log file");
        return;
    }

    // Get current time
    time_t now = time(NULL);
    char timestamp[20];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", localtime(&now));

    // Write log entry
    fprintf(logFile, "[%s] %s\n", timestamp, event);

    fclose(logFile);
}

// Function to display statistics
void displayStatistics() {
    printf("\n--- Statistics ---\n");
    printf("Total Frames Sent: %d\n", totalFramesSent);
    printf("Total Frames Received: %d\n", totalFramesReceived);
    printf("Total Retransmissions: %d\n", totalRetransmissions);
    printf("Total Errors Detected: %d\n", totalErrors);
    printf("Total ACKs Received: %d\n", totalACKsReceived);
}

void handleError(char *errorMsg) {
    perror(errorMsg);
    exit(1);
}

void showFrameDetails(const NetworkFrame *frame, const char *frameType) {
    printf("\n%s Frame Details:\n", frameType);
    printf("Frame Start: 0x%X\n", frame->frameStart);
    printf("Protocol Version: %d\n", frame->version);
    printf("Type: %d\n", frame->frameType);
    printf("Subtype: %d\n", frame->frameSubtype);
    printf("Flags: 0x%X\n", frame->controlFlags);
    printf("Duration ID: 0x%X\n", frame->duration);
    printf("Destination Address: ");
    for (int i = 0; i < 6; i++) printf("%02X ", frame->destAddress[i]);
    printf("\nSource Address: ");
    for (int i = 0; i < 6; i++) printf("%02X ", frame->srcAddress[i]);
    printf("\nBSSID: ");
    for (int i = 0; i < 6; i++) printf("%02X ", frame->bssid[i]);
    printf("\nToDS: %d, FromDS: %d\n", frame->toDS, frame->fromDS);
    printf("Sequence Control: 0x%X\n", frame->seqControl);
    printf("Frame End: 0x%X\n", frame->frameEnd);
    printf("Checksum: 0x%X\n", frame->checksum);
    printf("FRAME NUMBER:%d\n\n", frame->frameID);
}
//checksum
void sendNetworkFrame(int socket, struct sockaddr_in *dest, NetworkFrame *frame, const char *frameType) {
    frame->checksum = calculateBlockChecksum(frame, sizeof(NetworkFrame), 2, 6);

    if (sendto(socket, (char *)frame, sizeof(NetworkFrame), 0, (struct sockaddr *)dest, sizeof(*dest)) == -1) {
        handleError("sendto()");
    }

    totalFramesSent++;
    printf("%s sent.\n", frameType);
    logEvent("client_log.txt", "Frame sent.");
    showFrameDetails(frame, frameType);
}

void sendAssocRequest(int socket, struct sockaddr_in *dest) {
    NetworkFrame frame;
    memset(&frame, 0, sizeof(NetworkFrame));
    frame.frameStart = 0xFFFF;
    frame.version = 0;
    frame.frameType = 0;
    frame.frameSubtype = 0;
    frame.duration = 0;
    memcpy(frame.destAddress, device1Mac, 6);
    memcpy(frame.srcAddress, device2Mac, 6);
    memcpy(frame.bssid, device1Mac, 6); 
    frame.toDS = 1;
    frame.fromDS = 0;
    memset(frame.address4, 0, 6);
    frame.seqControl = 0;
    frame.frameEnd = 0xFFFF;
    
    sendNetworkFrame(socket, dest, &frame, "Association Request");
}

void sendProbeRequest(int socket, struct sockaddr_in *dest) {
    NetworkFrame frame;
    memset(&frame, 0, sizeof(NetworkFrame));
    frame.frameStart = 0xFFFF;
    frame.version = 0;
    frame.frameType = 0;
    frame.frameSubtype = 4;
    frame.duration = 0;
    memcpy(frame.destAddress, device1Mac, 6);
    memcpy(frame.srcAddress, device2Mac, 6);
    memcpy(frame.bssid, device1Mac, 6); 
    frame.toDS = 0;
    frame.fromDS = 0;
    memset(frame.address4, 0, 6);
    frame.seqControl = 0;
    frame.frameEnd = 0xFFFF;
    
    sendNetworkFrame(socket, dest, &frame, "Probe Request");
}

void sendRTSRequest(int socket, struct sockaddr_in *dest) {
    NetworkFrame frame;
    memset(&frame, 0, sizeof(NetworkFrame));
    frame.frameStart = 0xFFFF;
    frame.version = 0;
    frame.frameType = 1;
    frame.frameSubtype = 11;
    frame.duration = 4;
    memcpy(frame.destAddress, device1Mac, 6);
    memcpy(frame.srcAddress, device2Mac, 6);
    memcpy(frame.bssid, device1Mac, 6); 
    frame.toDS = 0;
    frame.fromDS = 0;
    memset(frame.address4, 0, 6);
    frame.seqControl = 0;
    frame.frameEnd = 0xFFFF;
    
    sendNetworkFrame(socket, dest, &frame, "RTS Request");
}
//Frame ID
void sendDataFrame(int socket, struct sockaddr_in *dest) {
    NetworkFrame frame;
    memset(&frame, 0, sizeof(NetworkFrame));
    memcpy(frame.destAddress, device1Mac, 6);
    memcpy(frame.srcAddress, device2Mac, 6);
    memcpy(frame.bssid, device1Mac, 6); 
    frame.frameType = 2;
    frame.frameSubtype = 0;
    frame.duration = 2;
    frame.checksum = calculateBlockChecksum(&frame, sizeof(NetworkFrame), 2, 6);

    sendNetworkFrame(socket, dest, &frame, "Data Frame");
}

void sendInvalidFCSFrame(int socket, struct sockaddr_in *dest) {
    NetworkFrame frame;
    memset(&frame, 0, sizeof(NetworkFrame)); 
    frame.frameStart = 0xFFFF;
    frame.version = 0;
    frame.frameType = 2;
    frame.frameSubtype = 0;
    frame.frameEnd = 0xFFFF;
    frame.checksum = 0xDEADBEEF;

    if (sendto(socket, (char *)&frame, sizeof(NetworkFrame), 0, (struct sockaddr *)dest, sizeof(*dest)) == -1) {
        handleError("sendto()");
    }

    totalFramesSent++;
    printf("Data Frame with Incorrect FCS sent.\n");
    logEvent("client_log.txt", "Data Frame with Incorrect FCS sent.");
    showFrameDetails(&frame, "Data Frame with Incorrect FCS");
}

void sendRTSFrame(int socket, struct sockaddr_in *dest) {
    NetworkFrame rtsFrame;
    rtsFrame.duration = 12;
    sendNetworkFrame(socket, dest, &rtsFrame, "RTS Frame");
}

void waitForCTS(int socket, struct sockaddr_in *sender, socklen_t *senderLen) {
    NetworkFrame ctsFrame;
    if (recvfrom(socket, (char *)&ctsFrame, sizeof(ctsFrame), 0, (struct sockaddr *)sender, senderLen) < 0) {
        handleError("recvfrom() failed");
    }
    totalFramesReceived++;
    logEvent("client_log.txt", "CTS Frame received.");
    showFrameDetails(&ctsFrame, "CTS");
    if (ctsFrame.duration != 11) {
        printf("Invalid CTS frame received. Duration ID: %d\n", ctsFrame.duration);
        handleError("Invalid CTS frame received");
    }
}

int waitForACK(int socket, struct sockaddr_in *sender, socklen_t *senderLen, int fragNum) {
    NetworkFrame ackFrame;
    time_t startTime = time(NULL);
    time_t currentTime;
    
    while (1) {
        currentTime = time(NULL);

        if (currentTime - startTime >= 3) {
            return 0; 
        }

        if (recvfrom(socket, (char *)&ackFrame, sizeof(ackFrame), 0, (struct sockaddr *)sender, senderLen) > 0) {
            totalFramesReceived++;
            logEvent("client_log.txt", "ACK received.");
           
            if(ackFrame.frameID != fragNum){
                return 0;
            }
            if (ackFrame.frameSubtype == 13) {
                totalACKsReceived++;
                return 1;
            }
        }
    }
}

void sendFragmentedFrame(int socket, struct sockaddr_in *dest, int fragNum) {
    NetworkFrame dataFrame;
    dataFrame.frameID = fragNum;
    dataFrame.duration = 12 - fragNum;
    dataFrame.frameSubtype = 0;
    dataFrame.moreFrags = (fragNum < 5);
    sendNetworkFrame(socket, dest, &dataFrame, "Fragmented Data Frame");
}

int main(void) {
    int socketDesc; 
    struct sockaddr_in serverAddr, senderAddr;
    socklen_t senderAddrLen = sizeof(senderAddr), receivedLen;
    NetworkFrame receivedFrame;

    if ((socketDesc = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        handleError("socket");
    }

    memset((char *)&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(SERVER_PORT);
    serverAddr.sin_addr.s_addr = inet_addr(SERVER_IP);

    // Log the start of the client
    logEvent("client_log.txt", "Client started.");

    // Sending Association Request
    printf("---------- Association Request Sent ----------\n");
    sendAssocRequest(socketDesc, &serverAddr);
    printf("\n");

    // Waiting for Association Response
    if ((receivedLen = recvfrom(socketDesc, (char *)&receivedFrame, sizeof(receivedFrame), 0, (struct sockaddr *)&senderAddr, &senderAddrLen)) < 0) {
        handleError("recvfrom()");
    }
    totalFramesReceived++;
    logEvent("client_log.txt", "Association Response received.");
    printf("---------- Association Response Received ----------\n");
    showFrameDetails(&receivedFrame, "Association Response");
    printf("\n");

    // Sending Probe Request
    printf("---------- Probe Request Sent ----------\n");
    sendProbeRequest(socketDesc, &serverAddr);
    printf("\n");

    // Waiting for Probe Response
    printf("---------- Probe Response Received ----------\n");
    if ((receivedLen = recvfrom(socketDesc, (char *)&receivedFrame, sizeof(receivedFrame), 0, (struct sockaddr *)&senderAddr, &senderAddrLen)) < 0) {
        handleError("recvfrom()");
    }
    totalFramesReceived++;
    logEvent("client_log.txt", "Probe Response received.");
    showFrameDetails(&receivedFrame, "Probe Response");
    printf("\n");

    // Sending RTS Request
    printf("---------- RTS Request Sent ----------\n");
    sendRTSRequest(socketDesc, &serverAddr);
    printf("\n");

    // Waiting for CTS Response
    if ((receivedLen = recvfrom(socketDesc, (char *)&receivedFrame, sizeof(receivedFrame), 0, (struct sockaddr *)&senderAddr, &senderAddrLen)) < 0) {
        handleError("recvfrom()");
    }
    totalFramesReceived++;
    logEvent("client_log.txt", "CTS Response received.");
    printf("---------- CTS Response Received ----------\n");
    showFrameDetails(&receivedFrame, "CTS Response");
    printf("\n");

    // Sending Data Frame
    printf("---------- Data Frame Sent ----------\n");
    sendDataFrame(socketDesc, &serverAddr);
    printf("\n");

    // Waiting for ACK
    if ((receivedLen = recvfrom(socketDesc, (char *)&receivedFrame, sizeof(receivedFrame), 0, (struct sockaddr *)&senderAddr, &senderAddrLen)) < 0) {
        handleError("recvfrom()");
    }
    totalFramesReceived++;
    logEvent("client_log.txt", "ACK received.");
    printf("---------- ACK Received ----------\n");
    showFrameDetails(&receivedFrame, "ACK");
    printf("\n");

    // Send incorrect frame on purpose
    printf("---------- Incorrect Data Frame Sent ----------\n");
    sendInvalidFCSFrame(socketDesc, &serverAddr);
    printf("\n");

    // Code for sending data in fragments
    printf("---------- RTS Sent ----------\n");
    sendRTSFrame(socketDesc, &serverAddr);
    printf("\n");
    printf("---------- Received CTS ----------\n");
    waitForCTS(socketDesc, &senderAddr, &senderAddrLen);
    printf("\n");

    printf("---------- Sending Bulk Frames ----------\n");
    for (int i = 1; i <= 5; ++i) {
        int retries = 1;
        int acknowledgmentReceived; 

        do {
            printf("Sending frame %d for %d time\n", i, retries);
            sendFragmentedFrame(socketDesc, &serverAddr, i);
            acknowledgmentReceived = waitForACK(socketDesc, &senderAddr, &senderAddrLen, i);
            if (!acknowledgmentReceived) {
                totalRetransmissions++;
                printf("No ACK received from AP for frame %d\n", i);
            }

        } while (!acknowledgmentReceived && ++retries <= MAX_RETRIES);
        if (retries >= MAX_RETRIES) {
            totalErrors++;
            printf("No ACK Received From AP\n");
        }
    }
    printf("\n");

    printf("---------- Sending Bulk Frames ----------\n");
    for (int i = 1; i <= 5; ++i) {
        int retries = 1;
        int acknowledgmentReceived; 

        do {
            if (retries == 1) {
                printf("Sending frame %d for %dst time\n", i, retries);
            } else if (retries == 2) {
                printf("Sending frame %d for %dnd time\n", i, retries);
            } else if (retries == 3) {
                printf("Sending frame %d for %drd time\n", i, retries);
            }
            sendFragmentedFrame(socketDesc, &serverAddr, i);
            acknowledgmentReceived = waitForACK(socketDesc, &senderAddr, &senderAddrLen, i);
            if (!acknowledgmentReceived) {
                totalRetransmissions++;
                printf("No ACK received from AP for frame %d\n", i);
            }

        } while (!acknowledgmentReceived && ++retries <= MAX_RETRIES);

        if (retries >= MAX_RETRIES) {
            totalErrors++;
            printf("No ACK Received From AP\n");
        }
    }
    printf("\n");

    // Display statistics
    displayStatistics();

    close(socketDesc);
    return 0;
}