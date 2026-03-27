/*
ChatServer.c
Joshua Doyle and Vance Steele
ECE 312 Project 01 - Two Person Chat Application (Server Side)
Description: Implements the server side of a two person chat application by using TCP
and allows bidriectional communication until either side types 'quit'
Usage: ./ChatServer <port>
*/

// Libraries
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>

// Variables
#define BUFFER_SIZE 256

// Error handling
void error(char *msg) {
	perror(msg);
	exit(1);
}

int main(int argc, char *argv[]) {
	int sockfd, newsockfd, portno, n;
	socklen_t clilen;
	char buffer[BUFFER_SIZE];
	char username[BUFFER_SIZE];
	char other_username[BUFFER_SIZE];
	struct sockaddr_in serv_addr, cli_addr;
	pid_t pid;

	// Check for port number
	if (argc < 2) {
		fprintf(stderr, "Usage: %s <port>\n", argv[0]);
		exit(1);
	}

	// Get username from the user
	printf("Provide username: ");
	bzero(username, BUFFER_SIZE);
	fgets(username, BUFFER_SIZE - 1, stdin);
	username[strcspn(username, "\n")] = 0;

	// Create the socket
	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd < 0) {
		error("ERROR opening socket");
	}

	int opt = 1;
	if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
		error("ERROR setting socket options");
	}

	// Intialize the server address
	bzero((char *) &serv_addr, sizeof(serv_addr));
	portno = atoi(argv[1]);
	serv_addr.sin_family = AF_INET;
	serv_addr.sin_port = htons(portno);
	serv_addr.sin_addr.s_addr = INADDR_ANY;

	// Bind socket
	if (bind(sockfd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0) {
		error("ERROR on binding");
	}

	// Listen for connetions
	listen(sockfd, 5);
	printf("Waiting for connection . . .\n");

	// Accpet connection
	clilen = sizeof(cli_addr);
	newsockfd = accept(sockfd, (struct sockaddr *) &cli_addr, &clilen);
	if (newsockfd < 0) {
		error("ERROR on accept");
	}

	// Get client IP
	char  client_ip[INET_ADDRSTRLEN];
	inet_ntop(AF_INET, &cli_addr.sin_addr, client_ip, INET_ADDRSTRLEN);

	/// Exchange usernames:
	// Send ours first
	n = write(newsockfd, username, strlen(username));
	if (n < 0) {
		error("ERROR writing username to socket");
	}
	// Recieve others user's name
	bzero(other_username, BUFFER_SIZE);
	n = read(newsockfd, other_username, BUFFER_SIZE - 1);
	if (n < 0) {
		error("ERROR reading username from socket");
	}
	printf("Connection established  with %s (%s)\n", client_ip, other_username);

	// Fork for both send and recieve
	pid = fork();

	if (pid < 0) {
		error("ERROR forking process");
	}
	else if (pid == 0) {
		// Child process - recieve
		while(1) {
			bzero(buffer, BUFFER_SIZE);
			n = read(newsockfd, buffer, BUFFER_SIZE - 1);

			if (n <= 0) {
				printf("\nConnection closed by %s\n", other_username);
				exit(0);
			}

			buffer[strcspn(buffer, "\n")] = 0;

			// Check if other user sent quit
			if (strcmp(buffer, "quit") == 0) {
				printf("\n%s has left the chat. Exiting...\n", other_username); 
				kill(getppid(), SIGTERM);
				exit(0);
			}

			printf("\n<%s> %s\n", other_username, buffer);
			printf("<%s> ", username);
			fflush(stdout);
		}
	}
	else {
		// Parent process - send
		while(1) {
			printf("<%s> ", username);
			fflush(stdout);

			bzero(buffer, BUFFER_SIZE);
			fgets(buffer, BUFFER_SIZE - 1, stdin);
			buffer[strcspn(buffer, "\n")] = 0;

			// Check for quit
			if (strcmp(buffer, "quit") == 0) {
				n = write(newsockfd, buffer, strlen(buffer));
				printf("Exiting chat...\n");
				kill(pid, SIGTERM);
				break;
			}

			// Send message
			n = write(newsockfd, buffer, strlen(buffer));
			if (n < 0) {
				error("ERROR writing to socket");
			}
		}
	}

	// Close sockets
	close(newsockfd);
	close(sockfd);
	printf("Connection terminated. \n");

	return 0;
}

