/*
 * shell.h
 *
 * A small command shell on the ARTOS console
 */

#ifndef APPS_SHELL_SHELL_H_
#define APPS_SHELL_SHELL_H_

#include "artos.h"

#if defined(ARTOS_USE_CONSOLE) && defined(ARTOS_APPS_SHELL)

#define SHELL_MAX_COMMANDS	24
#define SHELL_MAX_ARGS		8		// command name included
#define SHELL_LINE_SIZE		80
#define SHELL_HISTORY		4		// lines recalled with the up arrow

namespace ARTOS {

	// argv[0] is the name of the command
	typedef void (*t_shell_function)(int argc, char ** argv);

	class Shell : public ARTOS::Task {
		struct {
			const char * name;
			const char * help;
			t_shell_function function;
		} commands[SHELL_MAX_COMMANDS];
		int num_commands;
		const char * prompt;
		char line[SHELL_LINE_SIZE];
		char history[SHELL_HISTORY][SHELL_LINE_SIZE];
		int history_count;
		bool last_cr;
		void echo(const char * s);
		void replace_line(const char * s, int & len);
		void read_line();
		void save_history();
		void execute();
		void help();
	public:
		Shell(const char * _prompt = "artos> ");
		// name and help are not copied: use string literals.
		// Return false if the table is full or the name is already used
		bool add_command(const char * name, const char * help, t_shell_function f);
		void run() override;
	};
};

extern ARTOS::Shell shell;

#endif

#endif /* APPS_SHELL_SHELL_H_ */
