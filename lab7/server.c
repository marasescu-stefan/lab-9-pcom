/*
 * Protocoale de comunicatii
 * Laborator 7 - TCP
 * Echo Server
 * server.c
 */

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "common.h"
#include "helpers.h"

#define MAX_CONNECTIONS 32

// Primeste date de pe connfd1 si trimite mesajul receptionat pe connfd2
int receive_and_send(int connfd1, int connfd2, size_t len) {
  int bytes_received;
  char buffer[len];

  // Primim exact len octeti de la connfd1
  bytes_received = recv_all(connfd1, buffer, len);
  // S-a inchis conexiunea
  if (bytes_received == 0) {
    return 0;
  }
  DIE(bytes_received < 0, "recv");

  // Trimitem mesajul catre connfd2
  int rc = send_all(connfd2, buffer, len);
  if (rc <= 0) {
    perror("send_all");
    return -1;
  }

  return bytes_received;
}

void run_chat_server(int listenfd) {
  struct sockaddr_in client_addr1;
  struct sockaddr_in client_addr2;
  socklen_t clen1 = sizeof(client_addr1);
  socklen_t clen2 = sizeof(client_addr2);

  int connfd1 = -1;
  int connfd2 = -1;
  int rc;

  // Setam socket-ul listenfd pentru ascultare
  rc = listen(listenfd, 2);
  DIE(rc < 0, "listen");

  // Acceptam doua conexiuni
  printf("Astept conectarea primului client...\n");
  connfd1 = accept(listenfd, (struct sockaddr *)&client_addr1, &clen1);
  DIE(connfd1 < 0, "accept");

  while (1) {

	char header[1024];
	int rc = recv_all(connfd1, &header, sizeof(header));
	DIE(rc < 0, "n am primit header\n");
  if (rc == 0)
    break; // INCHIDEM CONEXIUNEA

	header[rc] = '\0';

	printf("Am primit\n%s\n", header);

	char ip[256];
	int port;
	sscanf((strstr(header, "Host:")), "Host: %[^:]:%d", ip, &port);
	printf("%s\n%d\n", ip, port);


	const int destfd = socket(AF_INET, SOCK_STREAM, 0);
  	DIE(destfd < 0, "socket");

	int socket_len = sizeof(struct sockaddr_in);
	memset(&client_addr2, 0, socket_len);
  client_addr2.sin_family = AF_INET;
  client_addr2.sin_port = htons(port);
  rc = inet_pton(AF_INET, ip, &client_addr2.sin_addr.s_addr);
  DIE(rc <= 0, "inet_pton");

    rc = connect(destfd, (const struct sockaddr *)&client_addr2, sizeof(client_addr2));
  DIE(rc < 0, "bind");

  int resp = send_all(destfd, &header, strlen(header));
  DIE(resp < 0, "send buba\n");

	char reply[4096] = {0};
	int resp2 = recv(destfd, reply, sizeof(reply) - 1, 0);
	DIE(resp2 < 0, "recv buba\n");

	int resp3 = send_all(connfd1, reply, resp2);
	DIE(resp3 < 0, "buba send\n");

	printf("Aici: %s\n", reply);

  }

  // Inchidem conexiunile si socketii creati
  close(connfd1);
  close(connfd2);
}

int main(int argc, char *argv[]) {
  if (argc != 3) {
    printf("\n Usage: %s <ip> <port>\n", argv[0]);
    return 1;
  }

  // Parsam port-ul ca un numar
  uint16_t port;
  int rc = sscanf(argv[2], "%hu", &port);
  DIE(rc != 1, "Given port is invalid");

  // Obtinem un socket TCP pentru receptionarea conexiunilor
  const int listenfd = socket(AF_INET, SOCK_STREAM, 0);
  DIE(listenfd < 0, "socket");

  // Completăm in serv_addr adresa serverului, familia de adrese si portul
  // pentru conectare
  struct sockaddr_in serv_addr;
  socklen_t socket_len = sizeof(struct sockaddr_in);

  // Facem adresa socket-ului reutilizabila, ca sa nu primim eroare in caz ca
  // rulam de 2 ori rapid
  // Vezi https://stackoverflow.com/questions/3229860/what-is-the-meaning-of-so-reuseaddr-setsockopt-option-linux
  const int enable = 1;
  if (setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)) < 0)
    perror("setsockopt(SO_REUSEADDR) failed");

  memset(&serv_addr, 0, socket_len);
  serv_addr.sin_family = AF_INET;
  serv_addr.sin_port = htons(port);
  rc = inet_pton(AF_INET, argv[1], &serv_addr.sin_addr.s_addr);
  DIE(rc <= 0, "inet_pton");

  // Asociem adresa serverului cu socketul creat folosind bind
  rc = bind(listenfd, (const struct sockaddr *)&serv_addr, sizeof(serv_addr));
  DIE(rc < 0, "bind");

  /*
    TODO 2.1: Folositi implementarea cu multiplexare
  */
  run_chat_server(listenfd);

  // Inchidem listenfd
  close(listenfd);

  return 0;
}
