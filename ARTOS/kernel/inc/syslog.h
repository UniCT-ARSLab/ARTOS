/*
 * syslog.h
 *
 *  Created on: Dec 26, 2026
 *      Author: corrado
 */

#ifndef KERNEL_INC_SYSLOG_H_
#define KERNEL_INC_SYSLOG_H_

#include "queue.h"
#include "task.h"
#include "artos_config.h"

#if defined(ARTOS_USE_SYSLOG)
#if !defined(ARTOS_USE_CONSOLE)
#error "Must add console to use syslog"
#endif

namespace ARTOS {
	class SysLog : public ARTOS::Task {
		MessageQueue * qu;
	public:
		SysLog();
		virtual ~SysLog();
		virtual void log(const char * fmt, ...);
		virtual void run();
	};
};
extern ARTOS::SysLog syslog;

#define LOG(...)	syslog.log(__VA_ARGS__)
#else
#define LOG(...)	do { } while (0)
#endif

#endif /* KERNEL_INC_SYSLOG_H_ */
