/*
 * syslog.cpp
 *
 *  Created on: Dec 26, 2026
 *      Author: corrado
 */

#include "syslog.h"
#include <stdarg.h>
#include <stdio.h>

#if defined(ARTOS_USE_SYSLOG)

ARTOS::SysLog::SysLog()
{
	qu = new ARTOS::MessageQueue(ARTOS_SYSLOG_QUEUE_SIZE, ARTOS_SYSLOG_MSG_LEN);
}

ARTOS::SysLog::~SysLog()
{
}

void ARTOS::SysLog::log(const char * fmt, ...)
{
	char buffer[ARTOS_SYSLOG_MSG_LEN];
	va_list args;

	va_start(args, fmt);          // fmt = ultimo parametro prima dei ...
	int len = vsnprintf(buffer, sizeof(buffer), fmt, args);
	(void)len;
	va_end(args);

	if (artos_running)
		qu->put(buffer);
	else
		puts(buffer);
}


void ARTOS::SysLog::run()
{
	char msg[ARTOS_SYSLOG_MSG_LEN];
	while (true) {
		qu->get(msg);
		puts(msg);
	}
}

ARTOS::SysLog syslog;

#endif
