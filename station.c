// File Name: station.c
//
// Authors: Muhammad Hammad Mobin (har98@txstate.edu)
//          Safat Nayeem (uzd14@txstate.edu)
// Date : 05/04/2025
// Programming Project
// CS 5310.001 Spring 2025
// Computer Networks and Communications
//
// Simulation of a network station connecting to a CBP, reading frame data from
// a file, and sending frame parts with Binary Exponential Backoff (BEBO) on collision.

#include <stdio.h>     
#include <stdlib.h>    
#include <string.h>    
#include <unistd.h>    // Required for sleep and usleep (POSIX operating system API)
#include <netinet/in.h>// Internet address family (for sockaddr_in)
#include <sys/socket.h>// Socket functions (for socket, connect, send, recv)
#include <arpa/inet.h> // Functions for manipulating IP addresses (for inet_pton)
#include "common.h"    // Include common definitions and structures (like FramePart, CBP_PORT, CBP_IP)


// Prototype of the send_frame_part function
void send_frame_part(int sock, int src_id, int dest_id, int frame_no, char part, const char* data);

int main(int argc, char* argv[]) {
   // Check if the correct number of command-line arguments is provided
   if (argc != 3) {
       fprintf(stderr, "Usage: %s <station_id> <input_file>\n", argv[0]);
       return 1; 
   }

   int station_id = atoi(argv[1]);
   if (station_id <= 0) {
        fprintf(stderr, "Error: Invalid station ID '%s'. Must be a positive integer.\n", argv[1]);
        return 1; 
   }

   char* input_file = argv[2];
   FILE* file = fopen(input_file, "r");
   if (!file) {
       perror("Failed to open input file"); // Print error message
       return 1; 
   }

   // Socket descriptor for the connection to CBP
   int sock;                     
   struct sockaddr_in cbp_addr;  

   // Create a TCP socket (AF_INET for IPv4, SOCK_STREAM for TCP)
   sock = socket(AF_INET, SOCK_STREAM, 0);
   if (sock < 0) {
       perror("Socket creation failed");
       fclose(file); 
       return 1; 
   }

   // Configure the CBP server address structure
   cbp_addr.sin_family = AF_INET;          // Address family is IPv4
   cbp_addr.sin_port = htons(CBP_PORT);    // Port number (converted to network byte order)
   // Convert the CBP IP address string (from common.h) to a network address structure
   if (inet_pton(AF_INET, CBP_IP, &cbp_addr.sin_addr) <= 0) {
        fprintf(stderr, "Error: Invalid CBP IP address '%s'.\n", CBP_IP);
        close(sock);  
        fclose(file); 
        return 1;     
   }

   // Connect the socket to the CBP server
   if (connect(sock, (struct sockaddr*)&cbp_addr, sizeof(cbp_addr)) < 0) {
       perror("Connection to CBP failed");
       close(sock);  
       fclose(file); 
       return 1;     
   }

   printf("Station %d connected to CBP at %s:%d\n", station_id, CBP_IP, CBP_PORT);

   int frame_no_from_file; // Store frame number from file
   int dest_id;            // Store destination station ID 
   char line_buffer[MAX_FRAME_LENGTH + 100]; // Buffer to read the whole line from the file
   char frame_data[MAX_FRAME_LENGTH]; // To store the data part (the full line)

   // Read the input file line by line until the end of the file is reached
   while (fgets(line_buffer, sizeof(line_buffer), file) != NULL) {
       // Remove trailing newline character if present in the line buffer
       line_buffer[strcspn(line_buffer, "\n")] = 0;

       // Parse the line according to the expected format: "Frame <frame_no>, To Station <dest_id>"
       if (sscanf(line_buffer, "Frame %d, To Station %d", &frame_no_from_file, &dest_id) == 2) {
           strncpy(frame_data, line_buffer, MAX_FRAME_LENGTH - 1);
           frame_data[MAX_FRAME_LENGTH - 1] = '\0'; // Ensure null termination

           int retries = 0;     // Counter for transmission retries
           int status;          // Variable to store the status received from CBP
           int frame_sent = 0;  // Flag to indicate if the entire frame was sent successfully

           // Loop to attempt sending the frame parts with retries in case of collision
           while (!frame_sent && retries < MAX_RETRIES) { // Continue as long as the frame is not sent and retries are within limit
               // Send Part A of the frame to the CBP
               send_frame_part(sock, station_id, dest_id, frame_no_from_file, 'A', frame_data);

               // Wait for CBP response (status indicating success or collision)
               // recv returns 0 if the peer has performed an orderly shutdown, <0 on error
               if (recv(sock, &status, sizeof(int), 0) <= 0) {
                   perror("Failed to receive CBP response or CBP disconnected");
                   goto cleanup; // Exit the loop and cleanup if recv fails
               }

               // Check the status received from CBP
               if (status == SUCCESS) {
                   // Part A was accepted, now send Part B
                   printf("Station %d: Part A for Frame %d accepted by CBP.\n", station_id, frame_no_from_file);
                   // Send Part B of the frame
                   // Pass the same parameters but with part 'B'
                   send_frame_part(sock, station_id, dest_id, frame_no_from_file, 'B', frame_data);
                   frame_sent = 1; // Set flag to indicate successful
                    printf("Station %d: Part B for Frame %d sent.\n", station_id, frame_no_from_file);
               } else {
                   // Collision occurred - Apply Binary Exponential Backoff (BEBO)
                   retries++; // Increment retry counter
                   // Calculate backoff time based on the number of retries (exponential increase)
                   // The maximum delay slots is 2^retries (capped at 2^10).
                   int max_delay = (1 << (retries < 10 ? retries : 10));
                   int backoff_slots = rand() % max_delay;

                   // --- Start Replacement Block ---
                   // Wait for the calculated number of slots using sleep (in seconds)
                   printf("A collision informed, wait for %d time slot(s)\n", backoff_slots);
                   // sleep expects seconds. If backoff_slots is 0, sleep for 1 second.
                   sleep(backoff_slots == 0 ? 1 : backoff_slots);
                   // --- End Replacement Block ---
               }
           } 
           // Check if the frame was successfully sent after exhausting retries
           if (!frame_sent) {
               fprintf(stderr, "Station %d: Failed to send Frame %d to Station %d after %d retries. Aborting transmission for this frame.\n",
                      station_id, frame_no_from_file, dest_id, MAX_RETRIES);
               // Decide if you want to continue processing the next line or stop entirely
               // break; // Uncomment to stop processing further frames on failure
           }

       } else {
           // Handle lines in the input file that do not match the expected format
           fprintf(stderr, "Station %d: Warning - Skipping invalid line in input file: %s\n", station_id, line_buffer);
       }
   } 

cleanup: // Label to jump to for cleanup operations
   printf("Station %d finished processing input file. Closing connection.\n", station_id);
   fclose(file); 
   close(sock);  
   return 0;    
}

//****************************************************************************************************************************
// send_frame_part: Packages frame part details into a structure and sends it over a socket.
// sock: The socket file descriptor connected to the CBP.
// src_id: The ID of the source station.
// dest_id: The ID of the destination station.
// frame_no: The number of the frame being sent.
// part: The part of the frame being sent ('A' or 'B').
// data: The actual payload data of the frame part.
// Returns: None. Exits the program on send failure.
//****************************************************************************************************************************
void send_frame_part(int sock, int src_id, int dest_id, int frame_no, char part, const char* data) {
   FramePart fp;           
   fp.src_id = src_id;     
   fp.dest_id = dest_id;   
   fp.frame_no = frame_no; 
   fp.part = part;         
   // Copy the frame data into the structure's data buffer
   strncpy(fp.data, data, MAX_FRAME_LENGTH - 1);
   fp.data[MAX_FRAME_LENGTH - 1] = '\0'; // Explicitly ensure null termination of the data buffer

   printf("Send part %c of frame %d to Station %d\n", fp.part, fp.frame_no, fp.dest_id);

   // Send the FramePart structure over the socket
   if (send(sock, &fp, sizeof(FramePart), 0) < 0) {
        perror("Send failed"); 
        close(sock); 
        exit(EXIT_FAILURE); 
   }
}