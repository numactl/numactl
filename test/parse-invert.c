/* Check that the ! inversion in the libnuma string parsers stays inside the
 * set the task may use. Restrict the affinity to a single cpu and re-exec, so
 * libnuma initialises with a Cpus_allowed smaller than the configured cpu
 * count, then check that !<cpu> selects nothing.
 */
#define _GNU_SOURCE
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "numa.h"

static int pin_to_first_cpu(void)
{
	cpu_set_t set;
	int cpu;

	if (sched_getaffinity(0, sizeof set, &set) < 0)
		return -1;
	for (cpu = 0; cpu < CPU_SETSIZE; cpu++)
		if (CPU_ISSET(cpu, &set))
			break;
	if (cpu == CPU_SETSIZE)
		return -1;
	CPU_ZERO(&set);
	CPU_SET(cpu, &set);
	if (sched_setaffinity(0, sizeof set, &set) < 0)
		return -1;
	return cpu;
}

int main(int ac, char **av)
{
	struct bitmask *mask;
	char spec[32];
	int cpu, ret = 0;

	if (ac < 2) {
		if (numa_num_configured_cpus() < 2) {
			puts("needs more than one cpu");
			return 77;
		}
		cpu = pin_to_first_cpu();
		if (cpu < 0) {
			puts("cannot restrict the cpu affinity");
			return 77;
		}
		snprintf(spec, sizeof spec, "%d", cpu);
		execl(av[0], av[0], spec, (char *)NULL);
		perror("execl");
		return 77;
	}

	/* libnuma started with this cpu as the only one in Cpus_allowed */
	cpu = atoi(av[1]);
	if (numa_bitmask_weight(numa_all_cpus_ptr) != 1) {
		puts("restricted affinity was not inherited");
		return 77;
	}

	snprintf(spec, sizeof spec, "!%d", cpu);
	mask = numa_parse_cpustring(spec);
	if (!mask) {
		printf("cannot parse `%s'\n", spec);
		return 1;
	}
	if (numa_bitmask_weight(mask)) {
		printf("`%s' selected %u cpus the task cannot use\n", spec,
		       numa_bitmask_weight(mask));
		ret = 1;
	}
	numa_bitmask_free(mask);
	return ret;
}
