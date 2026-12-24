// LD_PRELOAD sampling profiler: notes which instruction is running 1000 times per second of processor time.
#define _GNU_SOURCE
#include <link.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <ucontext.h>
#include <unistd.h>

#define MAX_SAMPLES 1000000
static struct { unsigned long pc; pid_t thread; } samples[MAX_SAMPLES];
static int count;

static void on_tick(int sig, siginfo_t *info, void *context)
{
	(void)sig;
	(void)info;
	int i = __atomic_fetch_add(&count, 1, __ATOMIC_RELAXED);
	if (i < MAX_SAMPLES)
	{
		samples[i].pc = ((ucontext_t *)context)->uc_mcontext.gregs[REG_RIP];
		samples[i].thread = gettid();
	}
}

static void profile_start(void)
{
	struct sigaction action;
	memset(&action, 0, sizeof action);
	action.sa_sigaction = on_tick;
	action.sa_flags = SA_SIGINFO | SA_RESTART;
	sigaction(SIGPROF, &action, NULL);
	struct itimerval interval = { { 0, 1000 }, { 0, 1000 } };
	setitimer(ITIMER_PROF, &interval, NULL);
}

static int write_module(struct dl_phdr_info *info, size_t size, void *file)
{
	(void)size;
	for (int i = 0; i < info->dlpi_phnum; i++)
	{
		const ElfW(Phdr) *header = &info->dlpi_phdr[i];
		if (header->p_type == PT_LOAD && (header->p_flags & PF_X))
		{
			unsigned long start = info->dlpi_addr + header->p_vaddr;
			fprintf(file, "M %lx %lx %lx %s\n", start, start + header->p_memsz, (unsigned long)info->dlpi_addr, info->dlpi_name[0] ? info->dlpi_name : "-");
		}
	}
	return 0;
}

__attribute__((constructor)) static void start(void)
{
	if (getenv("PROFILE_OUT"))
	{
		profile_start();
	}
}

__attribute__((destructor)) static void stop(void)
{
	const char *path = getenv("PROFILE_OUT");
	struct itimerval none = { { 0, 0 }, { 0, 0 } };
	setitimer(ITIMER_PROF, &none, NULL);
	FILE *file = path ? fopen(path, "w") : NULL;
	if (!file)
	{
		return;
	}
	dl_iterate_phdr(write_module, file);
	for (int i = 0; i < count && i < MAX_SAMPLES; i++)
	{
		fprintf(file, "S %d %lx\n", samples[i].thread, samples[i].pc);
	}
	fclose(file);
}
