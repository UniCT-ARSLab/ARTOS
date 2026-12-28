/*
 * echo_server.h
 *
 *  Created on: Dec 24, 2026
 *      Author: corrado
 */

#ifndef APPS_ECHO_SERVER_ECHO_SERVER_H_
#define APPS_ECHO_SERVER_ECHO_SERVER_H_

#include "artos.h"

#if defined(ARTOS_USE_ETHERNET) && defined(ARTOS_APPS_ECHO_SERVER)

#define ECHO_SERVER_DEFAULT_PORT	1234
#define ECHO_BUF_SIZE	512

namespace ARTOS {
	class EchoServer : public ARTOS::Task {
		int port;
		int open_server();
		uint8_t buffer[ECHO_BUF_SIZE];
	public:
		EchoServer(int p = ECHO_SERVER_DEFAULT_PORT) : ARTOS::Task(2048),port(p) {};
		void run() override;
	};
};

#endif

#endif /* APPS_ECHO_SERVER_ECHO_SERVER_H_ */
