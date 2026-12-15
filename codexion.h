/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hevieira <hevieira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 13:23:55 by hevieira          #+#    #+#             */
/*   Updated: 2026/12/09 13:25:16 by hevieira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <sys/time.h>
# include <unistd.h>

/* One waiting request in a dongle queue. */
typedef struct s_request
{
	int		id;
	long	deadline;
	long	ticket;
}	t_request;

/* A dongle is shared by 2 coders, so at most 2 requests wait on it. */
typedef struct s_dongle
{
	int				taken;
	long			free_at;
	t_request		queue[2];
	int				size;
}	t_dongle;

typedef struct s_coder
{
	int				id;
	pthread_t		thread;
	long			last_compile;
	int				compiles;
	t_dongle		*first;
	t_dongle		*second;
	struct s_sim	*sim;
}	t_coder;

/* lock: dongles, queues, tickets, last_compile, compiles.
   print_lock: output and stop. */
typedef struct s_sim
{
	long			n;
	long			t_burnout;
	long			t_compile;
	long			t_debug;
	long			t_refactor;
	long			compiles_required;
	long			cooldown;
	int				edf;
	long			start;
	int				stop;
	long			tickets;
	pthread_mutex_t	lock;
	pthread_mutex_t	print_lock;
	pthread_t		monitor;
	t_coder			*coders;
	t_dongle		*dongles;
}	t_sim;

/* init.c */
int		parse_args(t_sim *s, int argc, char **argv);
int		init_sim(t_sim *s);

/* coder.c */
void	*coder_routine(void *arg);

/* dongle.c */
int		take_dongles(t_coder *c);

/* heap.c */
int		has_priority(t_request a, t_request b);
void	heap_push(t_dongle *d, t_request req);
void	heap_pop(t_dongle *d);
void	heap_remove(t_dongle *d, int id);

/* monitor.c */
void	*monitor_routine(void *arg);

/* utils.c */
long	now_ms(void);
int		is_stopped(t_sim *s);
void	sleep_ms(t_sim *s, long ms);
void	wait_a_bit(t_coder *c);
void	print_state(t_coder *c, char *msg, int dongles);

#endif
