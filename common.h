// common.h
#ifndef COMMON_H
#define COMMON_H

#define MAX_STATIONS 10
#define MAX_FRAME_LENGTH 1024
#define MAX_RETRIES 16
#define SLOT_TIME 1 // in seconds or milliseconds

typedef struct {
    int src_id;
    int dest_id;
    int frame_no;
    char part; // 'A' or 'B'
    char data[MAX_FRAME_LENGTH];
} FramePart;

#define COLLISION 1
#define SUCCESS 0
#define CBP_IP "192.168.81.17" // IP Address for the CBP Server // <--- ADD THIS LINE
#define CBP_PORT 8080 // port for CBP socket server


#endif
