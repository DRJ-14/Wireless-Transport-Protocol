// Name: Dhanasekar Ravi Jayanthi
// SCU ID: 07700005982

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "network_frame.h"
#include <time.h>

#define SERVER_PORT 9090

// Global statistics counters
int totalFramesReceived = 0;  // Tracks the total number of frames received by the server
int totalFramesSent = 0;      // Tracks the total number of frames sent by the server
int totalErrors = 0;          // Tracks the total number of errors detected (e.g., checksum mismatches)

// Function to log events to a file
void logEvent(const char *logFileName, const char *event) {
    FILE *logFile = fopen(logFileName, "a");  // Open the log file in append mode
    if (logFile == NULL) {
        perror("Failed to open log file");
        return;
    }

    // Get current time
    time_t now = time(NULL);
    char timestamp[20];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", localtime(&now));

    // Log entry with timestamp and event description
    fprintf(logFile, "[%s] %s\n", timestamp, event);

    fclose(logFile);  // Close the log file
}

// Function to display statistics
void displayStatistics() {
    printf("\n--- Statistics ---\n");
    printf("Total Frames Received: %d\n", totalFramesReceived);
    printf("Total Frames Sent: %d\n", totalFramesSent);
    printf("Total Errors Detected: %d\n", totalErrors);
}

// Function prototypes
void showFrameDetails(const NetworkFrame *frame, const char *frameType);
void handleError(const char *errorMsg);
void prepareResponseFrame(NetworkFrame *frame, int type, int subtype, const char *receiverAddress, const char *senderAddress, int duration);
void processRTSRequest(int socket, struct sockaddr_in *sourceAddress, socklen_t *addressLength);
void sendCTSResponse(int socket, struct sockaddr_in *destinationAddress, NetworkFrame *ctsFrame);
void receiveDataFrameAndSendACK(int socket, struct sockaddr_in *sourceAddress, socklen_t *addressLength, int frameIndex);
void processIncorrectFrames(int socket, struct sockaddr_in *sourceAddress, socklen_t *addressLength, int totalFrames);
void processCorrectFrames(int socket, struct sockaddr_in *sourceAddress, socklen_t *addressLength, int totalFrames);
void sendResponseFrame(int socket, struct sockaddr_in *destinationAddress, NetworkFrame *responseFrame);

// MAC addresses for the devices
char device1Mac[] = "\x00\x11\x22\x33\x44\x55";  // MAC address for Device 1 (e.g., client)
char device2Mac[] = "\x66\x77\x88\x99\xAA\xBB";  // MAC address for Device 2 (e.g., AP)

// Function to display frame details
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
    printf("Checksum: 0x%X\n\n", frame->checksum);
}

// Function to handle errors and exit the program
void handleError(const char *errorMsg) {
    perror(errorMsg);
    exit(1);
}

// Function to prepare a response frame
void prepareResponseFrame(NetworkFrame *frame, int type, int subtype, const char *receiverAddress, const char *senderAddress, int duration) {
    frame->frameType = type;
    frame->frameSubtype = subtype;
    frame->duration = duration;
    memcpy(frame->destAddress, receiverAddress, 6);  // Set destination address
    memcpy(frame->srcAddress, senderAddress, 6);    // Set source address
    memcpy(frame->bssid, senderAddress, 6);         // Set BSSID (same as source address)
}

// Function to process RTS (Request to Send) requests
void processRTSRequest(int socket, struct sockaddr_in *sourceAddress, socklen_t *addressLength) {
    NetworkFrame rtsFrame;
    if (recvfrom(socket, (char *)&rtsFrame, sizeof(rtsFrame), 0, (struct sockaddr *)sourceAddress, addressLength) < 0) {
        handleError("recvfrom() failed");
    }
    totalFramesReceived++;
    logEvent("server_log.txt", "RTS Request received.");
    printf("---------- RTS Request Received ----------\n");
    showFrameDetails(&rtsFrame, "RTS Request");
}

// Function to send CTS (Clear to Send) response
void sendCTSResponse(int socket, struct sockaddr_in *destinationAddress, NetworkFrame *ctsFrame) {
    ctsFrame->duration = 11;  // Set duration for CTS
    showFrameDetails(ctsFrame, "CTS Frame");
    if (sendto(socket, (char *)ctsFrame, sizeof(NetworkFrame), 0, (struct sockaddr *)destinationAddress, sizeof(*destinationAddress)) < 0) {
        handleError("sendto() failed");
    }
    totalFramesSent++;
    logEvent("server_log.txt", "CTS Response sent.");
}

// Function to receive a data frame and send an ACK
void receiveDataFrameAndSendACK(int socket, struct sockaddr_in *sourceAddress, socklen_t *addressLength, int frameIndex) {
    NetworkFrame dataFrame;

    printf("Waiting for frame, index: %d\n\n", frameIndex);
    if (recvfrom(socket, (char *)&dataFrame, sizeof(dataFrame), 0, (struct sockaddr *)sourceAddress, addressLength) < 0) {
        handleError("recvfrom() failed");
    }
    totalFramesReceived++;
    logEvent("server_log.txt", "Data Frame received.");

    printf("Received Data frame, index: %d\n\n", frameIndex);
    showFrameDetails(&dataFrame, "Data Frame");

    if (dataFrame.frameSubtype != 0) {
        return;
    }

    NetworkFrame ackFrame;
    ackFrame.duration = dataFrame.duration - 1;
    ackFrame.frameSubtype = 13;  // ACK subtype
    if (sendto(socket, (char *)&ackFrame, sizeof(ackFrame), 0, (struct sockaddr *)sourceAddress, sizeof(*sourceAddress)) < 0) {
        handleError("sendto() failed");
    }
    totalFramesSent++;
    logEvent("server_log.txt", "ACK sent.");
}

// Function to process incorrect frames (e.g., frames with errors)
void processIncorrectFrames(int socket, struct sockaddr_in *sourceAddress, socklen_t *addressLength, int totalFrames) {
    int lastFrameReceived = 0;

    while (lastFrameReceived < totalFrames) {
        NetworkFrame dataFrame;

        if (recvfrom(socket, (char *)&dataFrame, sizeof(dataFrame), 0, (struct sockaddr *)sourceAddress, addressLength) < 0) {
            handleError("recvfrom() failed");
        }
        totalFramesReceived++;
        logEvent("server_log.txt", "Data Frame received.");

        printf("DATA FRAME NUMBER: %d\n", dataFrame.frameID);

        showFrameDetails(&dataFrame, "Data Frame");

        if (dataFrame.frameID <= lastFrameReceived) {
            printf("Received retransmitted or out-of-order frame: %d\n", dataFrame.frameID);
        } else {
            printf("Received new frame: %d\n", dataFrame.frameID);
            if (dataFrame.frameID == 5) {
                lastFrameReceived = dataFrame.frameID;
                printf("Sent ACK for frame: %d\n", dataFrame.frameID);
            } else {
                printf("No ACK for frame: %d\n", dataFrame.frameID);
            }

            NetworkFrame ackFrame;
            ackFrame.duration = dataFrame.duration - 1;
            ackFrame.frameSubtype = 13;
            if (dataFrame.frameID != 5) {
                ackFrame.frameID = dataFrame.frameID - 1;
            } else {
                ackFrame.frameID = dataFrame.frameID;
            }

            if (sendto(socket, (char *)&ackFrame, sizeof(ackFrame), 0, (struct sockaddr *)sourceAddress, sizeof(*sourceAddress)) < 0) {
                handleError("sendto() failed");
            }
            totalFramesSent++;
            logEvent("server_log.txt", "ACK sent.");
        }
    }
}

// Function to process correct frames (e.g., frames without errors)
void processCorrectFrames(int socket, struct sockaddr_in *sourceAddress, socklen_t *addressLength, int totalFrames) {
    int lastFrameReceived = 0;

    while (lastFrameReceived < totalFrames) {
        NetworkFrame dataFrame;

        if (recvfrom(socket, (char *)&dataFrame, sizeof(dataFrame), 0, (struct sockaddr *)sourceAddress, addressLength) < 0) {
            handleError("recvfrom() failed");
        }
        totalFramesReceived++;
        logEvent("server_log.txt", "Data Frame received.");

        printf("DATA FRAME NUMBER: %d\n", dataFrame.frameID);

        showFrameDetails(&dataFrame, "Data Frame");

        if (dataFrame.frameID <= lastFrameReceived) {
            printf("Received retransmitted or out-of-order frame: %d\n", dataFrame.frameID);
        } else {
            printf("Received new frame: %d\n", dataFrame.frameID);
            lastFrameReceived = dataFrame.frameID;

            NetworkFrame ackFrame;
            ackFrame.duration = dataFrame.duration - 1;
            ackFrame.frameSubtype = 13;
            ackFrame.frameID = dataFrame.frameID;

            if (sendto(socket, (char *)&ackFrame, sizeof(ackFrame), 0, (struct sockaddr *)sourceAddress, sizeof(*sourceAddress)) < 0) {
                handleError("sendto() failed");
            }
            totalFramesSent++;
            logEvent("server_log.txt", "ACK sent.");
            printf("Sent ACK for frame: %d\n", dataFrame.frameID);
        }
    }
}

// Function to send a response frame (e.g., Association Response, Probe Response, etc.)
void sendResponseFrame(int socket, struct sockaddr_in *destinationAddress, NetworkFrame *responseFrame) {
    //checksum
    responseFrame->checksum = calculateBlockChecksum(responseFrame, sizeof(NetworkFrame), 2, 6);

    if (sendto(socket, (char *)responseFrame, sizeof(NetworkFrame), 0, (struct sockaddr *)destinationAddress, sizeof(*destinationAddress)) == -1) {
        handleError("sendto() failed");
    }
    totalFramesSent++;
    logEvent("server_log.txt", "Response Frame sent.");
    printf("Response sent.\n");
    showFrameDetails(responseFrame, "Response Frame");
}

// Main function
int main(void) {
    int socketDesc;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t addressLength = sizeof(clientAddr);
    NetworkFrame receivedFrame;

    // Create a UDP socket
    if ((socketDesc = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        handleError("socket creation failed");
    }

    // Configure server address
    memset((char *)&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(SERVER_PORT);

    // Bind the socket to the server address
    if (bind(socketDesc, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0) {
        handleError("bind failed");
    }

    // Log the start of the server
    logEvent("server_log.txt", "Server started.");

    while (1) {
        printf("Waiting for incoming data...\n");
        fflush(stdout);

        // Receive a frame from the client
        if (recvfrom(socketDesc, (char *)&receivedFrame, sizeof(receivedFrame), 0, (struct sockaddr *)&clientAddr, &addressLength) < 0) {
            handleError("recvfrom() failed");
        }
        totalFramesReceived++;
        logEvent("server_log.txt", "Frame received.");

        printf("---------- Association Request Received ----------\n");
        showFrameDetails(&receivedFrame, "Association Request");
        printf("\n");

        // Send Association Response
        prepareResponseFrame(&receivedFrame, 0, 1, device2Mac, device1Mac, 12);
        printf("---------- Association Response Sent ----------\n");
        sendResponseFrame(socketDesc, &clientAddr, &receivedFrame);
        printf("\n");

        // Receive Probe Request
        if (recvfrom(socketDesc, (char *)&receivedFrame, sizeof(receivedFrame), 0, (struct sockaddr *)&clientAddr, &addressLength) == -1) {
            handleError("recvfrom() failed");
        }
        totalFramesReceived++;
        logEvent("server_log.txt", "Probe Request received.");

        printf("---------- Probe Request Received ----------\n");
        showFrameDetails(&receivedFrame, "Probe Request");
        printf("\n");

        // Send Probe Response
        prepareResponseFrame(&receivedFrame, 0, 5, device2Mac, device1Mac, 13);
        printf("---------- Probe Response Sent ----------\n");
        sendResponseFrame(socketDesc, &clientAddr, &receivedFrame);
        printf("\n");

        // Receive RTS Request
        if (recvfrom(socketDesc, (char *)&receivedFrame, sizeof(receivedFrame), 0, (struct sockaddr *)&clientAddr, &addressLength) == -1) {
            handleError("recvfrom() failed");
        }
        totalFramesReceived++;
        logEvent("server_log.txt", "RTS  received.");

        printf("---------- RTS  Received ----------\n");
        showFrameDetails(&receivedFrame, "RTS Request");
        printf("\n");

        // Send CTS Response
        prepareResponseFrame(&receivedFrame, 1, 12, device2Mac, device1Mac, 3);
        printf("---------- CTS Response Sent ----------\n");
        sendResponseFrame(socketDesc, &clientAddr, &receivedFrame);
        printf("\n");

        // Receive Data Frame
        if (recvfrom(socketDesc, (char *)&receivedFrame, sizeof(receivedFrame), 0, (struct sockaddr *)&clientAddr, &addressLength) == -1) {
            handleError("recvfrom() failed");
        }
        totalFramesReceived++;
        logEvent("server_log.txt", "Data Frame received.");

        printf("---------- Data Frame Received ----------\n");
        showFrameDetails(&receivedFrame, "Data Frame");
        printf("\n");

        // Send ACK
        prepareResponseFrame(&receivedFrame, 1, 13, device2Mac, device1Mac, 1);
        printf("---------- ACK Sent ----------\n");
        sendResponseFrame(socketDesc, &clientAddr, &receivedFrame);
        printf("\n");

        // Receive Data Frame with FCS check
        if (recvfrom(socketDesc, (char *)&receivedFrame, sizeof(receivedFrame), 0, (struct sockaddr *)&clientAddr, &addressLength) == -1) {
            handleError("recvfrom() failed");
        }
        totalFramesReceived++;
        logEvent("server_log.txt", "Data Frame received.");

        printf("---------- Data Frame Received ----------\n");
        uint32_t calculatedFCS = calculateBlockChecksum(&receivedFrame, sizeof(receivedFrame), 2, 6);
        printf("Received FCS: 0x%X\n", receivedFrame.checksum);
        printf("Calculated FCS: 0x%X\n", calculatedFCS);

        if (receivedFrame.checksum != calculatedFCS) {
            totalErrors++;
            logEvent("server_log.txt", "Error detected: Checksum mismatch.");
            printf("FCS (Frame Check Sequence) Error\n");
            printf("\n");
        }

        printf("");
        processRTSRequest(socketDesc, &clientAddr, &addressLength);
        printf("\n");

        printf("---------- CTS Sent ----------\n");
        sendCTSResponse(socketDesc, &clientAddr, &receivedFrame);
        printf("\n");

        int totalFramesToReceive = 5;
        printf("---------- Bulk Data Frames Received ----------\n");
        processCorrectFrames(socketDesc, &clientAddr, &addressLength, totalFramesToReceive);
        printf("\n");

        printf("---------- Bulk Data Frames Received ----------\n");
        processIncorrectFrames(socketDesc, &clientAddr, &addressLength, totalFramesToReceive);
        printf("\n");

        // Display statistics
        if (totalFramesReceived % 10 == 0) {
            displayStatistics();
        }
    }

    close(socketDesc);  // Close the socket
    return 0;
}