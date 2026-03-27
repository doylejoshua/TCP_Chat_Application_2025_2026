/*
ChatClient.c
Vance Steele and Joshua Doyle
ECE 312 Project 01 - Two Person Chat Application (Client Side)
Description: Implements the client side of a two person chat application by using TCP allowing bidirectional
 communication until either side types 'quit'
Usage: ./ChatClient <ip> <port>
*/

// Libraries
#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <signal.h>

// Variables
#define BUFFER_SIZE 256
#define NAME_SIZE 50

// Error Handling
void error(char *msg) {
	perror(msg);
	exit(0);
}

int main(int argc, char *argv[]) {
	int sockfd, portno, n;
	struct sockaddr_in serv_addr;
     	struct hostent *server;
     	char buffer[BUFFER_SIZE];
     	char client_username[NAME_SIZE];
     	char server_username[NAME_SIZE];
	pid_t pid;

	// Check for hostname and port number
     	if (argc < 3) {
        	fprintf(stderr,"usage %s hostname port\n", argv[0]);
        	exit(0);
     	}

	// Get Username
	printf("Provide username: ");
     	bzero(client_username, NAME_SIZE);
	fgets(client_username, NAME_SIZE - 1, stdin);
	client_username[strcspn(client_username, "\n")] = 0;

	// Create the socket
     	portno = atoi(argv[2]);
     	sockfd = socket(AF_INET, SOCK_STREAM, 0);
     	if (sockfd < 0) {
         	error("ERROR opening socket");
	}

	// Get Sever Information
	server = gethostbyname(argv[1]);
     	if (server == NULL) {
         	fprintf(stderr,"ERROR, no such host\n");
         	exit(0);
	}

	// Initalize the sever address
	bzero((char *) &serv_addr, sizeof(serv_addr));
	serv_addr.sin_family = AF_INET;
     	bcopy((char *)server->h_addr, (char *)&serv_addr.sin_addr.s_addr, server->h_length);
     	serv_addr.sin_port = htons(portno);

    	printf("Connecting to server...\n");

	// Connect to the Server
     	if (connect(sockfd,(struct sockaddr *)&serv_addr,sizeof(serv_addr)) < 0) {
         	error("ERROR connecting");
	}

	/// Exchange Usernames:
	// Recieve Server's First
     	bzero(server_username, NAME_SIZE);
     	n = read(sockfd, server_username, NAME_SIZE - 1);
     	if (n < 0) {
		error("ERROR reading server name");
	}
	// Send Username Second
     	n = write(sockfd, client_username, strlen(client_username));
     	if (n< 0) {
		error("ERROR sending client name");
	}

	// Get Server IP and display connection info
     	char *server_ip = inet_ntoa(serv_addr.sin_addr);
     	printf("Connection established with %s (%s)\n", server_ip, server_username);

	// Fork for both send and recieve
	pid = fork();

	if (pid < 0) {
		error("ERROR forking process");
	}
	else if (pid == 0) {
		// Child Process - Recieve
		while(1) {
			bzero(buffer, BUFFER_SIZE);
			n = read(sockfd, buffer, BUFFER_SIZE - 1);

			if (n <= 0) {
				printf("\nConnection closed by %s\n", server_username);
				exit(0);
			}

			buffer[strcspn(buffer, "\n")] = 0;
			// Check if other user sent quit
			if (strcmp(buffer, "quit") == 0) {
				printf("\n%s has left the chat. Exiting...\n", server_username);
				kill(getppid(), SIGTERM);
				exit(0);
			}

			printf("\n<%s> %s\n", server_username, buffer);
			printf("<%s> ", client_username);
			fflush(stdout);
		}
	}

	else {
		// Parent Process - Send
    		while(1) {
			printf("<%s> ", client_username);
			fflush(stdout);

			bzero(buffer, BUFFER_SIZE);
			fgets(buffer, BUFFER_SIZE - 1, stdin);
			buffer[strcspn(buffer, "\n")] = 0;

			// Check for quit
			if(strcmp(buffer, "quit") == 0) {
				n = write(sockfd, buffer, strlen(buffer));
				printf("Exiting chat...\n");
				kill(pid, SIGTERM);
				break;
			}
			// Send
			n = write(sockfd, buffer, strlen(buffer));
			if (n<0) {
				error("ERROR reading from socket");
			}
		}
	}
	// Close Socket
	close(sockfd);
	printf("Connection terminated.\n");
    	return 0;
}
