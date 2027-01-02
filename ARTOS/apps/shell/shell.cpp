/*
 * shell.cpp
 *
 * A small command shell on the ARTOS console
 */

#include <stdio.h>
#include <string.h>
#include <malloc.h>
#include <unistd.h>
#include "shell.h"

#if defined(ARTOS_USE_CONSOLE) && defined(ARTOS_APPS_SHELL)

#ifdef ARTOS_USE_ETHERNET
#include "lwip/netif.h"
#endif

#define KEY_CTRL_C		0x03
#define KEY_BACKSPACE	0x08
#define KEY_ESC			0x1b
#define KEY_DEL			0x7f

// --------------------------------------------------------------------
// built-in commands
// --------------------------------------------------------------------

static const char * state_name(const TaskInfo_t & t)
{
	switch (t.state) {
	case TASK_READY:		return "ready";
	case TASK_WAIT_TIME:	return (t.wait_state == WAIT_LOCK_PENDING) ? "lock+tmo" : "sleep";
	case TASK_BLOCKED:		return (t.wait_state == WAIT_EVENT_PENDING) ? "event" : "lock";
	case TASK_TERMINATED:	return "ended";
	default:				return "-";
	}
}

static void cmd_ps(int argc, char ** argv)
{
	TaskInfo_t t;
	int self = current_task;

	// stack sizes are in bytes. "min free" is the lowest value ever reached
	printf("ID  NAME          STATE     PRI  STACK  MIN FREE\n");
	for (int i = 0; Scheduler_GetTaskInfo(i, &t); i++) {
		if (t.state == TASK_INACTIVE || t.state == TASK_RESERVED)
			continue;
		printf("%2d  %-12s  %-8s  %3d  %5lu  %8lu\n", i,
				t.name != NULL ? t.name : "-",
				i == self ? "running" : state_name(t),
				t.priority,
				(unsigned long)(t.stack_size), (unsigned long)(t.stack_free));
	}
}

// defined in the linker script, as used by _sbrk() in sysmem.c
extern "C" uint8_t _end, _estack, _Min_Stack_Size;

static void cmd_free(int argc, char ** argv)
{
	struct mallinfo m = mallinfo();
	uint32_t start = (uint32_t)&_end;
	uint32_t limit = (uint32_t)&_estack - (uint32_t)&_Min_Stack_Size;
	uint32_t brk = (uint32_t)sbrk(0);
	uint32_t never_used = limit - brk;		// not requested by malloc yet
	uint32_t recycled = m.fordblks;			// freed blocks, ready to be reused

	printf("total %lu, used %lu, free %lu bytes\n",
			(unsigned long)(limit - start),
			(unsigned long)(limit - start - never_used - recycled),
			(unsigned long)(never_used + recycled));
//	printf("free: %lu never used + %lu recycled\n",
//			(unsigned long)never_used, (unsigned long)recycled);
}

static void cmd_uptime(int argc, char ** argv)
{
	unsigned long s = ARTOS::GetTicks() / 1000;
	printf("%lu days, %02lu:%02lu:%02lu\n", s / 86400, (s / 3600) % 24, (s / 60) % 60, s % 60);
}

static void cmd_reboot(int argc, char ** argv)
{
	printf("Rebooting...\n");
	NVIC_SystemReset();
}

#ifdef ARTOS_USE_ETHERNET
static void cmd_ifconfig(int argc, char ** argv)
{
	struct netif * n = &ethernet.get_interface();
	uint8_t * mac = ethernet.get_macaddr();
	char ip[16], mask[16], gw[16];

	ip4addr_ntoa_r(netif_ip4_addr(n), ip, sizeof(ip));
	ip4addr_ntoa_r(netif_ip4_netmask(n), mask, sizeof(mask));
	ip4addr_ntoa_r(netif_ip4_gw(n), gw, sizeof(gw));
	printf("link %s\n", netif_is_link_up(n) ? "up" : "down");
	printf("mac  %02x:%02x:%02x:%02x:%02x:%02x\n",
			mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
	printf("ip   %s  netmask %s  gateway %s\n", ip, mask, gw);
}
#endif

// --------------------------------------------------------------------
// shell
// --------------------------------------------------------------------

ARTOS::Shell::Shell(const char * _prompt)
	: ARTOS::Task(2048), num_commands(0), prompt(_prompt),
	  history_count(0), last_cr(false)
{
	line[0] = 0;
	add_command("ps", "list the tasks", cmd_ps);
	add_command("free", "show heap usage", cmd_free);
	add_command("uptime", "time since boot", cmd_uptime);
	add_command("reboot", "restart the board", cmd_reboot);
#ifdef ARTOS_USE_ETHERNET
	add_command("ifconfig", "show network configuration", cmd_ifconfig);
#endif
}

bool ARTOS::Shell::add_command(const char * name, const char * help, t_shell_function f)
{
	if (num_commands >= SHELL_MAX_COMMANDS || f == NULL || !strcmp(name, "help"))
		return false;
	for (int i = 0; i < num_commands; i++) {
		if (!strcmp(commands[i].name, name))
			return false;
	}
	commands[num_commands].name = name;
	commands[num_commands].help = help;
	commands[num_commands].function = f;
	num_commands++;
	return true;
}

void ARTOS::Shell::echo(const char * s)
{
	while (*s)
		console.put_atomic(*s++);
}

void ARTOS::Shell::replace_line(const char * s, int & len)
{
	while (len > 0) {
		echo("\b \b");
		len--;
	}
	strcpy(line, s);	// history lines have the same size of "line"
	len = strlen(line);
	echo(line);
}

void ARTOS::Shell::read_line()
{
	int len = 0;
	int pos = -1;	// position in the history, -1 = new line
	char ch;

	line[0] = 0;
	while (true) {
		console.get(ch);

		// terminals can send \r, \n or \r\n
		bool skip = (ch == '\n' && last_cr);
		last_cr = (ch == '\r');
		if (skip)
			continue;

		if (ch == '\r' || ch == '\n') {
			echo("\r\n");
			return;
		}
		else if (ch == KEY_CTRL_C) {
			echo("^C\r\n");
			line[0] = 0;
			return;
		}
		else if (ch == KEY_BACKSPACE || ch == KEY_DEL) {
			if (len > 0) {
				line[--len] = 0;
				echo("\b \b");
			}
		}
		else if (ch == KEY_ESC) {
			// arrow keys: ESC [ A (up), ESC [ B (down). Discard the others
			char key;
			if (!console.get(key, 20) || (key != '[' && key != 'O'))
				continue;
			do {
				if (!console.get(key, 20))
					key = 'Z';
			} while ((key >= '0' && key <= '9') || key == ';');
			if (key == 'A' && pos < history_count - 1)
				replace_line(history[++pos], len);
			else if (key == 'B' && pos >= 0) {
				pos--;
				replace_line(pos >= 0 ? history[pos] : "", len);
			}
		}
		else if (ch >= ' ' && ch < KEY_DEL && len < SHELL_LINE_SIZE - 1) {
			line[len++] = ch;
			line[len] = 0;
			console.put_atomic(ch);
		}
	}
}

void ARTOS::Shell::save_history()
{
	if (line[0] == 0 || (history_count > 0 && !strcmp(line, history[0])))
		return;
	memmove(history[1], history[0], sizeof(history) - sizeof(history[0]));
	strcpy(history[0], line);
	if (history_count < SHELL_HISTORY)
		history_count++;
}

void ARTOS::Shell::help()
{
	printf("%-10s  %s\n", "help", "this list");
	for (int i = 0; i < num_commands; i++)
		printf("%-10s  %s\n", commands[i].name, commands[i].help);
}

void ARTOS::Shell::execute()
{
	char * argv[SHELL_MAX_ARGS + 1];
	int argc = 0;
	char * save;

	for (char * p = strtok_r(line, " ", &save); p != NULL; p = strtok_r(NULL, " ", &save)) {
		if (argc == SHELL_MAX_ARGS) {
			printf("Too many arguments (max %d)\n", SHELL_MAX_ARGS - 1);
			return;
		}
		argv[argc++] = p;
	}
	if (argc == 0)
		return;
	argv[argc] = NULL;

	if (!strcmp(argv[0], "help")) {
		help();
		return;
	}
	for (int i = 0; i < num_commands; i++) {
		if (!strcmp(argv[0], commands[i].name)) {
			commands[i].function(argc, argv);
			return;
		}
	}
	printf("%s: command not found, try \"help\"\n", argv[0]);
}

void ARTOS::Shell::run()
{
	ARTOS::Delay(2000);
	printf("\nType \"help\" for the list of commands\n");
	while (true) {
		echo(prompt);
		read_line();
		save_history();
		execute();
	}
}

#endif
