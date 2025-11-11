#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <signal.h>

#define NUM_THREADS 200
#define BUFFER_DURATION 600 // seconds

// Global variables
int server_socket;
pthread_t threads[NUM_THREADS];
volatile int stop_threads = 0;

// Function to handle thread work
void* thread_func(void* arg) {
    int thread_id = *((int*)arg);
    printf("Thread %d started.\n", thread_id);

    // Simulate buffer processing for BUFFER_DURATION seconds
    for (int i = 0; i < BUFFER_DURATION; i++) {
        if (stop_threads) {
            printf("Thread %d stopping early.\n", thread_id);
            pthread_exit(NULL);
        }
        sleep(1);
    }

    printf("Thread %d completed buffer duration.\n", thread_id);
    pthread_exit(NULL);
}

// Function to close all IP ports (shut down server socket)
void close_ports() {
    printf("Closing all ports.\n");
    shutdown(server_socket, SHUT_RDWR);
    close(server_socket);
    printf("All ports closed.\n");
}

int main() {
    // Create a TCP socket
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Bind socket to an address and port
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(8080); // example port

    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(server_socket);
        exit(EXIT_FAILURE);
    }

    // Listen on the socket
    if (listen(server_socket, 5) < 0) {
        perror("Listen failed");
        close(server_socket);
        exit(EXIT_FAILURE);
    }

    // Create threads
    int thread_ids[NUM_THREADS];
    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i + 1;
        if (pthread_create(&threads[i], NULL, thread_func, &thread_ids[i]) != 0) {
            perror("Failed to create thread");
        }
    }

    // Wait for BUFFER_DURATION seconds
    sleep(BUFFER_DURATION);

    // Signal threads to stop
    stop_threads = 1;

    // Join all threads
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    // Close all ports
    close_ports();

    return 0;
}