/*
 * echo_server.cpp
 *
 *  Created on: Dec 24, 2026
 *      Author: corrado
 */

#include "echo_server.h"
#if defined(ARTOS_USE_ETHERNET) && defined(ARTOS_APPS_ECHO_SERVER)

#include "lwip/sockets.h"

int ARTOS::EchoServer::open_server()
{
	int s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0)
		return -1;

	struct sockaddr_in addr = {};
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr.s_addr = INADDR_ANY;

	if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0 || listen(s, 1) < 0) {
		close(s);
		return -1;
	}
	return s;
}


void ARTOS::EchoServer::run()
{
	ethernet.wait_network();

	int s = open_server();
	printf("[Echo] Listening on port %d\n", port);

	// a task must never return from run()
	while (true) {
		int client = accept(s, NULL, NULL);
		if (client < 0) {
			ARTOS::Delay(100);
			continue;
		}
		printf("[Echo] Client connected\n");
		int n;
		while ((n = recv(client, buffer, sizeof(buffer), 0)) > 0) {
			if (send(client, buffer, n, 0) < 0) {
				break;
			}
		}
		close(client);
		printf("[Echo] Client disconnected\n");
	}
}

#endif
