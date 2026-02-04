// File Name: cbp.c
//
// Authors: Muhammad Hammad Mobin (har98@txstate.edu)
//          Safat Nayeem (uzd14@txstate.edu)
// Date : 05/04/2025
// Programming Project
// CS 5310.001 Spring 2025
// Computer Networks and Communications
//
// Communication Bus Process (CBP) simulation for handling station communications
// and simulating a shared medium with collisions.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>    // Required for sleep and usleep (POSIX operating system API)
#include <netinet/in.h>// Internet address family (for sockaddr_in)
#include <sys/socket.h>// Socket functions (for socket, connect, send, recv)
#include <sys/types.h> // For data types (like ssize_t)
#include <pthread.h> // For threading (pthread_create, pthread_mutex_lock, etc.)
#include "common.h"    // Include common definitions and structures (like FramePart, CBP_PORT, CBP_IP)

#define MAX_CLIENTS 10

// Global variables
int client_sockets[MAX_CLIENTS];
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

// Prototype of the handle_station function
void* handle_station(void* arg);

int main() {
   int server_sock, *new_sock;
   struct sockaddr_in server_addr, client_addr;
   socklen_t addr_len = sizeof(client_addr);
  
   // Initialize client_sockets array
   server_sock = socket(AF_INET, SOCK_STREAM, 0);
   if (server_sock < 0) {
       perror("Socket creation failed");
       exit(EXIT_FAILURE);
   }

   // Set up the server address structure
   server_addr.sin_family = AF_INET;
   server_addr.sin_port = htons(CBP_PORT);
   server_addr.sin_addr.s_addr = INADDR_ANY;

   // Bind the socket to the address and port
   if (bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
       perror("Bind failed");
       exit(EXIT_FAILURE);
   }

   // Listen for incoming connections
   listen(server_sock, MAX_CLIENTS);
   printf("CBP is running and listening on port %d...\n", CBP_PORT);

   // while loop to accept incoming connections
   while (1) {
       int client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &addr_len);
       if (client_sock < 0) {
           perror("Accept failed");
           continue;
       }
       
       pthread_mutex_lock(&lock);
       for (int i = 0; i < MAX_CLIENTS; i++) {
           if (client_sockets[i] == 0) {
               client_sockets[i] = client_sock;
               break;
           }
       }
       pthread_mutex_unlock(&lock);

       new_sock = malloc(sizeof(int));
       *new_sock = client_sock;
       pthread_t tid;
       pthread_create(&tid, NULL, handle_station, new_sock);
       pthread_detach(tid);
   }

   close(server_sock);
   return 0;
}

//*******************************************************************************************************
// handle_station: Thread function to handle communication with a single connected station client.
// It receives frame parts, simulates collision detection for part 'A',
// sends status back to the station, and broadcasts part 'B' to other stations.
// arg: A void pointer expected to point to the integer socket descriptor for the client connection.
// Returns: NULL (as required by pthread_create).
//********************************************************************************************************
void* handle_station(void* arg) {
   int client_sock = *(int*)arg;
   free(arg);
  
   FramePart frame;
   ssize_t bytes_read;

   // Initialize the frame structure
   while ((bytes_read = recv(client_sock, &frame, sizeof(FramePart), 0)) > 0) {
       printf("Receive part %c of frame %d from Station %d, to Station %d\n", frame.part, frame.frame_no, frame.src_id, frame.dest_id);

       int status;

       // Simulate random collision on part A
       if (frame.part == 'A') {
           int r = rand() % 3; // ~33% chance of collision
           if (r == 0) {
               status = COLLISION;
               printf("Inform Station %d, Station %d, a collision\n", frame.src_id, frame.dest_id);
           } else {
               status = SUCCESS;
               printf("Frame %d from Station %d accepted\n", frame.frame_no, frame.src_id);
           }
           send(client_sock, &status, sizeof(int), 0);
       }
       else if (frame.part == 'B') {
           // Received full frame, ready to broadcast
           printf("Transfer part %c of frame %d from Station %d, to Station %d\n", frame.part, frame.frame_no, frame.src_id, frame.dest_id);
           pthread_mutex_lock(&lock);
           for (int i = 0; i < MAX_CLIENTS; i++) {
               if (client_sockets[i] > 0 && client_sockets[i] != client_sock) {
                   send(client_sockets[i], &frame, sizeof(FramePart), 0);
               }
           }
           //mutex unlock
           pthread_mutex_unlock(&lock);
       }
   }
   if (bytes_read < 0) {
       perror("Receive failed");
   } else {
       printf("Client disconnected\n");
   }
   close(client_sock);
   return NULL;
}